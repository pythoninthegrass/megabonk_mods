"""Check the kf1 pack chain: manifest, Unity builder, taskfile wiring and pack inputs."""

import glob
import json
import kf1_mountain_pass as kf1
import level_geometry as geometry
import pytest
import shutil
import subprocess
import yaml
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST_PATH = ROOT / "unity/pack-authoring/packs/kf1/manifest.json"
BUILDER_PATH = ROOT / "unity/pack-authoring/Assets/Editor/Kf1MountainPassPack.cs"
TASKFILE = ROOT / "taskfiles/kf1.yml"
PACK_SOURCES = [
    "unity/pack-authoring/Assets/Editor/Kf1MountainPassPack.cs",
    "unity/pack-authoring/Assets/Editor/PackBuilder.cs",
    "unity/pack-authoring/Assets/Kf1Surface.shader",
    "unity/pack-authoring/packs/kf1/manifest.json",
    "scripts/kf1_mountain_pass.py",
    "scripts/kf1_lighting.py",
    ".tools/kf1/mesh.json",
    ".tools/kf1/export/KF-MountainPass.t3d",
    ".tools/kf1/out/**/*.tga",
]
PACK_GENERATES = [".tools/bundles/windows/kf1", ".tools/bundles/linux/kf1"]
ROOT_TASKFILE = ROOT / "taskfile.yml"


def resolve_unity_bin(env: dict, version: str = "2023.2.22f1") -> str:
    """Run the Taskfile's own UNITY_BIN resolver with a controlled environment.

    Uses the root Taskfile's set: ["e", "u", "pipefail"], so a resolver that aborts when no
    editor is found fails here rather than only in task check.
    """
    script = yaml.safe_load(ROOT_TASKFILE.read_text())["vars"]["UNITY_BIN"]["sh"]
    script = script.replace("{{.UNITY_VERSION}}", version)
    base = {"HOME": str(env.pop("HOME", ROOT)), "PATH": "/usr/bin:/bin"}
    result = subprocess.run(
        ["bash", "-e", "-u", "-o", "pipefail", "-c", script],
        env=base | env,
        capture_output=True,
        text=True,
        cwd=ROOT,
        timeout=60,
    )
    assert result.returncode == 0, result.stderr
    return result.stdout.strip()


def fake_executable(path: Path) -> Path:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("#!/bin/sh\nexit 0\n")
    path.chmod(0o755)
    return path


def test_unity_bin_prefers_an_explicit_unity_bin_over_the_editor(tmp_path):
    want = fake_executable(tmp_path / "custom/Unity")
    assert resolve_unity_bin({"UNITY_BIN": str(want), "UNITY_EDITOR": str(fake_executable(tmp_path / "other/Unity"))}) == str(
        want
    )


def test_unity_bin_honours_the_unity_editor_override(tmp_path):
    want = fake_executable(tmp_path / "hub/Unity")
    assert resolve_unity_bin({"UNITY_EDITOR": str(want)}) == str(want)


def test_unity_bin_asks_the_hub_cli_before_guessing_a_path(tmp_path):
    location = tmp_path / "Applications/Unity/Hub/Editor/2023.2.22f1/Unity.app"
    want = fake_executable(location / "Contents/MacOS/Unity")
    bin_dir = tmp_path / "bin"
    bin_dir.mkdir(parents=True, exist_ok=True)
    cli = bin_dir / "unity"
    cli.write_text(f"#!/bin/sh\nprintf '%s' '{{\"data\":[{{\"version\":\"2023.2.22f1\",\"location\":\"{location}\"}}]}}'\n")
    cli.chmod(0o755)
    jq = shutil.which("jq")
    if jq is None:
        pytest.skip("the resolver's Hub lookup needs jq")
    (bin_dir / "jq").symlink_to(jq)
    assert resolve_unity_bin({"PATH": f"{bin_dir}:/usr/bin:/bin", "UNITY_HUB_EDITOR_DIR": str(tmp_path / "empty")}) == str(want)


def test_unity_bin_reports_nothing_when_no_editor_matches(tmp_path):
    assert resolve_unity_bin({"PATH": "/usr/bin:/bin", "UNITY_HUB_EDITOR_DIR": str(tmp_path / "empty")}, "9999.99.99f1") == ""


