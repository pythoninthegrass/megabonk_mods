"""Typed il2cpp exports: header parsing, the cross-check against the image's export table, and the generated adapters."""

import ctypes
import hashlib
import json
import lift_abi as abi
import lift_exports as ex
import os
import pytest
import subprocess
import sys
from pathlib import Path

HEADER = """
#ifndef DO_API_NO_RETURN
#define DO_API_NO_RETURN(r, n, p) DO_API(r,n,p)
#endif

DO_API(int, il2cpp_init, (const char* domain_name));
DO_API(void, il2cpp_shutdown, ());
DO_API(void, il2cpp_idle, (void));
// class
DO_API(bool, il2cpp_class_is_inited, (const Il2CppClass * klass));
DO_API(void, il2cpp_class_for_each, (void(*klassReportFunc)(Il2CppClass* klass, void* userData), void* userData));
DO_API(void, il2cpp_set_commandline_arguments, (int argc, const char* const argv[], const char* basedir));
DO_API(size_t, il2cpp_image_get_class_count, (const Il2CppImage * image));
DO_API_NO_RETURN(void, il2cpp_raise_exception, (Il2CppException*));
DO_API(void, il2cpp_gc_set_mode, (Il2CppGCMode mode));
DO_API(Il2CppGCHandle, il2cpp_gchandle_new, (Il2CppObject * obj, bool pinned));
DO_API(int64_t, il2cpp_gc_get_used_size, ());
DO_API(Il2CppArray*, il2cpp_array_new, (Il2CppClass * elementTypeInfo, il2cpp_array_size_t length));
#if IL2CPP_ENABLE_PROFILER
DO_API(void, il2cpp_profiler_set_events, (Il2CppProfileFlags events));
#endif
"""
TYPES = """
typedef enum
{
    IL2CPP_GC_MODE_DISABLED = 0,
    IL2CPP_GC_MODE_ENABLED = 1,
} Il2CppGCMode;
typedef enum { IL2CPP_PROFILE_NONE = 0 } Il2CppProfileFlags;
typedef void* Il2CppGCHandle;
typedef uintptr_t il2cpp_array_size_t;
typedef uint16_t Il2CppChar;
typedef void(*Il2CppMethodPointer)();
"""
NAMES = [
    "il2cpp_init",
    "il2cpp_shutdown",
    "il2cpp_idle",
    "il2cpp_class_is_inited",
    "il2cpp_class_for_each",
    "il2cpp_set_commandline_arguments",
    "il2cpp_image_get_class_count",
    "il2cpp_raise_exception",
    "il2cpp_gc_set_mode",
    "il2cpp_gchandle_new",
    "il2cpp_gc_get_used_size",
    "il2cpp_array_new",
    "il2cpp_profiler_set_events",
]
ADDRESSES = {name: 0x1000 + 0x10 * i for i, name in enumerate(NAMES)}


def signature(name, header=HEADER, types=TYPES):
    functions = {f.name: f for f in ex.parse_functions(header)}
    return ex.signature(functions[name], ex.type_kinds(types))


def test_every_api_line_is_found_and_comments_and_guards_are_ignored():
    assert [f.name for f in ex.parse_functions(HEADER)] == NAMES


def test_a_function_pointer_parameter_is_one_parameter():
    function = next(f for f in ex.parse_functions(HEADER) if f.name == "il2cpp_class_for_each")
    assert len(function.params) == 2


@pytest.mark.parametrize(
    ("name", "args", "result"),
    [
        ("il2cpp_init", ("ptr",), "i32"),
        ("il2cpp_shutdown", (), "void"),
        ("il2cpp_idle", (), "void"),
        ("il2cpp_class_is_inited", ("ptr",), "u8"),
        ("il2cpp_class_for_each", ("ptr", "ptr"), "void"),
        ("il2cpp_set_commandline_arguments", ("i32", "ptr", "ptr"), "void"),
        ("il2cpp_image_get_class_count", ("ptr",), "u64"),
        ("il2cpp_raise_exception", ("ptr",), "void"),
        ("il2cpp_gc_set_mode", ("u32",), "void"),
        ("il2cpp_gchandle_new", ("ptr", "u8"), "ptr"),
        ("il2cpp_gc_get_used_size", (), "i64"),
        ("il2cpp_array_new", ("ptr", "u64"), "ptr"),
    ],
)
def test_prototypes_become_the_kinds_the_adapter_generator_takes(name, args, result):
    assert signature(name) == abi.Signature(args, result)


