"""Per-shard lifted objects and a relocated data object, linked into one arm64 dylib."""

import ctypes
import json
import lift_abi as abi
import lift_bind as bind
import lift_image as li
import lift_imports as imports
import lift_link as ll
import lift_probe as lp
import lift_reloc as rl
import lift_sdk as sdk
import os
import pytest
import subprocess
import sys
import test_pcode_lift as t
from pathlib import Path
from types import SimpleNamespace

pytestmark = pytest.mark.skipif(
    sys.platform != "darwin" or os.uname().machine != "arm64" or not (lp.LLVM / "llc").exists(),
    reason="needs native arm64 macOS and LLVM",
)

SECTIONS = [
    {"name": "text", "va": 0x1000, "size": 0x2000, "exec": True},
    {"name": "data", "va": 0x4000, "size": 16, "exec": False},
]
SHA, FINGERPRINT, GHIDRA = "sha", "fingerprint", "ghidra"
LIBC = {"abort", "getenv", "fopen", "fprintf", "fclose", "__stderrp", "dyld_stub_binder"}


def returns_seven():
    return {
        **t.body(
            t.insn(0x1000, 2, t.op("COPY", "register,0,8", "const,7,8")),
            t.insn(0x1002, 1, t.op("RETURN", None, "register,288,8")),
        ),
        "undecoded": 0,
    }


def calls_the_first():
    return {
        **t.body(
            t.insn(0x2000, 5, t.op("CALL", None, "ram,1000,8")),
            t.insn(0x2005, 1, t.op("RETURN", None, "register,288,8")),
            start=0x2000,
        ),
        "undecoded": 0,
    }


def jumps_through_a_register():
    return {**t.body(t.insn(0x3000, 2, t.op("BRANCHIND", None, "register,0,8")), start=0x3000), "undecoded": 0}


def write_baseline(directory, shards, sections=SECTIONS):
    """Writes one valid pcode shard per list of body rows; returns the Fde parts."""
    parts = []
    for index, rows in enumerate(shards):
        part = [lp.Fde(r["start"], r["size"]) for r in rows]
        identity = li.shard_identity(SHA, FINGERPRINT, GHIDRA, part, "")
        li.write_shard(directory / f"pcode-{index:04d}.jsonl", identity, [{"kind": "sections", "sections": sections}, *rows])
        parts.append(part)
    return parts


def context(tmp_path, **extra):
    out = tmp_path / "out"
    out.mkdir(exist_ok=True)
    return {
        "baseline": tmp_path,
        "out": out,
        "sha": SHA,
        "fingerprint": FINGERPRINT,
        "ghidra": GHIDRA,
        "link": "link-1",
        "tool_timeout": 120,
        "so": None,
        **extra,
    }


def test_a_shard_object_is_written_and_reused_while_its_identity_holds(tmp_path, monkeypatch):
    parts = write_baseline(tmp_path, [[returns_seven()]])
    ctx = context(tmp_path)
    first = ll.shard_object(0, parts[0], ctx)
    assert Path(first["object"]).stat().st_size == first["bytes"] > 0
    assert first["bodies"] == 1 and first["holes"] == {}
    monkeypatch.setattr(lp, "run_tool_body", lambda *a, **k: pytest.fail("recompiled a shard whose identity held"))
    assert ll.shard_object(0, parts[0], ctx) == first


def test_a_changed_link_fingerprint_recompiles_the_shard(tmp_path, monkeypatch):
    parts = write_baseline(tmp_path, [[returns_seven()]])
    ll.shard_object(0, parts[0], context(tmp_path))
    calls = []
    real = lp.run_tool_body
    monkeypatch.setattr(lp, "run_tool_body", lambda *a, **k: calls.append(a[0]) or real(*a, **k))
    ll.shard_object(0, parts[0], context(tmp_path, link="link-2"))
    assert calls == ["llc"]


def test_a_baseline_shard_with_another_identity_is_refused(tmp_path):
    parts = write_baseline(tmp_path, [[returns_seven()]])
    with pytest.raises(ValueError, match="baseline pcode shard 0"):
        ll.shard_object(0, parts[0], context(tmp_path, fingerprint="a different dump"))