def test_no_taskfile_bakes_a_host_or_versioned_unity_path():
    pack_builders = [ROOT_TASKFILE, ROOT / "taskfiles/pack.yml", ROOT / "taskfiles/kf1.yml", ROOT / "taskfiles/thps.yml"]
    for path in pack_builders:
        text = path.read_text()
        for gone in ("/Users/", "/home/", "Unity.app/Contents/MacOS/Unity", "Editor/Unity.exe"):
            assert gone not in text, f"{path.name} hardcodes {gone}"
        assert "2023.2.22f1" not in text.replace('{{.UNITY_VERSION | default "2023.2.22f1"}}', ""), (
            f"{path.name} bakes the editor version outside the UNITY_VERSION default"
        )


# The oracle tasks drive the pose-capture mutator; they add no pack build leg.
ORACLE_TASKS = ("oracle-build", "oracle-capture", "oracle-verify", "oracle-test")


def write_mesh(work: Path, materials: list[dict]) -> None:
    mesh = {"meshes": [], "materials": materials, "collision": {"positions": [], "indices": []}, "perimeter": []}
    (work / "mesh.json").write_text(json.dumps(mesh))


def test_pack_textures_reports_each_referenced_texture_once(tmp_path):
    write_mesh(
        tmp_path,
        [
            {"name": "a.Tex", "texture": "out/A/T.tga", "wrapS": 10497, "wrapT": 10497},
            {"name": "b.Tex", "texture": "out/A/T.tga", "wrapS": 33071, "wrapT": 33071},
        ],
    )
    (tmp_path / "out/A").mkdir(parents=True)
    (tmp_path / "out/A/T.tga").write_bytes(b"tga")
    assert kf1.pack_textures(tmp_path) == [Path("out/A/T.tga")]


def test_pack_textures_ignores_materials_without_a_texture(tmp_path):
    write_mesh(tmp_path, [{"name": "a.Flat", "baseColor": [0.3, 0.3, 0.3, 1.0]}])
    assert kf1.pack_textures(tmp_path) == []


def test_pack_textures_names_the_material_and_texture_of_a_missing_file(tmp_path):
    write_mesh(tmp_path, [{"name": "KillingFloorStatics.TruckShader", "texture": "out/T/TruckOneCanvasDiffuseTGA.tga"}])
    with pytest.raises(ValueError) as error:
        kf1.pack_textures(tmp_path)
    message = str(error.value)
    assert "KillingFloorStatics.TruckShader" in message
    assert "out/T/TruckOneCanvasDiffuseTGA.tga" in message


def test_pack_textures_names_mesh_json_when_it_is_absent(tmp_path):
    with pytest.raises(ValueError) as error:
        kf1.pack_textures(tmp_path)
    assert "mesh.json" in str(error.value)


def test_manifest_matches_the_level_the_converter_writes():
    """The id is baked into saved levels' packs map and bundle catalogIds, so it is pinned, not derived."""
    assert kf1.PACK_ID == "kf1"
    assert kf1.PACK_ASSET == "MountainPass"
    manifest = json.loads(MANIFEST_PATH.read_text())
    assert manifest["id"] == kf1.PACK_ID
    assert manifest["assets"] == [kf1.PACK_ASSET]
    assert manifest["version"] == kf1.PACK_VERSION


def test_the_kf1_pack_asks_the_mod_to_hide_the_stock_horizon_skirt():
    """Mountain Pass owns its own horizon, so the stock fogged skirt must not show; other packs keep it."""
    manifest = json.loads(MANIFEST_PATH.read_text())
    assert manifest["hideStockHorizon"] is True


def test_the_builder_builds_the_pack_and_asset_the_level_places():
    text = BUILDER_PATH.read_text()
    assert f'const string BundleName = "{kf1.PACK_ID}";' in text
    assert f'const string AssetName = "{kf1.PACK_ASSET}";' in text
    assert '"../../../.tools/kf1"' in text
    assert 'Bind("_MainTex", spec.texture)' in text
    assert "Path.Combine(source, texturePath)" in text
    assert "BuildTarget.StandaloneWindows64" in text
    assert "BuildTarget.StandaloneLinux64" in text


def test_the_builder_imports_a_keyed_texture_with_its_alpha():
    """The converter bakes the keyed background transparent; the builder has to keep that alpha on import."""
    text = BUILDER_PATH.read_text()
    assert "public int[] colorKey;" in text
    assert "spec.colorKey" in text
    assert "importer.alphaSource = TextureImporterAlphaSource.FromInput;" in text
    assert "importer.alphaIsTransparency = true;" in text