@pytest.mark.parametrize(
    "line",
    [
        "DO_API(float, il2cpp_f, ());",
        "DO_API(void, il2cpp_f, (Il2CppUnknown value));",
        "DO_API(Il2CppUnknown, il2cpp_f, ());",
        "DO_API(void, il2cpp_f, (int, ...));",
        "DO_API(Il2CppRecord, il2cpp_f, ());",
    ],
)
def test_a_type_the_generator_cannot_represent_fails_closed_naming_the_function(line):
    functions = ex.parse_functions(line)
    with pytest.raises(ex.ExportError, match="il2cpp_f"):
        ex.signature(functions[0], ex.type_kinds(TYPES))


def test_an_unparsable_api_line_fails_closed():
    with pytest.raises(ex.ExportError, match="DO_API"):
        ex.parse_functions("DO_API(void, il2cpp_broken, (int a);")


def test_a_name_declared_twice_fails():
    with pytest.raises(ex.ExportError, match="il2cpp_init"):
        ex.parse_functions("DO_API(int, il2cpp_init, ());\nDO_API(int, il2cpp_init, ());")


def test_bindings_carry_the_image_address_of_each_name():
    bindings = ex.export_bindings(ex.parse_functions(HEADER), ex.type_kinds(TYPES), ADDRESSES)
    assert [b.name for b in bindings] == NAMES
    assert all(b.address == ADDRESSES[b.name] for b in bindings)
    assert bindings[0].signature == abi.Signature(("ptr",), "i32")


def test_a_name_only_in_the_header_fails_the_link_and_reports_both_lists():
    image = {k: v for k, v in ADDRESSES.items() if k != "il2cpp_idle"}
    with pytest.raises(ex.ExportError) as error:
        ex.export_bindings(ex.parse_functions(HEADER), ex.type_kinds(TYPES), image)
    text = str(error.value)
    assert "header only: il2cpp_idle" in text
    assert "image only: (none)" in text


def test_a_name_only_in_the_image_fails_the_link_and_reports_both_lists():
    image = ADDRESSES | {"il2cpp_extra": 0x9000}
    with pytest.raises(ex.ExportError) as error:
        ex.export_bindings(ex.parse_functions(HEADER), ex.type_kinds(TYPES), image)
    text = str(error.value)
    assert "header only: (none)" in text
    assert "image only: il2cpp_extra" in text


def test_the_manifest_names_signature_address_and_source_of_every_export():
    bindings = ex.export_bindings(ex.parse_functions(HEADER), ex.type_kinds(TYPES), ADDRESSES)
    manifest = ex.manifest(bindings, ex.parse_functions(HEADER), source="Unity 2023.2.22f1 il2cpp-api-functions.h")
    row = next(r for r in manifest["exports"] if r["name"] == "il2cpp_gchandle_new")
    assert row == {
        "name": "il2cpp_gchandle_new",
        "address": ADDRESSES["il2cpp_gchandle_new"],
        "args": ["ptr", "u8"],
        "result": "ptr",
        "prototype": "Il2CppGCHandle il2cpp_gchandle_new(Il2CppObject * obj, bool pinned)",
        "source": "Unity 2023.2.22f1 il2cpp-api-functions.h",
    }
    assert [r["name"] for r in manifest["exports"]] == NAMES


def test_missing_required_exports_are_those_the_manifest_lacks():
    manifest = {"exports": [{"name": "il2cpp_init"}, {"name": "il2cpp_shutdown"}]}
    assert ex.missing(manifest, ["il2cpp_init", "il2cpp_alloc", "il2cpp_shutdown", "il2cpp_free"]) == [
        "il2cpp_alloc",
        "il2cpp_free",
    ]