def test_a_body_with_a_hole_is_recorded_and_calls_the_logging_trap(tmp_path):
    parts = write_baseline(tmp_path, [[jumps_through_a_register()]])
    record = ll.shard_object(0, parts[0], context(tmp_path))
    assert record["holes"] == {"12288": ["BRANCHIND"]}
    undefined = subprocess.run([lp.LLVM / "llvm-nm", "-u", record["object"]], capture_output=True, text=True, check=True).stdout
    assert "_lift_hole" in undefined


def test_a_call_into_the_middle_of_another_body_is_a_hole_not_an_unresolved_symbol(tmp_path):
    middle = {
        **calls_the_first(),
        "insns": [{**calls_the_first()["insns"][0], "ops": [t.op("CALL", None, "ram,1001,8")]}, calls_the_first()["insns"][1]],
    }
    parts = write_baseline(tmp_path, [[middle]])
    ctx = context(tmp_path, entries=frozenset({0x1000, 0x2000}), entries_id="e1")
    record = ll.shard_object(0, parts[0], ctx)
    assert record["holes"] == {"8192": ["MID_BODY_TARGET"]}
    undefined = subprocess.run([lp.LLVM / "llvm-nm", "-u", record["object"]], capture_output=True, text=True, check=True).stdout
    assert "_sub_1001" not in undefined


def test_a_different_set_of_entries_recompiles_the_shard(tmp_path, monkeypatch):
    parts = write_baseline(tmp_path, [[returns_seven()]])
    ll.shard_object(0, parts[0], context(tmp_path, entries=frozenset({0x1000}), entries_id="e1"))
    calls = []
    real = lp.run_tool_body
    monkeypatch.setattr(lp, "run_tool_body", lambda *a, **k: calls.append(a[0]) or real(*a, **k))
    ll.shard_object(0, parts[0], context(tmp_path, entries=frozenset({0x1000, 0x2000}), entries_id="e2"))
    assert calls == ["llc"]


def test_a_body_that_cannot_be_lifted_is_a_recorded_failure_not_an_object(tmp_path):
    bad = {**returns_seven(), "insns": [{"a": 0x1000, "len": 1, "m": "x", "ops": [{"op": "NOT_AN_OP", "out": None, "in": []}]}]}
    parts = write_baseline(tmp_path, [[bad]])
    record = ll.shard_object(0, parts[0], context(tmp_path))
    assert record["holes"] != {} or record["failed"]


def test_section_images_read_file_bytes_and_zero_fill_nobits():
    elf = SimpleNamespace(
        sections=[
            SimpleNamespace(addr=0x4000, size=4, offset=2, type=1),
            SimpleNamespace(addr=0x5000, size=8, offset=0, type=8),
        ]
    )
    sections = [
        {"name": "data", "va": 0x4000, "size": 4, "exec": False},
        {"name": "bss", "va": 0x5000, "size": 8, "exec": False},
        {"name": "EXTERNAL", "va": 0x6000, "size": 3, "exec": False},
    ]
    images = ll.section_images(elf, bytes(range(16)), sections, {"data", "bss", "EXTERNAL"})
    assert images == {"data": bytes([2, 3, 4, 5]), "bss": bytes(8), "EXTERNAL": bytes(3)}


def test_undefined_symbols_are_grouped_by_what_would_bind_them():
    nm = "_sub_4e26440\n_sub_4e26450\n_lift_cpuid_leaf_at\n_memcpy\n"
    assert ll.classify_undefined(nm) == {
        "bodies": ["sub_4e26440", "sub_4e26450"],
        "lift": ["lift_cpuid_leaf_at"],
        "other": ["memcpy"],
    }


def test_two_shards_and_a_relocated_word_link_into_a_loadable_dylib(tmp_path):
    parts = write_baseline(tmp_path, [[returns_seven()], [calls_the_first()]])
    image = rl.Image(SECTIONS, {0x4008: rl.Reloc(rl.R_X86_64_RELATIVE, 0, 0x2000)}, [])
    plan = rl.plan_image(image, frozenset({0x1000, 0x2000}))
    ctx = context(tmp_path)
    summary = ll.link_image(ctx, parts, plan, lambda names: {"data": bytes(16)})
    assert summary["undefined"]["bodies"] == [] and summary["undefined"]["lift"] == []
    assert set(summary["undefined"]["other"]) <= LIBC
    lib = ctypes.CDLL(summary["dylib"])
    reg, stack = (ctypes.c_ubyte * 8192)(), (ctypes.c_ubyte * 4096)()
    ctypes.c_uint64.from_buffer(reg, 32).value = ctypes.addressof(stack) + 2048
    lib.sub_2000(reg)
    assert ctypes.c_uint64.from_buffer(reg, 0).value == 7
    word = ctypes.c_uint64.from_buffer((ctypes.c_ubyte * 16).in_dll(lib, "sec_data"), 8).value
    assert word == ctypes.cast(lib.sub_2000, ctypes.c_void_p).value


