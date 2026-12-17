"""Typed il2cpp API exports for the linked arm64 image.

Prototypes come from the matching Unity editor's `il2cpp-api-functions.h` and `il2cpp-api-types.h`, read from the
local install at build time. The names must equal the image's own `il2cpp_*` export table: a name in only one of
the two, or a type the adapter generator cannot represent, fails with a named error instead of being skipped.
"""

from __future__ import annotations

import hashlib
import lift_abi as abi
import os
import re
from dataclasses import dataclass
from pathlib import Path

FUNCTIONS_HEADER = "il2cpp-api-functions.h"
TYPES_HEADER = "il2cpp-api-types.h"
UNITY_VERSION = "2023.2.22f1"
EDITOR_ROOTS = (
    "/Applications/Unity/Hub/Editor",
    "~/Applications/Unity/Hub/Editor",
    "~/.local/share/unity3d",
)
HEADER_DIRS = ("Unity.app/Contents/il2cpp/libil2cpp", "Editor/Data/il2cpp/libil2cpp", "Data/il2cpp/libil2cpp")
API_LINE = re.compile(r"^\s*DO_API(?:_NO_RETURN)?\b")
QUALIFIERS = re.compile(r"\b(const|volatile|restrict)\b")
SCALARS = {
    "bool": "u8",
    "char": "i8",
    "signed char": "i8",
    "unsigned char": "u8",
    "int8_t": "i8",
    "uint8_t": "u8",
    "short": "i16",
    "unsigned short": "u16",
    "int16_t": "i16",
    "uint16_t": "u16",
    "int": "i32",
    "unsigned": "u32",
    "unsigned int": "u32",
    "int32_t": "i32",
    "uint32_t": "u32",
    "int64_t": "i64",
    "uint64_t": "u64",
    "intptr_t": "i64",
    "ssize_t": "i64",
    "uintptr_t": "u64",
    "size_t": "u64",
}
ENUM_ALIAS = re.compile(r"typedef\s+enum\b[^{;]*\{[^}]*\}\s*(\w+)\s*;")
POINTER_ALIAS = re.compile(r"typedef\s+[^;(){}]*?\*\s*(\w+)\s*;")
FUNCTION_ALIAS = re.compile(r"typedef\s+[^;{}]*?\(\s*\*\s*(\w+)\s*\)\s*\([^;{}]*\)\s*;")
SCALAR_ALIAS = re.compile(r"typedef\s+([A-Za-z_][\w ]*?)\s+(\w+)\s*;")


class ExportError(ValueError):
    pass


@dataclass(frozen=True)
class ApiFunction:
    name: str
    result: str
    params: tuple[str, ...]

    @property
    def prototype(self) -> str:
        return f"{self.result} {self.name}({', '.join(self.params)})"


def split_top_level(text: str) -> list[str]:
    """Splits on commas outside any bracket pair, so a function-pointer parameter stays whole."""
    parts, depth, start = [], 0, 0
    for i, char in enumerate(text):
        if char in "([":
            depth += 1
        elif char in ")]":
            depth -= 1
        elif char == "," and depth == 0:
            parts.append(text[start:i].strip())
            start = i + 1
    parts.append(text[start:].strip())
    return parts


def balanced(text: str, start: int) -> int:
    """Index of the parenthesis closing the one at `start`, or -1."""
    depth = 0
    for i in range(start, len(text)):
        depth += text[i] == "("
        depth -= text[i] == ")"
        if depth == 0:
            return i
    return -1


def parse_line(line: str) -> ApiFunction:
    open_at = line.index("(")
    close_at = balanced(line, open_at)
    if close_at < 0 or line[close_at + 1 :].strip() != ";":
        raise ExportError(f"unparsable DO_API line: {line.strip()!r}")
    fields = split_top_level(line[open_at + 1 : close_at])
    if len(fields) != 3 or not fields[2].startswith("(") or not fields[2].endswith(")"):
        raise ExportError(f"unparsable DO_API line: {line.strip()!r}")
    result, name, params = fields[0].strip(), fields[1], fields[2][1:-1].strip()
    listed = [] if params in ("", "void") else split_top_level(params)
    return ApiFunction(name, result, tuple(listed))


def parse_functions(header: str) -> list[ApiFunction]:
    functions = []
    for raw in header.splitlines():
        line = raw.split("//")[0]
        if not API_LINE.match(line) or "#define" in line:
            continue
        functions.append(parse_line(line))
    names = [f.name for f in functions]
    for name in sorted({n for n in names if names.count(n) > 1}):
        raise ExportError(f"{name} is declared more than once in the header")
    return functions