def make_editor(tmp_path, version="2023.2.22f1", mac=True):
    base = tmp_path / version
    api = base / ("Unity.app/Contents/il2cpp/libil2cpp" if mac else "Editor/Data/il2cpp/libil2cpp")
    api.mkdir(parents=True)
    (api / "il2cpp-api-functions.h").write_text(HEADER)
    (api / "il2cpp-api-types.h").write_text(TYPES)
    return base


@pytest.mark.parametrize("mac", [True, False])
def test_the_editor_install_is_searched_for_both_header_files(tmp_path, mac):
    editor = make_editor(tmp_path, mac=mac)
    functions, types = ex.locate_headers(editor)
    assert functions.name == "il2cpp-api-functions.h" and types.name == "il2cpp-api-types.h"


def test_a_missing_header_fails_closed_naming_the_editor(tmp_path):
    with pytest.raises(ex.ExportError, match="2023.2.22f1"):
        ex.locate_headers(tmp_path / "2023.2.22f1")


def test_the_editor_is_found_by_version_under_the_hub_directory(tmp_path, monkeypatch):
    editor = make_editor(tmp_path)
    monkeypatch.setenv("UNITY_HUB_EDITOR_DIR", str(tmp_path))
    assert ex.find_editor("2023.2.22f1") == editor


def test_a_missing_editor_version_fails_closed_naming_it(tmp_path, monkeypatch):
    monkeypatch.setenv("UNITY_HUB_EDITOR_DIR", str(tmp_path))
    monkeypatch.setattr(ex, "EDITOR_ROOTS", ())
    with pytest.raises(ex.ExportError, match="2023.2.22f1"):
        ex.find_editor("2023.2.22f1")


def test_the_manifest_records_header_hashes_and_never_their_text(tmp_path):
    editor = make_editor(tmp_path)
    bindings, manifest = ex.load(editor, ADDRESSES)
    assert [b.name for b in bindings] == NAMES
    assert manifest["unity_version"] == "2023.2.22f1"
    assert manifest["header_sha256"] == hashlib.sha256(HEADER.encode()).hexdigest()
    assert "DO_API" not in json.dumps(manifest)


requires_arm64 = pytest.mark.skipif(sys.platform != "darwin" or os.uname().machine != "arm64", reason="needs native arm64 macOS")
LLVM = Path("/opt/homebrew/opt/llvm/bin")

SMALL = """
DO_API(void*, il2cpp_pointer, (void* p));
DO_API(int, il2cpp_integer, (int a, uint32_t b));
DO_API(bool, il2cpp_boolean, (bool flag));
DO_API(void, il2cpp_store, (void* out, int64_t value));
"""
ENTRY = {name: 0x4000 + 0x10 * i for i, name in enumerate(["il2cpp_pointer", "il2cpp_integer", "il2cpp_boolean", "il2cpp_store"])}


def stand_in_bodies():
    """Guest-convention bodies: arguments in the SysV register file, result in rax, return by popping the pushed address."""

    def body(name, code):
        return f"void sub_{ENTRY[name]:x}(unsigned char *reg) {{ {code} uintptr_t rsp; memcpy(&rsp, reg + 32, 8); rsp += 8; memcpy(reg + 32, &rsp, 8); }}"

    return "\n".join(
        [
            body("il2cpp_pointer", "uint64_t p; memcpy(&p, reg + 0x38, 8); p += 16; memcpy(reg, &p, 8);"),
            body(
                "il2cpp_integer",
                "int32_t a; uint32_t b; memcpy(&a, reg + 0x38, 4); memcpy(&b, reg + 0x30, 4); int32_t r = a - (int32_t)b; memcpy(reg, &r, 4);",
            ),
            body("il2cpp_boolean", "uint8_t f; memcpy(&f, reg + 0x38, 1); uint8_t r = !f; memcpy(reg, &r, 1);"),
            body(
                "il2cpp_store",
                "uint64_t out, v; memcpy(&out, reg + 0x38, 8); memcpy(&v, reg + 0x30, 8); *(int64_t *)out = (int64_t)v * 2;",
            ),
        ]
    )


