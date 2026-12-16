import os
import pytest
import shutil
import struct
import subprocess
import sys
import zipfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

import check_vita_release as release  # noqa: E402

CODE = b"\x00\x01plain game code\x00combat_update\x00ux0:data/megabonk-forest/save\x00"
HARNESS_PATH = b"ux0:data/megabonk-forest/harness"


def make_self(segments, compress=True):
    """Lay out a SELF the way vita-make-fself does: header page, ELF header copy, segment table, then segments."""
    header = bytearray(0x1000)
    elf_offset, table_offset = 160, 320
    header[0:4] = b"SCE\0"
    struct.pack_into("<Q", header, 64, elf_offset)
    struct.pack_into("<Q", header, 88, table_offset)
    header[elf_offset : elf_offset + 4] = b"\x7fELF"
    struct.pack_into("<H", header, elf_offset + 44, len(segments))
    body = bytearray()
    for index, segment in enumerate(segments):
        data = zlib.compress(segment) if compress else segment
        struct.pack_into("<QQQQ", header, table_offset + 32 * index, 0x1000 + len(body), len(data), 2 if compress else 1, 2)
        body += data
    return bytes(header) + bytes(body)


def make_vpk(path, eboot, extra=None):
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as archive:
        archive.writestr("sce_sys/param.sfo", b"PSF\0 TITLE_ID=MBVK00008")
        archive.writestr("eboot.bin", eboot)
        for name, data in (extra or {}).items():
            archive.writestr(name, data)
    return path


def test_release_vpk_with_compressed_segments_passes(tmp_path):
    vpk = make_vpk(tmp_path / "release.vpk", make_self([CODE, b"data segment"]))

    assert release.findings(vpk) == []


def test_harness_path_inside_a_compressed_segment_fails(tmp_path):
    vpk = make_vpk(tmp_path / "leak.vpk", make_self([CODE + HARNESS_PATH, b"data"]))

    found = release.findings(vpk)

    assert found
    assert "eboot.bin" in found[0]
    assert "harness" in found[0]


def test_harness_path_inside_an_uncompressed_segment_fails(tmp_path):
    vpk = make_vpk(tmp_path / "leak.vpk", make_self([CODE, b"x" + HARNESS_PATH], compress=False))

    assert release.findings(vpk)


def test_the_check_ignores_case(tmp_path):
    vpk = make_vpk(tmp_path / "leak.vpk", make_self([CODE + b"COMBAT_HARNESS_DIR"]))

    assert release.findings(vpk)


def test_command_verbs_fail_even_when_the_directory_is_renamed(tmp_path):
    for verb in (b"kill-enemies", b"dismiss-levelup", b"load-level"):
        vpk = make_vpk(tmp_path / f"{verb.decode()}.vpk", make_self([CODE + verb]))

        found = release.findings(vpk)

        assert found, verb
        assert verb.decode() in found[0]


def test_harness_string_in_another_vpk_member_fails(tmp_path):
    vpk = make_vpk(tmp_path / "leak.vpk", make_self([CODE]), {"notes.txt": b"see the harness queue"})

    found = release.findings(vpk)

    assert found
    assert "notes.txt" in found[0]


def test_harness_file_name_inside_the_vpk_fails(tmp_path):
    vpk = make_vpk(tmp_path / "leak.vpk", make_self([CODE]), {"data/harness/readme": b"empty"})

    assert release.findings(vpk)


def test_eboot_that_is_not_a_self_fails_closed(tmp_path):
    vpk = make_vpk(tmp_path / "odd.vpk", b"not a signed executable, contents unknown")

    found = release.findings(vpk)

    assert found
    assert "eboot.bin" in found[0]
    assert "SELF" in found[0]


def test_segment_that_will_not_decompress_fails_closed(tmp_path):
    eboot = bytearray(make_self([CODE]))
    eboot[0x1000 + 8 : 0x1000 + 20] = b"\xff" * 12
    vpk = make_vpk(tmp_path / "corrupt.vpk", bytes(eboot))

    found = release.findings(vpk)

    assert found
    assert "segment 0" in found[0]


def test_segment_table_past_the_end_of_the_file_fails_closed(tmp_path):
    eboot = bytearray(make_self([CODE]))
    struct.pack_into("<Q", eboot, 320, 10**9)
    vpk = make_vpk(tmp_path / "short.vpk", bytes(eboot))

    assert release.findings(vpk)


def test_bare_elf_with_harness_symbols_fails(tmp_path):
    elf = tmp_path / "vita-combat"
    elf.write_bytes(b"\x7fELF" + CODE + b"\0harness_poll\0combat_harness_teleport\0")

    assert release.findings(elf)


def test_bare_elf_without_harness_symbols_passes(tmp_path):
    elf = tmp_path / "vita-combat"
    elf.write_bytes(b"\x7fELF" + CODE)

    assert release.findings(elf) == []


def test_a_bare_self_is_decoded_like_the_one_in_a_vpk(tmp_path):
    path = tmp_path / "vita-combat.self"
    path.write_bytes(make_self([CODE + HARNESS_PATH]))

    assert release.findings(path)


def test_command_line_exits_zero_for_clean_artifacts_and_prints_nothing_to_stderr(tmp_path, capsys):
    vpk = make_vpk(tmp_path / "release.vpk", make_self([CODE]))

    assert release.main([str(vpk)]) == 0
    assert capsys.readouterr().err == ""


def test_command_line_exits_nonzero_and_names_every_failing_artifact(tmp_path, capsys):
    clean = make_vpk(tmp_path / "release.vpk", make_self([CODE]))
    leak = make_vpk(tmp_path / "leak.vpk", make_self([CODE + HARNESS_PATH]))

    assert release.main([str(clean), str(leak)]) == 1

    err = capsys.readouterr().err
    assert "leak.vpk" in err
    assert "release.vpk" not in err


def test_command_line_rejects_a_missing_artifact(tmp_path, capsys):
    assert release.main([str(tmp_path / "absent.vpk")]) == 2
    assert "absent.vpk" in capsys.readouterr().err


def _sdk_available():
    sdk = Path(os.environ.get("VITASDK", Path.home() / ".local" / "opt" / "vitasdk"))
    runtime = ROOT / ".tools" / "vita-runtime"
    return (sdk / "bin" / "arm-vita-eabi-gcc").exists() and runtime.is_dir() and shutil.which("uv") is not None


@pytest.mark.skipif(not _sdk_available(), reason="needs the Vita SDK and the pinned vita-runtime checkout")
def test_real_forest_vpk_passes_and_the_harness_build_of_the_same_variant_fails(tmp_path):
    release_dir, harness_dir = tmp_path / "release", tmp_path / "harness"
    subprocess.run(["bash", "vita/build.sh", "vita", "forest", str(release_dir)], cwd=ROOT, check=True)
    subprocess.run(
        ["bash", "vita/build.sh", "vita", "forest", str(harness_dir)],
        cwd=ROOT,
        env={**os.environ, "COMBAT_HARNESS": "ON"},
        check=True,
    )

    assert release.findings(release_dir / "megabonk-vita-combat.vpk") == []
    leaked = release.findings(harness_dir / "megabonk-vita-combat.vpk")
    assert leaked
    assert any(line.startswith("eboot.bin segment") and "harness" in line for line in leaked)
    assert release.findings(release_dir / "vita-combat") == []
    assert release.findings(harness_dir / "vita-combat")
