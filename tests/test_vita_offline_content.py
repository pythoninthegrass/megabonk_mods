import hashlib
import json
import pytest
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))

import build_vita_offline_content as content  # noqa: E402


@pytest.fixture
def snapshot(tmp_path, monkeypatch):
    source = tmp_path / "source"
    dump = {}
    for collection, id_field in content.COLLECTIONS.values():
        dump[f"{collection}.#"] = 1
        dump[f"{collection}[0].{id_field}"] = f"sample-{collection}"
        dump[f"{collection}[0].nested.value"] = 5

    def write():
        inputs = {
            "src/data/game_data.json": dump,
            "src/achievements_raw.json": [{"internal": "sample_quest"}],
            "src/ach_unlocks.json": {"sample_quest": ["Map", "sample-maps"]},
            "src/challenges.json": [{"asset": "sample_challenge"}],
            "src/loc_en.json": {"sample": "English"},
        }
        hashes = {}
        for relative_path, payload in inputs.items():
            path = source / relative_path
            path.parent.mkdir(parents=True, exist_ok=True)
            encoded = json.dumps(payload).encode()
            path.write_bytes(encoded)
            hashes[relative_path] = hashlib.sha256(encoded).hexdigest()
        monkeypatch.setattr(content, "INPUT_SHA256", hashes)

    write()
    return source, dump, write


def test_builds_deterministic_catalog_with_stable_lookup_keys(snapshot, tmp_path):
    source, _, _ = snapshot
    output = tmp_path / "generated" / "catalog.json"
    content.build_catalog(source, output)
    first = output.read_bytes()
    catalog = json.loads(first)
    assert catalog["release"]["build"] == "21750826"
    assert catalog["catalog"]["maps"]["sample-maps"]["nested.value"] == 5
    assert catalog["quests"]["sample_quest"]["reward"] == ["Map", "sample-maps"]
    assert catalog["challenges"]["sample_challenge"]["asset"] == "sample_challenge"
    content.build_catalog(source, output)
    assert output.read_bytes() == first


def test_bad_input_does_not_replace_existing_catalog(snapshot, tmp_path):
    source, _, _ = snapshot
    output = tmp_path / "catalog.json"
    content.build_catalog(source, output)
    previous = output.read_bytes()
    (source / "src/challenges.json").write_text("[]", encoding="utf-8")

    with pytest.raises(ValueError, match=r"unsupported snapshot: src/challenges\.json"):
        content.build_catalog(source, output)

    assert output.read_bytes() == previous


def test_rejects_missing_or_duplicate_ids(snapshot, tmp_path):
    source, dump, write = snapshot
    dump["maps.#"] = 2
    write()
    with pytest.raises(ValueError, match=r"maps\[1\].*eMap"):
        content.build_catalog(source, tmp_path / "catalog.json")

    dump["maps[1].eMap"] = dump["maps[0].eMap"]
    write()
    with pytest.raises(ValueError, match=r"duplicate.*sample-maps"):
        content.build_catalog(source, tmp_path / "catalog.json")


def test_cli_reports_missing_input_without_output(tmp_path):
    result = subprocess.run(
        [sys.executable, content.__file__, str(tmp_path)],
        cwd=tmp_path,
        capture_output=True,
        text=True,
        check=False,
    )
    assert result.returncode != 0
    assert "src/data/game_data.json" in result.stderr
    assert not (tmp_path / ".tools").exists()
