"""Fail when a Vita release artifact carries the debug command channel."""

import re
import struct
import sys
import zipfile
import zlib
from pathlib import Path

FORBIDDEN = re.compile(rb"harness|kill-enemies|dismiss-levelup|load-level", re.IGNORECASE)
SELF_MAGIC = b"SCE\0"
SELF_ELF_OFFSET_FIELD = 64
SELF_SEGMENT_TABLE_FIELD = 88
ELF_PHNUM_FIELD = 44
SEGMENT_ENTRY = struct.Struct("<QQQQ")
COMPRESSION_NONE, COMPRESSION_ZLIB = 1, 2


def _u64(data, offset):
    return struct.unpack_from("<Q", data, offset)[0]


def self_segments(data):
    """Yield (index, bytes) for each SELF segment, decompressed; raise ValueError when the layout is not understood."""
    if data[:4] != SELF_MAGIC or len(data) < SELF_SEGMENT_TABLE_FIELD + 8:
        raise ValueError("not a SELF (missing SCE header)")
    elf_offset = _u64(data, SELF_ELF_OFFSET_FIELD)
    table = _u64(data, SELF_SEGMENT_TABLE_FIELD)
    if data[elf_offset : elf_offset + 4] != b"\x7fELF":
        raise ValueError("not a SELF (no ELF header at the recorded offset)")
    count = struct.unpack_from("<H", data, elf_offset + ELF_PHNUM_FIELD)[0]
    if count == 0 or table + SEGMENT_ENTRY.size * count > len(data):
        raise ValueError("not a SELF (segment table outside the file)")
    for index in range(count):
        offset, length, compression, _ = SEGMENT_ENTRY.unpack_from(data, table + SEGMENT_ENTRY.size * index)
        raw = data[offset : offset + length]
        if len(raw) != length:
            raise ValueError(f"segment {index} extends past the end of the file")
        if compression == COMPRESSION_ZLIB:
            try:
                raw = zlib.decompress(raw)
            except zlib.error as error:
                raise ValueError(f"segment {index} does not decompress: {error}") from error
        elif compression != COMPRESSION_NONE:
            raise ValueError(f"segment {index} has unknown compression {compression}")
        yield index, raw


def _hits(label, data):
    return [f"{label}: found {match.decode()!r}" for match in sorted({m.group().lower() for m in FORBIDDEN.finditer(data)})]


def _scan_member(label, data):
    found = _hits(label, data)
    if data[:4] != SELF_MAGIC and Path(label).name != "eboot.bin":
        return found
    try:
        for index, segment in self_segments(data):
            found += _hits(f"{label} segment {index}", segment)
    except ValueError as error:
        found.append(f"{label}: cannot inspect SELF, {error}")
    return found


def findings(path):
    """Return one message per forbidden string or uninspectable file in the VPK, SELF or ELF at path."""
    path = Path(path)
    if not zipfile.is_zipfile(path):
        return _scan_member(path.name, path.read_bytes())
    found = []
    with zipfile.ZipFile(path) as archive:
        for info in archive.infolist():
            found += _hits(f"{info.filename} (name)", info.filename.encode())
            if not info.is_dir():
                found += _scan_member(info.filename, archive.read(info))
    return found


def main(argv):
    if not argv:
        print("usage: check_vita_release.py ARTIFACT...", file=sys.stderr)
        return 2
    missing = [name for name in argv if not Path(name).is_file()]
    if missing:
        print("not a file: " + ", ".join(missing), file=sys.stderr)
        return 2
    failed = False
    for name in argv:
        for message in findings(name):
            print(f"{name}: {message}", file=sys.stderr)
            failed = True
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