def test_a_second_link_with_unchanged_inputs_reuses_the_dylib(tmp_path):
    parts = write_baseline(tmp_path, [[returns_seven()]])
    plan = rl.plan_image(rl.Image(SECTIONS, {}, []), frozenset({0x1000}))
    ctx = context(tmp_path)
    first = ll.link_image(ctx, parts, plan, lambda names: {"data": bytes(16)})
    stamp = Path(first["dylib"]).stat().st_mtime_ns
    second = ll.link_image(ctx, parts, plan, lambda names: {"data": bytes(16)})
    assert second["dylib"] == first["dylib"] and Path(second["dylib"]).stat().st_mtime_ns == stamp


def calls_a_stub():
    return {
        **t.body(
            t.insn(0x2000, 5, t.op("CALL", None, "ram,5000,8")),
            t.insn(0x2005, 1, t.op("RETURN", None, "register,288,8")),
            start=0x2000,
        ),
        "undecoded": 0,
    }


def stub_host_source(tmp_path):
    """Host source defining the stub at 0x5000 as a bound call to a host function `twice`, plus that function."""
    tmp_path.mkdir(parents=True, exist_ok=True)
    (tmp_path / "string.h").write_text("long twice(long a);\n")
    (tmp_path / "umbrella.c").write_text('#include "string.h"\n')
    view = sdk.Sdk([sdk._dump(tmp_path / "umbrella.c")])
    plan = imports.plan_stubs(view, {0x5000: "twice"})
    return abi.generate([], plan.imports, aliases=plan.aliases) + "long twice(long a) { return a * 2; }\n"


def test_a_stub_no_source_defines_stays_undefined_in_the_link(tmp_path):
    parts = write_baseline(tmp_path, [[calls_a_stub()]])
    plan = rl.plan_image(rl.Image(SECTIONS, {}, []), frozenset({0x2000}))
    summary = ll.link_image(context(tmp_path), parts, plan, lambda names: {})
    assert summary["undefined"]["bodies"] == ["sub_5000"]


def test_a_host_source_in_the_context_defines_the_stub_and_the_call_reaches_the_host_function(tmp_path):
    parts = write_baseline(tmp_path, [[calls_a_stub()]])
    plan = rl.plan_image(rl.Image(SECTIONS, {}, []), frozenset({0x2000}))
    ctx = context(tmp_path, host_source=stub_host_source(tmp_path / "hdr"))
    summary = ll.link_image(ctx, parts, plan, lambda names: {})
    assert summary["undefined"]["bodies"] == []
    lib = ctypes.CDLL(summary["dylib"])
    reg, stack = (ctypes.c_ubyte * 8192)(), (ctypes.c_ubyte * 4096)()
    ctypes.c_uint64.from_buffer(reg, 32).value = ctypes.addressof(stack) + 2048
    ctypes.c_uint64.from_buffer(reg, 0x38).value = 21
    lib.sub_2000(reg)
    assert ctypes.c_uint64.from_buffer(reg, 0).value == 42


def test_a_changed_host_source_relinks_the_dylib(tmp_path):
    parts = write_baseline(tmp_path, [[returns_seven()]])
    plan = rl.plan_image(rl.Image(SECTIONS, {}, []), frozenset({0x1000}))
    first = ll.link_image(context(tmp_path), parts, plan, lambda names: {})
    second = ll.link_image(context(tmp_path, host_source=abi.generate([], []) + "int marker;\n"), parts, plan, lambda names: {})
    assert first["reused"] is False and second["reused"] is False


