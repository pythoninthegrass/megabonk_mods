"""Tests for the KF1 oracle pose/screenshot helper.

Covers pose-list loading, the Unreal-pose to port
conversion checked against kf1_mountain_pass.world_point, mutator log parsing,
the verified pose table built from a captured log, and BMP to PNG conversion.
Capture cleanup is checked with stubbed Wine and launchctl commands.
"""

import json
import kf1_mountain_pass as kf1
import kf1_oracle as oracle
import math
import os
import plistlib
import pytest
import subprocess
import sys
import yaml
from pathlib import Path
from PIL import Image

TASKFILE = Path(__file__).resolve().parents[1] / "taskfiles/kf1.yml"


def test_capture_cleanup_only_stops_the_configured_wine_prefix(tmp_path, monkeypatch):
    script = Path(__file__).resolve().parents[1] / "scripts/kf1_oracle/capture.sh"
    system = tmp_path / "game/System"
    system.mkdir(parents=True)
    (system / "KFOracle.u").touch()
    game_ini = system / "KillingFloor.ini"
    game_ini.write_text("[Engine.Engine]\nRenderDevice=D3D9Drv.D3D9RenderDevice\n")
    user_ini = system / "User.ini"
    user_ini.write_text("[Screenshots]\nShotCount=4\nShotMask=Other%c\n")
    shots = system.parent / "ScreenShots"
    shots.mkdir()
    (shots / "Shot00007.bmp").touch()
    source_bmp = tmp_path / "fixture.bmp"
    Image.new("RGB", (8, 8)).save(source_bmp)
    (tmp_path / "Library/Application Support/Megabonk/launchd").mkdir(parents=True)
    poses = tmp_path / "poses.json"
    poses.write_text('[{"id":"spawn","location":[0,0,0],"yaw":0}]')
    prefix = tmp_path / "KF1 prefix"
    calls = tmp_path / "cleanup"
    bin_dir = tmp_path / "bin"
    bin_dir.mkdir()
    commands = {
        "wine": "exit 0",
        "wineserver": 'printf "%s|%s\\n" "$WINEPREFIX" "$*" >> "$CLEANUP_LOG"',
        "pkill": 'printf "global|%s\\n" "$*" >> "$CLEANUP_LOG"',
        "launchctl": (
            'if [ "$1" = bootstrap ]; then printf "%s\\n" "Log file open" '
            '"KFOracleCapture loaded" "LogKFOracle: POSE id=spawn shot=Shot00008.bmp req=0,0,0,0,0 act=0,0,0,0,0" '
            '"KFOracleCapture done" "Log file closed" '
            '> "$KF1_GAME/System/KFOracleCapture.log"; '
            'cp "$KF1_GAME/System"/KFOracleRun.*.User.ini "$CAPTURE_INI"; '
            'cp "$SOURCE_BMP" "$KF1_GAME/ScreenShots/Shot00008.bmp"; fi'
        ),
        "sleep": "exit 0",
        "uv": 'shift 5; exec "$TEST_PYTHON" "$@"',
    }
    for name, command in commands.items():
        executable = bin_dir / name
        executable.write_text(f"#!/bin/sh\n{command}\n")
        executable.chmod(0o755)

    monkeypatch.setenv("PATH", f"{bin_dir}:{os.environ['PATH']}")
    monkeypatch.setenv("HOME", str(tmp_path))
    monkeypatch.setenv("MEGABONK_WINE", str(bin_dir / "wine"))
    monkeypatch.setenv("KF1_GAME", str(system.parent))
    monkeypatch.setenv("KF1_PREFIX", str(prefix))
    monkeypatch.setenv("KF1_ORACLE_OUT", str(tmp_path / "oracle"))
    monkeypatch.setenv("KF1_ORACLE_ATTEMPTS", "1")
    monkeypatch.setenv("CLEANUP_LOG", str(calls))
    monkeypatch.setenv("SOURCE_BMP", str(source_bmp))
    monkeypatch.setenv("TEST_PYTHON", sys.executable)
    capture_ini = tmp_path / "capture.ini"
    monkeypatch.setenv("CAPTURE_INI", str(capture_ini))
    result = subprocess.run(
        ["bash", str(script), str(poses)], capture_output=True, text=True, timeout=10
    )

    assert result.returncode == 0, result.stdout + result.stderr
    assert calls.read_text().splitlines() == [f"{prefix}|-k", f"{prefix}|-w"] * 2
    plist = tmp_path / "Library/Application Support/Megabonk/launchd/kf1.capture.plist"
    args = plistlib.loads(plist.read_bytes())["ProgramArguments"]
    assert args[2].endswith("?QuickStart=1")
    assert "-FORCEFLUSH" in args
    assert "ShotCount=8" in capture_ini.read_text()
    assert "ShotMask=Shot%c" in capture_ini.read_text()
    assert user_ini.read_text() == "[Screenshots]\nShotCount=4\nShotMask=Other%c\n"
    assert game_ini.read_text() == "[Engine.Engine]\nRenderDevice=D3D9Drv.D3D9RenderDevice\n"
    assert (shots / "Shot00007.bmp").is_file()
    assert (tmp_path / "oracle/bmp/Shot00008.bmp").read_bytes() == source_bmp.read_bytes()
    assert (tmp_path / "oracle/shots/Shot00008.png").is_file()
    assert "FirstShotNumber=8" in (system / "KFOracle.ini").read_text()