def test_the_builder_imports_alpha_for_every_surface_that_cuts_with_it():
    """The keyed background of a masked texture lives in that texture's own alpha channel.

    Every cutout in the level, from the pine branch cards to the wire mesh fence, painted that background over the
    world as a black card while the alpha that should have discarded it sat unused in the file: the import only
    carried alpha for the textures the converter had rewritten, and Unity drops the channel of everything else.
    """
    text = BUILDER_PATH.read_text()

    body = text.split("static bool UsesAlpha(MaterialData spec) =>", 1)[1].split(";", 1)[0]
    for mode in ('"MASK"', '"BLEND"', '"TRANSLUCENT"', '"MODULATE"'):
        assert mode in body
    assert "spec.alphaCoverage" in body
    assert "spec.alphaCutoff > 0" in body
    assert 'material.SetFloat("_UseAlpha", UsesAlpha(spec) ? 1 : 0);' in text

    imported = text.split("if (alpha)", 1)[1].split("}", 1)[0]
    assert "importer.alphaSource = TextureImporterAlphaSource.FromInput;" in imported
    assert "importer.alphaIsTransparency = true;" in imported


def test_the_builder_clips_a_sheet_that_blends_by_its_own_alpha():
    """A modulating sheet multiplies the framebuffer, so its keyed texels have to be cut out before they darken it.

    The converter only reports the coverage in the material; the shader can nothing use an alpha channel the
    import threw away or a clip that never runs.
    """
    text = BUILDER_PATH.read_text()
    assert "public bool alphaCoverage;" in text
    assert "spec.alphaCoverage" in text
    assert 'material.SetFloat("_Cutoff", 0.5f);' in text


@pytest.fixture(autouse=True)
def _require_task():
    if shutil.which("task") is None:
        pytest.skip("task is not installed")


def _dry_run(tmp_path: Path, task_name: str = "kf1:pack", *variables: str, force: bool = True) -> str:
    taskfile = tmp_path / "Taskfile.yml"
    taskfile.write_text(
        'version: "3"\nincludes:\n'
        f'  kf1:\n    taskfile: {json.dumps(str(TASKFILE))}\n    dir: {json.dumps(str(ROOT))}\n'
        f'  pack:\n    taskfile: {json.dumps(str(ROOT / "taskfiles/pack.yml"))}\n    dir: {json.dumps(str(ROOT))}\n'
    )
    command = ["task", "--taskfile", str(taskfile), "--dry"]
    if force:
        command.append("--force")
    result = subprocess.run(
        command + [task_name, *variables],
        capture_output=True,
        text=True,
        cwd=ROOT,
        check=True,
    )
    return result.stdout + result.stderr


def test_pack_builds_both_platforms_from_the_converter_inputs(tmp_path):
    commands = _dry_run(tmp_path)
    assert "-executeMethod Kf1MountainPassPack.Build" in commands
    assert "uv run scripts/kf1_mountain_pass.py verify-pack" in commands


def test_the_pack_writes_its_lighting_from_the_exported_t3d_before_unity_runs():
    """The builder binds fog, sun and ambient from lighting.json, so the pack task has to generate it first."""
    tasks = yaml.safe_load(TASKFILE.read_text())["tasks"]
    cmds = [str(cmd) for cmd in tasks["pack"]["cmds"]]
    lighting = [cmd for cmd in cmds if "kf1_lighting.py" in cmd]
    assert lighting, cmds
    assert "--pack .tools/kf1/lighting.json" in lighting[0]
    assert cmds.index(lighting[0]) < next(index for index, cmd in enumerate(cmds) if "verify-pack" in cmd)


def test_pack_rebuilds_only_when_a_pack_input_changes():
    tasks = yaml.safe_load(TASKFILE.read_text())["tasks"]
    assert tasks["pack"]["sources"] == PACK_SOURCES
    assert tasks["pack"]["generates"] == PACK_GENERATES