def test_full_link_defines_the_atexit_compat_stubs_once(monkeypatch):
    monkeypatch.setattr(ll.lift_sdk, "load", lambda: sdk.Sdk([]))
    image = rl.Image(SECTIONS, {}, [])
    names = {0x5000: "__cxa_atexit", 0x5010: "__cxa_atexit", 0x5020: "__cxa_finalize"}
    result = ll.import_stubs(names, image, set())
    assert result["counts"]["compat"] == 3 and result["counts"]["abort"] == 0
    assert (
        "int32_t import___cxa_atexit(void *a0, void *a1, void *a2) { return lift_atexit_register(a0, a1, a2); }"
        in result["source"]
    )
    assert "void import___cxa_finalize(void *a0) { lift_atexit_drain(a0); }" in result["source"]
    assert "void sub_5000(unsigned char *reg) {" in result["source"]
    assert "lift_abort___cxa_atexit" not in result["source"]


def test_full_link_defines_the_guest_mutex_family_without_aborts(monkeypatch):
    monkeypatch.setattr(ll.lift_sdk, "load", lambda: sdk.Sdk([]))
    image = rl.Image(SECTIONS, {}, [])
    names = {
        0x5000: "pthread_mutex_init",
        0x5010: "pthread_mutex_lock",
        0x5020: "pthread_mutex_unlock",
        0x5030: "pthread_mutex_destroy",
        0x5040: "pthread_mutexattr_init",
        0x5050: "pthread_mutexattr_settype",
        0x5060: "pthread_mutexattr_destroy",
    }
    result = ll.import_stubs(names, image, set())
    assert result["counts"]["compat"] == 7 and result["counts"]["abort"] == 0
    assert "int32_t import_pthread_mutex_init(void *a0, void *a1) { return lift_mutex_init(a0, a1); }" in result["source"]
    assert "lift_abort_pthread_mutex_lock" not in result["source"]


def test_full_link_defines_the_guest_clock_service_without_aborts(monkeypatch):
    monkeypatch.setattr(ll.lift_sdk, "load", lambda: sdk.Sdk([]))
    image = rl.Image(SECTIONS, {}, [])
    result = ll.import_stubs({0x5000: "clock_gettime", 0x5010: "clock_gettime"}, image, set())
    assert result["counts"]["compat"] == 2 and result["counts"]["abort"] == 0
    assert "int32_t import_clock_gettime(int32_t a0, void *a1) { return lift_clock_gettime(a0, a1); }" in result["source"]
    assert "lift_abort_clock_gettime" not in result["source"]


def test_full_link_defines_the_guest_thread_key_family_without_aborts(monkeypatch):
    monkeypatch.setattr(ll.lift_sdk, "load", lambda: sdk.Sdk([]))
    image = rl.Image(SECTIONS, {}, [])
    names = {
        0x5000: "pthread_key_create",
        0x5010: "pthread_key_delete",
        0x5020: "pthread_getspecific",
        0x5030: "pthread_setspecific",
    }
    result = ll.import_stubs(names, image, set())
    assert result["counts"]["compat"] == 4 and result["counts"]["abort"] == 0
    assert "int32_t import_pthread_setspecific(int32_t a0, void *a1) { return lift_key_set(a0, a1); }" in result["source"]
    assert "lift_abort_pthread_getspecific" not in result["source"]


def test_full_link_uses_the_guest_tls_accessor_for_every_tls_stub(monkeypatch):
    monkeypatch.setattr(ll.lift_sdk, "load", lambda: sdk.Sdk([]))
    image = rl.Image(SECTIONS, {}, [])
    names = {0x5000: "__tls_get_addr", 0x5010: "__tls_get_addr", 0x5020: "unsupported"}
    result = ll.import_stubs(names, image, set(), tls_image=bytes(16))
    assert result["counts"]["compat"] == 2 and result["counts"]["abort"] == 1
    assert "static _Thread_local unsigned char lift_tls[16]" in result["source"]
    assert "void sub_5010(unsigned char *reg) {\n  sub_5000(reg);\n}" in result["source"]
    assert "lift_abort___tls_get_addr" not in result["source"]


