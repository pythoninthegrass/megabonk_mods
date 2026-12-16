import json
import pytest
import struct
import sys
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))

import build_vita_offline_assets as assets  # noqa: E402

REAL_ART = Path.home() / "git" / "megabonk_data" / "src" / "art"


def png_header(width, height, color_type=6, bit_depth=8, interlace=0):
    def chunk(tag, payload):
        data = tag + payload
        return struct.pack(">I", len(payload)) + data + struct.pack(">I", zlib.crc32(data) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", width, height, bit_depth, color_type, 0, 0, interlace)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IEND", b"")


@pytest.fixture
def art_dir(tmp_path):
    art = tmp_path / "art"
    art.mkdir()
    for name, size in [("Fox.png", (32, 32)), ("Clank1.png", (16, 16)), ("GhostRed.png", (16, 16))]:
        (art / name).write_bytes(png_header(*size))
    return art


def test_every_slot_is_resolved_or_fallback(art_dir):
    manifest = assets.build_manifest(art_dir)
    resolved = {entry["slot"] for entry in manifest["slots"]}
    fallbacks = {entry["slot"] for entry in manifest["fallbacks"]}
    assert resolved | fallbacks == set(assets.SLOT_CANDIDATES)
    assert not resolved & fallbacks
    for entry in manifest["fallbacks"]:
        assert entry["reason"].strip()


def test_only_present_candidates_resolve(art_dir):
    manifest = assets.build_manifest(art_dir)
    resolved = {entry["slot"]: entry for entry in manifest["slots"]}
    assert resolved["character.fox"]["file"] == "Fox.png"
    assert "character.sir_oofie" not in resolved
    assert any(entry["slot"] == "character.sir_oofie" for entry in manifest["fallbacks"])


def test_geometry_is_recorded_from_the_png_header(art_dir):
    manifest = assets.build_manifest(art_dir)
    fox = next(entry for entry in manifest["slots"] if entry["slot"] == "character.fox")
    assert (fox["width"], fox["height"], fox["bit_depth"], fox["color_type"]) == (32, 32, 8, 6)


def test_manifest_is_deterministic(art_dir):
    first = json.dumps(assets.build_manifest(art_dir), sort_keys=True)
    second = json.dumps(assets.build_manifest(art_dir), sort_keys=True)
    assert first == second


def test_missing_art_directory_is_rejected(tmp_path):
    with pytest.raises(FileNotFoundError):
        assets.build_manifest(tmp_path / "absent")


def test_malformed_png_is_rejected(art_dir):
    (art_dir / "Sword.png").write_bytes(b"not a png at all")
    with pytest.raises(ValueError):
        assets.build_manifest(art_dir)


@pytest.mark.skipif(not REAL_ART.is_dir(), reason="reference art checkout is not present")
def test_real_checkout_freezes_the_known_mapping():
    manifest = assets.build_manifest(REAL_ART)
    resolved = {entry["slot"]: entry for entry in manifest["slots"]}
    assert resolved["character.fox"]["file"] == "Fox.png"
    assert resolved["character.cl4nk"]["file"] == "Clank1.png"
    assert resolved["enemy.ghost_red"]["file"] == "GhostRed.png"
    assert resolved["portal.final"]["file"] == "BossPortalFinal.png"
    assert resolved["deco.tree"]["file"] == "b_tree_Color.png"
    fallbacks = {entry["slot"] for entry in manifest["fallbacks"]}
    assert {"character.sir_oofie", "character.tony", "enemy.normal", "drop.xp"} <= fallbacks