def test_the_pack_builds_on_the_box_that_runs_it():
    """Both build boxes keep their own KF1 assets current, so there is no remote build leg."""
    tasks = yaml.safe_load(TASKFILE.read_text())["tasks"]
    assert set(tasks) == {"pack", "install", *ORACLE_TASKS}
    text = TASKFILE.read_text()
    for gone in ("KF1_UNITY_HOST", "KF1_UNITY_BIN", "REMOTE_REPO", "rsync", "/usr/bin/ssh"):
        assert gone not in text, gone


def test_every_pack_source_pattern_matches_a_real_file():
    """A pattern that matches nothing makes task rebuild every run and hides a moved input."""
    if not (kf1.WORK / kf1.MESH_NAME).is_file():
        pytest.skip("prepare has not run on this box")
    for pattern in PACK_SOURCES:
        assert glob.glob(str(ROOT / pattern), recursive=True), pattern


def test_the_pack_inputs_on_disk_are_complete():
    if not (kf1.WORK / "mesh.json").exists():
        pytest.skip("prepare has not run on this box")
    textures = kf1.pack_textures(kf1.WORK)
    assert textures
    for relative in textures:
        assert (kf1.WORK / relative).is_file()


def test_the_native_alpha_flags_reach_the_exported_materials():
    """mesh.json is generated from the oracle's audit log, so a material the game alpha-blends cannot be left a cutout.

    The log is only read by prepare, so a mesh.json older than the log puts every soft alpha gradient back on the
    binary-alpha heuristic, which renders a fade as a hard 50% dither.
    """
    if not (kf1.WORK / kf1.MESH_NAME).is_file():
        pytest.skip("prepare has not run on this box")
    log = kf1.WORK / "native-materials.log"
    if not log.is_file():
        pytest.skip("the native material audit has not run on this box")
    flags = {}
    for line in log.read_text(errors="replace").splitlines():
        parts = line.split()
        if len(parts) == 5 and parts[0] == "TEXTURE":
            keys = ("masked", "alphaTexture", "twoSided")
            flags[parts[1].lower()] = dict(zip(keys, (part == "True" for part in parts[2:]), strict=False))
    assert flags, log
    mesh = json.loads((kf1.WORK / kf1.MESH_NAME).read_text())
    offenders = []
    for material in mesh["materials"]:
        entry = flags.get(material.get("name", "").lower())
        if not entry or not entry["alphaTexture"] or entry["masked"]:
            continue
        # A native blend style or additive pass outranks the texture flag, so only the two
        # opaque-family modes can be wrong here.
        if material.get("alphaMode") in ("OPAQUE", "MASK"):
            offenders.append((material.get("name"), material.get("alphaMode")))
    assert offenders == []


def test_the_only_additive_passes_in_the_level_are_the_terrain_layers():
    """The pack lights its additive materials because their weights sum to one; that holds only for the splat layers.

    An additive glow sheet added to the level would fail here, and is the case where lighting the pass would be
    the wrong call.
    """
    if not (kf1.WORK / kf1.MESH_NAME).is_file():
        pytest.skip("prepare has not run on this box")
    mesh = json.loads((kf1.WORK / kf1.MESH_NAME).read_text())
    additive = {
        group.get("name")
        for group in mesh["meshes"]
        for primitive in group["primitives"]
        if mesh["materials"][primitive["material"]].get("alphaMode") == "ADD"
    }
    assert additive == {"Terrain"}


def test_every_written_anchor_rests_on_a_face_gentle_enough_to_stand_on():
    """An anchor on a cliff wall holds nobody: the one the drop probe caught was a 36 degree brush face.

    The player slides off a face that steep and falls away from the anchor, so every spot the converter writes
    has to rest on a face the player stays on.
    """
    if not (kf1.WORK / kf1.MESH_NAME).is_file() or not (kf1.WORK / kf1.LEVEL_NAME).is_file():
        pytest.skip("prepare has not run on this box")
    terrain = kf1.collision_triangles(json.loads((kf1.WORK / kf1.MESH_NAME).read_text())["collision"])
    level = json.loads((kf1.WORK / kf1.LEVEL_NAME).read_text())
    anchors = [level["spawn"]["position"], *level["shrineSpots"], *level["powerupSpots"]]
    steep = []
    for spot in anchors:
        slope = geometry.floor_slope(terrain, (spot[0], spot[1] + 0.5, spot[2]))
        if slope is not None and slope > geometry.STAND_SLOPE_DEGREES:
            steep.append((spot, round(slope, 1)))
    assert steep == []