def test_pose_from_dict_reads_all_fields():
    pose = oracle.Pose.from_dict(
        {
            "id": "spawn",
            "location": [1253.5, -220.0, 42.0],
            "yaw": 12288,
            "pitch": 0,
            "roll": 0,
            "viewPitch": 64931,
        }
    )
    assert pose.id == "spawn"
    assert pose.location == (1253.5, -220.0, 42.0)
    assert pose.yaw == 12288
    assert pose.pitch == 0
    assert pose.roll == 0
    assert pose.view_pitch == 64931


def test_pose_defaults_pitch_roll_and_view():
    pose = oracle.Pose.from_dict({"id": "x", "location": [0, 0, 0], "yaw": 0})
    assert pose.pitch == 0 and pose.roll == 0 and pose.view_pitch == 0


def test_pose_rejects_bad_location_and_missing_fields():
    with pytest.raises(ValueError):
        oracle.Pose.from_dict({"id": "bad", "location": [1, 2], "yaw": 0})
    with pytest.raises(ValueError):
        oracle.Pose.from_dict({"id": "bad", "yaw": 0})
    with pytest.raises(ValueError):
        oracle.Pose.from_dict({"location": [0, 0, 0], "yaw": 0})


def test_load_poses_round_trips_json(tmp_path):
    payload = [
        {"id": "spawn", "location": [0, 0, 0], "yaw": 0},
        {"id": "lake", "location": [10, 20, 30], "yaw": 16384, "viewPitch": 63000},
    ]
    path = tmp_path / "poses.json"
    path.write_text(json.dumps(payload))
    poses = oracle.load_poses(path)
    assert [p.id for p in poses] == ["spawn", "lake"]
    assert poses[1].location == (10, 20, 30)
    assert poses[1].view_pitch == 63000


def test_load_poses_rejects_duplicate_ids(tmp_path):
    payload = [
        {"id": "dup", "location": [0, 0, 0], "yaw": 0},
        {"id": "dup", "location": [1, 1, 1], "yaw": 0},
    ]
    path = tmp_path / "poses.json"
    path.write_text(json.dumps(payload))
    with pytest.raises(ValueError):
        oracle.load_poses(path)


def test_rotator_signed_short_wrap():
    assert oracle.signed_rotator(0) == 0
    assert oracle.signed_rotator(16384) == 16384
    assert oracle.signed_rotator(32767) == 32767
    assert oracle.signed_rotator(32768) == -32768
    assert oracle.signed_rotator(64931) == -605
    assert oracle.signed_rotator(65536) == 0
    assert oracle.signed_rotator(-1) == -1


def test_pose_position_matches_world_point():
    # The port position must be exactly kf1_mountain_pass.world_point, no re-derivation.
    pose = oracle.Pose("probe", (1253.5, -220.0, 42.0), 4096, 0, 0, -605)
    pos, *_ = oracle.pose_to_unity(pose)
    assert pos == kf1.world_point([1253.5, -220.0, 42.0], kf1.ORIGIN, kf1.SCALE)


