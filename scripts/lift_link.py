#!/usr/bin/env -S uv run --script
"""Link the lifted arm64 bodies of a scored image into one dylib, with unresolved jumps turned into logged traps.

Reuses the pcode shards of a completed `lift_image.py --build` run. Each shard becomes one object, the data
sections the bodies reference (with every relocated word patched) become another, and the host helpers a third.
The baseline verdict is neither changed nor claimed: a body with a hole still links, and aborts if it is reached.
"""

from __future__ import annotations

import hashlib
import json
import lift_abi
import lift_bind
import lift_exports
import lift_image as li
import lift_imports
import lift_probe as lp
import lift_reloc as rl
import lift_runtime
import lift_sdk
import lift_startup
import lift_startup_probe
import pcode_lift as pl
import time
from concurrent.futures import ProcessPoolExecutor
from functools import partial
from pathlib import Path

DYLIB = "libgameassembly.dylib"
LLC = ["-O2", "-mtriple=arm64-apple-macosx", "-filetype=obj", "-o", "-"]
NOBITS = 8


def link_fingerprint() -> str:
    """Identity of everything beyond the pcode that decides a shard's object: the lifter, relocator, ABI and LLVM."""
    import lift_tables

    stamp = hashlib.sha256()
    for path in (__file__, pl.__file__, rl.__file__, lift_abi.__file__, lp.__file__, lift_tables.__file__):
        stamp.update(Path(path).read_bytes())
    for tool in ("llc", "clang"):
        stamp.update(lp.run_tool([lp.LLVM / tool, "--version"], check=True).stdout)
    return stamp.hexdigest()


def write_atomic(path: Path, data: bytes) -> None:
    tmp = path.with_suffix(path.suffix + ".tmp")
    tmp.write_bytes(data)
    tmp.replace(path)


def reusable(meta_path: Path, identity: str, object_path: Path) -> dict | None:
    """The stored record when its identity matches and its object is still the size it recorded."""
    try:
        record = json.loads(meta_path.read_text())
        return record if record["identity"] == identity and object_path.stat().st_size == record["bytes"] else None
    except (OSError, ValueError, KeyError):
        return None


def baseline_shard(index: int, part: list, ctx: dict) -> list[dict]:
    dump_id = li.shard_identity(ctx["sha"], ctx["fingerprint"], ctx["ghidra"], part, "")
    cached = li.read_shard(Path(ctx["baseline"]) / f"pcode-{index:04d}.jsonl", dump_id, part, pcode=True)
    if cached is None:
        raise ValueError(f"missing or invalid baseline pcode shard {index}; check --shard-size and dump identity")
    return cached


def compile_object(name: str, module: str, timeout: int) -> bytes:
    ok, payload, error = lp.run_tool_body("llc", [lp.LLVM / "llc", *LLC, *lp.EXTRA_ARGS], module, timeout)
    if not ok or payload is None:
        raise RuntimeError(f"{name}: {error}")
    return payload


def shard_object(index: int, part: list, ctx: dict) -> dict:
    """The arm64 object for one shard's bodies, reused while the baseline dump, lifter and toolchain are unchanged."""
    cached = baseline_shard(index, part, ctx)
    dump_id = li.shard_identity(ctx["sha"], ctx["fingerprint"], ctx["ghidra"], part, "")
    identity = li.shard_identity(
        ctx["sha"],
        f"{dump_id}:{ctx['link']}",
        ctx["ghidra"],
        part,
        json.dumps(["link", ctx["tool_timeout"], ctx.get("entries_id", "")]),
    )
    out = Path(ctx["out"])
    meta_path, object_path = out / f"link-{index:04d}.json", out / f"link-{index:04d}.o"
    record = reusable(meta_path, identity, object_path)
    if record is not None:
        return record
    sections, rows = cached[0]["sections"], cached[1:]
    evidence = li.table_evidence(ctx)
    lifted, failed = [], {}
    for row in rows:
        if row.get("error"):
            failed[str(row["start"])] = row["error"]
            continue
        try:
            lifted.append(pl.lift_body(row, sections, evidence=evidence, trap_holes=True, entries=ctx.get("entries")))
        except Exception as exc:
            failed[str(row["start"])] = f"lift raised {type(exc).__name__}: {exc}"
    payload = compile_object(f"shard {index}", pl.module_for(lifted), ctx["tool_timeout"])
    write_atomic(object_path, payload)
    record = {
        "identity": identity,
        "object": str(object_path),
        "bytes": len(payload),
        "bodies": len(lifted),
        "holes": {str(b.start): b.holes for b in lifted if b.holes},
        "failed": failed,
        "sections": sorted(set().union(*(b.data_sections for b in lifted))),
    }
    meta_path.write_text(json.dumps(record))
    return record