@requires_arm64
def test_generated_exports_return_through_the_guest_register_file(tmp_path):
    bindings = ex.export_bindings(ex.parse_functions(SMALL), ex.type_kinds(TYPES), ENTRY)
    source = tmp_path / "exports.c"
    source.write_text(abi.generate(bindings, []) + stand_in_bodies())
    dylib = tmp_path / "libexports.dylib"
    subprocess.run([str(LLVM / "clang"), "-arch", "arm64", "-O1", "-dynamiclib", str(source), "-o", str(dylib)], check=True)
    lib = ctypes.CDLL(str(dylib))
    lib.il2cpp_pointer.restype, lib.il2cpp_pointer.argtypes = ctypes.c_void_p, [ctypes.c_void_p]
    assert lib.il2cpp_pointer(0x1000) == 0x1010
    lib.il2cpp_integer.restype, lib.il2cpp_integer.argtypes = ctypes.c_int, [ctypes.c_int, ctypes.c_uint]
    assert lib.il2cpp_integer(-5, 7) == -12
    lib.il2cpp_boolean.restype, lib.il2cpp_boolean.argtypes = ctypes.c_bool, [ctypes.c_bool]
    assert lib.il2cpp_boolean(True) is False and lib.il2cpp_boolean(False) is True
    lib.il2cpp_store.restype, lib.il2cpp_store.argtypes = None, [ctypes.c_void_p, ctypes.c_int64]
    out = ctypes.c_int64(0)
    lib.il2cpp_store(ctypes.byref(out), -21)
    assert out.value == -42


REPO = Path(__file__).resolve().parents[1]
LINKED = Path(os.environ.get("LIFT_LINK_DIR", REPO / ".tools/lift-link-typed-exports"))
LINUX_REFERENCE = {
    "il2cpp_gc_is_disabled": False,
    "il2cpp_gc_is_incremental": False,
    "il2cpp_gc_get_max_time_slice_ns": 50000000,
    "il2cpp_is_debugger_attached": False,
    "il2cpp_gc_has_strict_wbarriers": False,
}
RESULT_TYPES = {"il2cpp_gc_get_max_time_slice_ns": ctypes.c_int64}


@pytest.mark.skipif(
    sys.platform != "darwin" or os.uname().machine != "arm64" or not (LINKED / "libgameassembly.dylib").exists(),
    reason="needs native arm64 macOS and a linked image (LIFT_LINK_DIR)",
)
def test_the_linked_image_exports_every_manifest_name_and_lifted_bodies_return_the_linux_values():
    manifest = json.loads((LINKED / "link-exports.json").read_text())
    names = {row["name"] for row in manifest["exports"]}
    nm = subprocess.run(
        [str(LLVM / "llvm-nm"), "-gU", str(LINKED / "libgameassembly.dylib")], capture_output=True, text=True, check=True
    )
    assert {line.split()[-1].removeprefix("_") for line in nm.stdout.splitlines() if " T _il2cpp_" in line} == names
    code = (
        "import ctypes, json, sys\n"
        "lib = ctypes.CDLL(sys.argv[1])\n"
        "out = {}\n"
        "for name, kind in json.loads(sys.argv[2]).items():\n"
        "    f = getattr(lib, name); f.argtypes = []; f.restype = ctypes.c_int64 if kind else ctypes.c_bool\n"
        "    out[name] = f()\n"
        "print(json.dumps(out))\n"
    )
    kinds = {name: name in RESULT_TYPES for name in LINUX_REFERENCE}
    result = subprocess.run(
        [sys.executable, "-I", "-c", code, str(LINKED / "libgameassembly.dylib"), json.dumps(kinds)],
        capture_output=True,
        text=True,
        timeout=60,
    )
    assert result.returncode == 0, result.stderr[-500:]
    assert json.loads(result.stdout) == LINUX_REFERENCE