def test_pose_position_axis_permutation():
    def pos_at(ue):
        return oracle.pose_to_unity(oracle.Pose("p", ue, 0, 0, 0, 0))[0]

    s = kf1.SCALE
    assert pos_at((100, 0, 0)) == pytest.approx([0, 0, s * 100])  # UE forward -> port +Z
    assert pos_at((0, 100, 0)) == pytest.approx([s * 100, 0, 0])  # UE right -> port +X
    assert pos_at((0, 0, 100)) == pytest.approx([0, s * 100, 0])  # UE up -> port +Y


def _forward(pose):
    return oracle.pose_to_unity(pose)[1]


def test_pose_forward_at_yaw_zero_faces_port_north():
    _, fwd, _up = oracle.pose_to_unity(oracle.Pose("p", (0, 0, 0), 0, 0, 0, 0))
    assert fwd == pytest.approx((0.0, 0.0, 1.0))


def test_pose_forward_ninety_yaw_turns_to_port_east():
    _, fwd, _up = oracle.pose_to_unity(oracle.Pose("p", (0, 0, 0), 16384, 0, 0, 0))
    assert fwd == pytest.approx((1.0, 0.0, 0.0))


def test_pose_forward_negative_viewpitch_looks_down():
    # viewPitch -8192 is 45 degrees below level; the port's up axis is Y, so it tilts toward -Y.
    _, fwd, _up = oracle.pose_to_unity(oracle.Pose("p", (0, 0, 0), 0, 0, 0, -8192))
    assert fwd[1] < -0.5
    assert math.isclose(fwd[1], -math.sqrt(0.5), abs_tol=1e-6)


def test_pose_up_stays_near_port_up_when_level():
    _pos, _fwd, up = oracle.pose_to_unity(oracle.Pose("p", (0, 0, 0), 5000, 0, 0, 0))
    assert up == pytest.approx((0.0, 1.0, 0.0), abs=1e-6)


def test_pose_falls_back_to_pitch_when_view_pitch_absent():
    pose = oracle.Pose("p", (0, 0, 0), 0, 0, 0, None)
    pose_view_zero = oracle.Pose("p", (0, 0, 0), 0, -8192, 0, None)
    # With view pitch absent, the pawn pitch drives the view.
    assert oracle.pose_to_unity(pose)[1] == pytest.approx((0.0, 0.0, 1.0))
    assert oracle.pose_to_unity(pose_view_zero)[1][1] < -0.5


SAMPLE_LOG = """
Log: Bringing Level KF-MountainPass.myLevel up for play
LogKFOracle: POSE id=spawn shot=Shot00003.bmp req=1253.5,-220.0,42.0,12288,64931 act=1253.5,-220.0,42.0,12288,64931
Log: something else
LogKFOracle: POSE id=lake shot=Shot00004.bmp req=-400.0,900.0,-10.0,49152,0 act=-400.0,900.0,-10.0,49152,0
"""


def test_parse_pose_log_reads_requested_and_actual():
    records = oracle.parse_pose_log(SAMPLE_LOG)
    assert [r["id"] for r in records] == ["spawn", "lake"]
    assert records[0]["shot"] == "Shot00003.bmp"
    assert records[0]["req"] == {"x": 1253.5, "y": -220.0, "z": 42.0, "yaw": 12288, "view_pitch": 64931}
    assert records[1]["act"] == {"x": -400.0, "y": 900.0, "z": -10.0, "yaw": 49152, "view_pitch": 0}


def test_pose_log_positions_match_requested_within_tolerance():
    records = oracle.parse_pose_log(SAMPLE_LOG)
    for record in records:
        assert oracle.poses_match(record["req"], record["act"], pos_tol=1.0, rot_tol=1)


def test_pose_log_reports_mismatch_beyond_tolerance():
    drifted = "LogKFOracle: POSE id=x shot=Shot00001.bmp req=0.0,0.0,0.0,0,0 act=5.0,0.0,0.0,0,0"
    record = oracle.parse_pose_log(drifted)[0]
    assert not oracle.poses_match(record["req"], record["act"], pos_tol=1.0, rot_tol=1)


def _pose(pose_id, location, yaw=0, view_pitch=0):
    return oracle.Pose(pose_id, location, yaw, 0, 0, view_pitch)