def section_images(elf, raw: bytes, sections: list[dict], names: set) -> dict[str, bytes]:
    """Initial bytes of each named section: its file contents, or zeros for NOBITS and sections with no ELF header."""
    images = {}
    for name in sorted(names):
        section = next(s for s in sections if s["name"] == name)
        header = next((h for h in elf.sections if h.addr == section["va"] and h.size == section["size"]), None)
        if header is None or header.type == NOBITS:
            images[name] = bytes(section["size"])
        else:
            images[name] = raw[header.offset : header.offset + header.size]
    return images


def data_object(ctx: dict, plan: rl.ImagePlan, records: list[dict], load_images) -> dict:
    """The object defining every data section the bodies reference or the relocation plan patches, once."""
    names = set().union(*(set(r["sections"]) for r in records)) | {p.section for p in plan.patches}
    names |= {p.target[0] for p in plan.patches if p.target}
    readonly = {n for n in names if plan.protection.get(n) in ("ro", "relro")}
    module = pl.module_for([], load_images(names), plan.patches, sorted(names), readonly)
    identity = hashlib.sha256(f"{ctx['sha']}\0{ctx['link']}\0{ctx['tool_timeout']}\0".encode() + module.encode()).hexdigest()
    out = Path(ctx["out"])
    meta_path, object_path = out / "link-data.json", out / "link-data.o"
    record = reusable(meta_path, identity, object_path)
    if record is not None:
        return record
    payload = compile_object("data sections", module, ctx["tool_timeout"])
    write_atomic(object_path, payload)
    record = {"identity": identity, "object": str(object_path), "bytes": len(payload), "sections": sorted(names)}
    meta_path.write_text(json.dumps(record))
    return record


def write_relocation_report(out: Path, image: rl.Image, plan: rl.ImagePlan, images: dict, bound, sha: str) -> dict:
    """Writes the relocation coverage report and the per-site map of original address to rebuilt target; returns the report."""
    report = lift_bind.report(image, plan, images) | {"binary_sha256": sha}
    report["bindings"] = bound.rows
    (out / "link-relocations.json").write_text(json.dumps(report, indent=2) + "\n")
    with (out / "link-relocation-map.jsonl").open("w") as handle:
        handle.writelines(json.dumps(row) + "\n" for row in lift_bind.mapping(image, plan))
    return report


def classify_undefined(nm_output: str) -> dict[str, list[str]]:
    """Groups undefined symbols by what binds them: a lifted body or import stub, a host helper, or anything else."""
    groups: dict[str, list[str]] = {"bodies": [], "lift": [], "other": []}
    for line in nm_output.splitlines():
        if not line.strip():
            continue
        name = line.split()[-1].removeprefix("_")
        groups["bodies" if name.startswith("sub_") else "lift" if name.startswith("lift_") else "other"].append(name)
    return {key: sorted(set(names)) for key, names in groups.items()}


def host_object(ctx: dict) -> Path:
    out = Path(ctx["out"])
    source, obj = out / "host.c", out / "host.o"
    source.write_text(ctx.get("host_source") or lift_abi.generate([], []))
    lp.run_tool([lp.LLVM / "clang", "-arch", "arm64", "-O2", "-c", source, "-o", obj], check=True)
    return obj