def type_kinds(types_header: str) -> dict[str, str]:
    """Scalar kind of every type name a prototype may use: the C scalars plus the header's enums and typedefs."""
    kinds = dict(SCALARS)
    for name in ENUM_ALIAS.findall(types_header):
        kinds[name] = "u32"
    for pattern in (POINTER_ALIAS, FUNCTION_ALIAS):
        for name in pattern.findall(types_header):
            kinds[name] = "ptr"
    for target, name in SCALAR_ALIAS.findall(types_header):
        if " ".join(target.split()) in kinds and name not in kinds:
            kinds[name] = kinds[" ".join(target.split())]
    return kinds


def kind_of(function: ApiFunction, ctype: str, kinds: dict[str, str], result: bool = False) -> str:
    if "..." in ctype:
        raise ExportError(f"{function.name}: variadic parameter")
    if re.search(r"[*\[(]", ctype):
        return "ptr"
    words = QUALIFIERS.sub("", ctype).split()
    if result and words == ["void"]:
        return "void"
    for length in range(len(words), 0, -1):
        known = kinds.get(" ".join(words[:length]))
        if known:
            return known
    raise ExportError(f"{function.name}: unsupported type {ctype!r}")


def signature(function: ApiFunction, kinds: dict[str, str]) -> abi.Signature:
    args = tuple(kind_of(function, p, kinds) for p in function.params)
    return abi.Signature(args, kind_of(function, function.result, kinds, result=True))


def listed(names) -> str:
    return ", ".join(sorted(names)) or "(none)"


def export_bindings(functions: list[ApiFunction], kinds: dict[str, str], image: dict[str, int]) -> list[abi.Binding]:
    """One typed export per header function, at the address the image's export table gives that name."""
    declared = {f.name for f in functions}
    if declared != set(image):
        raise ExportError(
            f"il2cpp export names differ: header only: {listed(declared - set(image))}; image only: {listed(set(image) - declared)}"
        )
    return [abi.Binding(image[f.name], f.name, signature(f, kinds)) for f in functions]


def manifest(bindings: list[abi.Binding], functions: list[ApiFunction], source: str) -> dict:
    prototypes = {f.name: f.prototype for f in functions}
    return {
        "exports": [
            {
                "name": b.name,
                "address": b.address,
                "args": list(b.signature.args),
                "result": b.signature.result,
                "prototype": prototypes[b.name],
                "source": source,
            }
            for b in bindings
        ]
    }


def missing(report: dict, required) -> list[str]:
    """The required export names the manifest does not list."""
    present = {row["name"] for row in report["exports"]}
    return [name for name in required if name not in present]


def find_editor(version: str = UNITY_VERSION) -> Path:
    """The installed Unity editor of that version, searching `UNITY_HUB_EDITOR_DIR` first and then the standard roots."""
    roots = [*filter(None, [os.environ.get("UNITY_HUB_EDITOR_DIR")]), *EDITOR_ROOTS]
    for root in roots:
        candidate = Path(root).expanduser() / version
        if candidate.is_dir():
            return candidate
    raise ExportError(f"Unity editor {version} is not installed under {', '.join(roots)}")


def locate_headers(editor: Path) -> tuple[Path, Path]:
    for directory in HEADER_DIRS:
        functions, types = (editor / directory / FUNCTIONS_HEADER), (editor / directory / TYPES_HEADER)
        if functions.is_file() and types.is_file():
            return functions, types
    raise ExportError(f"no {FUNCTIONS_HEADER} and {TYPES_HEADER} under the Unity editor install {editor}")


def load(editor: Path, image: dict[str, int]) -> tuple[list[abi.Binding], dict]:
    """The typed exports for the image's `il2cpp_*` names, with the manifest that reports them."""
    functions_path, types_path = locate_headers(editor)
    functions_text, types_text = functions_path.read_text(), types_path.read_text()
    functions = parse_functions(functions_text)
    bindings = export_bindings(functions, type_kinds(types_text), image)
    source = f"Unity {editor.name} {FUNCTIONS_HEADER}"
    report = manifest(bindings, functions, source) | {
        "unity_version": editor.name,
        "header_sha256": hashlib.sha256(functions_text.encode()).hexdigest(),
        "types_sha256": hashlib.sha256(types_text.encode()).hexdigest(),
    }
    return bindings, report