def test_verify_poses_pairs_each_requested_pose_with_its_log_record():
    poses = [
        _pose("spawn", (1253.5, -220.0, 42.0), 12288, 64931),
        _pose("lake", (-400.0, 900.0, -10.0), 49152),
    ]
    rows = oracle.verify_poses(poses, SAMPLE_LOG)
    assert [row["id"] for row in rows] == ["spawn", "lake"]
    assert [row["found"] for row in rows] == [True, True]
    assert [row["matched"] for row in rows] == [True, True]
    assert rows[0]["shot"] == "Shot00003.bmp"


def test_verify_poses_reports_a_pose_that_never_logged():
    rows = oracle.verify_poses([_pose("missing", (0.0, 0.0, 0.0))], SAMPLE_LOG)
    assert rows[0]["found"] is False
    assert rows[0]["matched"] is False
    assert rows[0]["act"] is None


def test_verify_poses_flags_a_pose_the_engine_moved():
    log = "LogKFOracle: POSE id=spawn shot=Shot00000.bmp req=0.0,0.0,0.0,0,0 act=9.0,0.0,0.0,0,0"
    rows = oracle.verify_poses([_pose("spawn", (0.0, 0.0, 0.0))], log, pos_tol=1.0, rot_tol=1)
    assert rows[0]["found"] is True
    assert rows[0]["matched"] is False


def test_verify_poses_rejects_a_log_from_another_pose_list():
    rows = oracle.verify_poses([_pose("spawn", (0.0, 0.0, 0.0))], SAMPLE_LOG)
    assert rows[0]["found"] is True
    assert rows[0]["matched"] is False


def test_capture_pairs_exactly_one_bmp_with_each_pose(tmp_path):
    (tmp_path / "Shot00003.bmp").touch()
    (tmp_path / "Shot00004.bmp").touch()
    records = oracle.parse_pose_log(SAMPLE_LOG)
    assert oracle.capture_shots(records, tmp_path) == [
        tmp_path / "Shot00003.bmp",
        tmp_path / "Shot00004.bmp",
    ]
    with pytest.raises(ValueError, match="BMPs"):
        oracle.capture_shots(records[:1], tmp_path)
    with pytest.raises(ValueError, match="BMPs"):
        oracle.capture_shots(records[:1] * 2, tmp_path)


def test_verify_poses_honours_a_loosened_tolerance():
    log = "LogKFOracle: POSE id=spawn shot=Shot00000.bmp req=0.0,0.0,0.0,0,0 act=9.0,0.0,0.0,0,0"
    rows = oracle.verify_poses([_pose("spawn", (0.0, 0.0, 0.0))], log, pos_tol=10.0, rot_tol=1)
    assert rows[0]["matched"] is True


def test_verify_poses_computes_the_port_from_what_the_engine_had():
    log = "LogKFOracle: POSE id=spawn shot=Shot00000.bmp req=0.0,0.0,0.0,0,0 act=100.0,0.0,0.0,0,0"
    row = oracle.verify_poses([_pose("spawn", (0.0, 0.0, 0.0))], log)[0]
    expected = oracle.pose_to_unity(_pose("spawn", (100.0, 0.0, 0.0)))
    assert row["port"]["position"] == pytest.approx(expected[0])
    assert row["port"]["forward"] == pytest.approx(expected[1])


def test_verify_poses_converts_the_captured_eye_height_for_the_port_camera():
    log = SAMPLE_LOG + "\nLogKFOracle: FRAME id=spawn eye_z=44.00 wave=True monsters=0\n"
    pose = _pose("spawn", (1253.5, -220.0, 42.0), 12288, 64931)
    row = oracle.verify_poses([pose], log)[0]
    assert row["port"]["position"] == pytest.approx(kf1.world_point(pose.location, kf1.ORIGIN, kf1.SCALE))
    assert row["port"]["camera_position"] == pytest.approx(kf1.world_point((1253.5, -220, 86), kf1.ORIGIN, kf1.SCALE))


def test_verify_poses_checks_the_pawn_yaw_displayed_by_showdebug():
    log = SAMPLE_LOG + "\nLogKFOracle: FRAME id=spawn eye_z=44.00 wave=True monsters=0 body_yaw=12291\n"
    pose = _pose("spawn", (1253.5, -220.0, 42.0), 12288, 64931)
    assert oracle.verify_poses([pose], log)[0]["matched"] is False