@pytest.mark.parametrize("field", ["rejected", "unbound", "plt"])
def test_a_plan_with_an_unaccounted_word_is_refused_before_anything_is_compiled(tmp_path, field):
    parts = write_baseline(tmp_path, [[returns_seven()]])
    plan = rl.ImagePlan()
    getattr(plan, field)[0x4000] = 1
    with pytest.raises(rl.RelocError):
        ll.link_image(context(tmp_path), parts, plan, lambda names: {})
    assert list((tmp_path / "out").iterdir()) == []


def test_the_relocation_report_and_the_site_map_are_written_beside_the_dylib(tmp_path):
    image = rl.Image(SECTIONS, {0x4008: rl.Reloc(rl.R_X86_64_RELATIVE, 0, 0x2000)}, [])
    plan = rl.plan_image(image, frozenset({0x1000, 0x2000}))
    summary = ll.write_relocation_report(tmp_path, image, plan, {"data": bytes(16)}, bind.Bound(), "abc")
    report = json.loads((tmp_path / "link-relocations.json").read_text())
    assert report["binary_sha256"] == "abc" and report["relocations"] == summary["relocations"]
    assert report["relocations"] == {"total": 1, "patched": 1, "kinds": {"RELATIVE": 1}}
    rows = [json.loads(line) for line in (tmp_path / "link-relocation-map.jsonl").read_text().splitlines()]
    assert rows == [{"site": 0x4008, "kind": "RELATIVE", "target": {"function": 0x2000}}]


def test_the_relocation_report_refuses_a_relocation_with_no_patch(tmp_path):
    image = rl.Image(SECTIONS, {0x4008: rl.Reloc(rl.R_X86_64_RELATIVE, 0, 0x2000)}, [])
    with pytest.raises(rl.RelocError, match="UNACCOUNTED"):
        ll.write_relocation_report(tmp_path, image, rl.ImagePlan(), {}, bind.Bound(), "abc")


def image_with_symbols(*symbols):
    return rl.Image(SECTIONS, {}, [rl.Sym(name, value, 8, defined, False, False) for name, value, defined in symbols])


def test_the_exports_of_an_image_are_its_defined_il2cpp_symbols():
    image = image_with_symbols(("il2cpp_init", 0x1000, True), ("il2cpp_alloc", 0, False), ("other", 0x2000, True))
    assert ll.il2cpp_exports(image) == {"il2cpp_init": 0x1000}


def returns_seven_and_pops_its_return_address():
    return {
        **t.body(
            t.insn(0x1000, 2, t.op("COPY", "register,0,8", "const,7,8")),
            t.insn(
                0x1002, 1, t.op("INT_ADD", "register,20,8", "register,20,8", "const,8,8"), t.op("RETURN", None, "register,288,8")
            ),
        ),
        "undecoded": 0,
    }


def test_a_generated_export_runs_the_lifted_body_natively_and_returns_its_value(tmp_path, monkeypatch):
    monkeypatch.setattr(ll.lift_sdk, "load", lambda: sdk.Sdk([]))
    parts = write_baseline(tmp_path, [[returns_seven_and_pops_its_return_address()]])
    image = rl.Image(SECTIONS, {}, [])
    plan = rl.plan_image(image, frozenset({0x1000}))
    exports = [abi.Binding(0x1000, "il2cpp_seven", abi.Signature((), "i32"))]
    stubs = ll.import_stubs({}, image, {0x1000}, exports=exports)
    summary = ll.link_image(context(tmp_path, host_source=stubs["source"]), parts, plan, lambda names: {})
    assert summary["undefined"]["bodies"] == []
    lib = ctypes.CDLL(summary["dylib"])
    lib.il2cpp_seven.restype = ctypes.c_int32
    assert lib.il2cpp_seven() == 7


def test_an_export_that_a_plt_stub_also_forwards_to_is_defined_once(monkeypatch):
    monkeypatch.setattr(ll.lift_sdk, "load", lambda: sdk.Sdk([]))
    image = image_with_symbols(("il2cpp_seven", 0x1000, True))
    exports = [abi.Binding(0x1000, "il2cpp_seven", abi.Signature((), "i32"))]
    result = ll.import_stubs({0x5000: "il2cpp_seven"}, image, {0x1000}, exports=exports)
    assert result["source"].count("il2cpp_seven(void) {") == 1
    assert "void sub_5000(unsigned char *reg) {\n  sub_1000(reg);" in result["source"]