def link_image(ctx: dict, parts: list[list], plan: rl.ImagePlan, load_images, jobs: int = 1) -> dict:
    """Compiles every shard and the data sections, then links one dylib; unchanged inputs reuse the previous dylib.

    A plan with a rejected, unbound or PLT-naming word is refused before anything is compiled.
    """
    rl.require_complete(plan)
    started = time.monotonic()
    if jobs > 1:
        with ProcessPoolExecutor(jobs) as pool:
            records = list(pool.map(partial(shard_object, ctx=ctx), range(len(parts)), parts))
    else:
        records = [shard_object(i, part, ctx) for i, part in enumerate(parts)]
    data = data_object(ctx, plan, records, load_images)
    host = host_object(ctx)
    out = Path(ctx["out"])
    dylib, meta_path = out / DYLIB, out / "link.json"
    identity = hashlib.sha256(
        json.dumps([[r["identity"] for r in records], data["identity"], host.read_bytes().hex()]).encode()
    ).hexdigest()
    try:
        linked = json.loads(meta_path.read_text())
        reused = linked["identity"] == identity and dylib.exists()
    except (OSError, ValueError, KeyError):
        linked, reused = {}, False
    if not reused:
        objects = [Path(r["object"]) for r in records] + [Path(data["object"]), host]
        began = time.monotonic()
        lp.run_tool(
            [lp.LLVM / "clang", "-arch", "arm64", "-dynamiclib", "-o", dylib, *objects, "-Wl,-undefined,dynamic_lookup"]
            + ["-install_name", f"@rpath/{DYLIB}"],
            timeout=ctx.get("link_timeout", 7200),
            check=True,
        )
        nm = lp.run_tool([lp.LLVM / "llvm-nm", "-u", dylib], text=True, check=True).stdout
        linked = {
            "identity": identity,
            "undefined": classify_undefined(nm),
            "link_seconds": round(time.monotonic() - began, 1),
        }
        meta_path.write_text(json.dumps(linked))
    return {
        "dylib": str(dylib),
        "dylib_bytes": dylib.stat().st_size,
        "reused": reused,
        "shards": len(records),
        "bodies": sum(r["bodies"] for r in records),
        "object_bytes": sum(r["bytes"] for r in records),
        "data_object_bytes": data["bytes"],
        "data_sections": data["sections"],
        "holes": {start: holes for r in records for start, holes in r["holes"].items()},
        "failed": {start: why for r in records for start, why in r["failed"].items()},
        "undefined": linked["undefined"],
        "link_seconds": linked["link_seconds"],
        "wall_seconds": round(time.monotonic() - started, 1),
    }


def il2cpp_exports(image: rl.Image) -> dict[str, int]:
    """The image's own `il2cpp_*` export table: each defined name and the address of its body."""
    return {s.name: s.value for s in image.symbols if s.defined and s.name.startswith("il2cpp_")}


def import_stubs(names: dict[int, str], image: rl.Image, entries, aborts=(), tls_image: bytes | None = None, exports=()) -> dict:
    """The host source defining every PLT stub (`names` maps its address to its import) and typed `exports`, with its report.

    `aborts` are further entries a relocated word names that no stub defines, such as the PLT resolver.
    """
    view = lift_sdk.load()
    defined = {s.name: s.value for s in image.symbols if s.defined and s.name}
    tls_entry = min((a for a, n in names.items() if n == "__tls_get_addr" and n not in defined), default=None)
    tls = lift_abi.Tls(tls_entry, tls_image, per_thread=True) if tls_entry is not None and tls_image else None
    plan = lift_imports.plan_stubs(view, names, defined, entries, tls=tls)
    exported = {b.address for b in exports}
    aliased = sorted((set(plan.aliases.values()) & set(entries)) - exported)
    source = lift_abi.generate(list(exports), plan.imports, callable_bodies=aliased, aliases=plan.aliases, tls=tls)
    refused = plan.rows + list(aborts)
    source += "\n" + lift_imports.abort_source(refused) + "\n" + lift_imports.abort_stubs(refused) + "\n"
    source += lift_imports.compat_source(plan.compat)
    return {
        "source": source,
        "counts": lift_imports.counts(plan.rows),
        "report": {
            "counts": lift_imports.counts(plan.rows),
            "stubs": plan.rows,
            "imports": lift_imports.import_report(view, plan.rows),
            "linker_entries": list(aborts),
        },
    }