def test_verify_poses_still_gives_a_port_for_a_pose_that_never_logged():
    pose = _pose("missing", (0.0, 0.0, 0.0), 16384)
    row = oracle.verify_poses([pose], SAMPLE_LOG)[0]
    assert row["port"]["forward"] == pytest.approx(oracle.pose_to_unity(pose)[1])


def _write_inputs(tmp_path, poses, log_text):
    pose_file = tmp_path / "poses.json"
    pose_file.write_text(
        json.dumps([{"id": p.id, "location": list(p.location), "yaw": p.yaw, "viewPitch": p.view_pitch} for p in poses])
    )
    log_file = tmp_path / "KillingFloor.log"
    log_file.write_text(log_text)
    return pose_file, log_file


def test_main_prints_the_pose_table_and_exits_zero_when_all_matched(tmp_path, capsys):
    poses = [_pose("spawn", (1253.5, -220.0, 42.0), 12288, 64931), _pose("lake", (-400.0, 900.0, -10.0), 49152)]
    pose_file, log_file = _write_inputs(tmp_path, poses, SAMPLE_LOG)
    code = oracle.main(["verify", "--poses", str(pose_file), "--log", str(log_file)])
    assert code == 0
    rows = json.loads(capsys.readouterr().out)
    assert [row["id"] for row in rows] == ["spawn", "lake"]


def test_main_exits_nonzero_when_a_pose_is_missing_from_the_log(tmp_path, capsys):
    poses = [_pose("spawn", (1253.5, -220.0, 42.0), 12288, 64931), _pose("lake", (-400.0, 900.0, -10.0), 49152)]
    poses.append(_pose("trader", (4816.0, -3464.0, 488.0)))
    pose_file, log_file = _write_inputs(tmp_path, poses, SAMPLE_LOG)
    code = oracle.main(["verify", "--poses", str(pose_file), "--log", str(log_file)])
    assert code == 1
    rows = json.loads(capsys.readouterr().out)
    assert [row["matched"] for row in rows] == [True, True, False]


def test_convert_shot_bmp_to_png(tmp_path):
    shots = tmp_path / "ScreenShots"
    shots.mkdir()
    src = shots / "Shot00001.bmp"
    Image.new("RGB", (64, 40), (12, 34, 56)).save(src)
    out_dir = tmp_path / "oracle"
    out = oracle.convert_shot(src, out_dir)
    assert out == out_dir / "Shot00001.png"
    assert out.exists()
    with Image.open(out) as img:
        assert img.size == (64, 40)
        assert img.getpixel((0, 0)) == (12, 34, 56)


def test_render_config_ini_formats_pose_array():
    poses = [
        oracle.Pose("spawn", (1208.5, -1708.0, 974.5), 24592, 0, 0, 0),
        oracle.Pose("lake", (-400.0, 900.0, -10.0), 49152, 0, 0, 60000),
    ]
    ini = oracle.render_config_ini(poses)
    assert "[KFOracle.KFOracleCapture]" in ini
    assert 'Poses=(Id="spawn",Loc=(X=1208.5,Y=-1708.0,Z=974.5),Yaw=24592,ViewPitch=0)' in ini
    assert 'Poses=(Id="lake",Loc=(X=-400.0,Y=900.0,Z=-10.0),Yaw=49152,ViewPitch=60000)' in ini
    # Every pose becomes one Poses= line (plus the section header).
    assert ini.count("Poses=(") == 2


def test_render_config_ini_empty_is_header_only():
    assert oracle.render_config_ini([]) == "[KFOracle.KFOracleCapture]\n"


def test_every_kf1_task_has_commands():
    """A task with a desc but no cmds exits 0 having done nothing, which docs name as the build step."""
    tasks = yaml.safe_load(TASKFILE.read_text())["tasks"]
    assert tasks, "the kf1 taskfile declares no tasks"
    for name, task in tasks.items():
        assert task.get("cmds"), f"kf1:{name} has no cmds"


def test_oracle_build_compiles_the_mutator_with_the_build_script():
    cmds = " ".join(yaml.safe_load(TASKFILE.read_text())["tasks"]["oracle-build"]["cmds"])
    assert "scripts/kf1_oracle/build.sh" in cmds