def main(argv: list[str] | None = None) -> int:
    import argparse
    import elf_shim_probe

    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("so", nargs="?", type=Path, default=lp.DEFAULT_SO)
    ap.add_argument("--baseline", type=Path, required=True, help="a completed lift_image.py --build directory")
    ap.add_argument("--out", type=Path, required=True, help="separate output directory for objects and the dylib")
    ap.add_argument("--shard-size", type=int, default=4000)
    ap.add_argument("--jobs", type=int, default=1)
    ap.add_argument("--tool-timeout", type=int, default=3600)
    ap.add_argument(
        "--unity-version",
        default=lift_exports.UNITY_VERSION,
        help="installed Unity editor whose il2cpp API header types the exports",
    )
    ap.add_argument("--unity-editor", type=Path, help="Unity editor install directory; overrides the --unity-version search")
    args = ap.parse_args(argv)
    if args.out.resolve() == args.baseline.resolve():
        ap.error("--out must be separate from --baseline")
    inv = li.inventory(args.so, args.shard_size)
    args.out.mkdir(parents=True, exist_ok=True)
    ctx = {
        "so": args.so,
        "baseline": args.baseline,
        "out": args.out,
        "sha": inv["sha"],
        "fingerprint": lp.dump_script_fingerprint(),
        "ghidra": lp.ghidra_version(),
        "link": link_fingerprint(),
        "tool_timeout": args.tool_timeout,
    }
    parts = inv["parts"]
    entries = frozenset(f.start for f in inv["bodies"])
    ctx["entries"] = entries
    ctx["entries_id"] = hashlib.sha256(",".join(f"{a:x}" for a in sorted(entries)).encode()).hexdigest()
    sections = baseline_shard(0, parts[0], ctx)[0]["sections"]
    raw = args.so.read_bytes()
    elf = elf_shim_probe.parse_elf(args.so)
    image = rl.load_image(elf, raw, sections)
    image.protection = rl.protection(elf.segments, sections)
    plan = rl.plan_image(image, entries)
    names = lift_runtime.plt_names(args.so)
    bound = lift_bind.bind_words(plan, image, names)
    editor = args.unity_editor or lift_exports.find_editor(args.unity_version)
    exports, exports_manifest = lift_exports.load(editor, il2cpp_exports(image))
    stubs = import_stubs(names, image, entries, bound.aborts, tls_image=lift_abi.tls_image(elf, raw), exports=exports)
    hooks = lift_startup_probe.startup_hooks(elf.dynamic, sections, plan.patches, set(entries))
    ctx["host_source"] = stubs["source"] + bound.source + lift_startup.source(hooks)
    summary = link_image(ctx, parts, plan, lambda wanted: section_images(elf, raw, sections, wanted), args.jobs)
    written = write_relocation_report(
        args.out, image, plan, section_images(elf, raw, sections, set(summary["data_sections"])), bound, inv["sha"]
    )
    summary |= {
        "binary_sha256": inv["sha"],
        "relocations": written["relocations"]
        | {"function": sum(p.function is not None for p in plan.patches), "bound": len(bound.rows)},
    }
    summary["stubs"] = stubs["counts"]
    summary["exports"] = len(exports)
    (args.out / "link-imports.json").write_text(json.dumps(stubs["report"], indent=2) + "\n")
    (args.out / "link-exports.json").write_text(json.dumps(exports_manifest | {"binary_sha256": inv["sha"]}, indent=2) + "\n")
    (args.out / "link-summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print(json.dumps({k: (len(v) if k in ("holes", "failed") else v) for k, v in summary.items() if k != "undefined"}, indent=2))
    print({k: len(v) for k, v in summary["undefined"].items()}, "undefined symbols")
    return 0 if not summary["failed"] and not summary["undefined"]["bodies"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
