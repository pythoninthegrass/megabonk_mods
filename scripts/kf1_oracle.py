#!/usr/bin/env python3
"""Scripted Killing Floor 1 pose and screenshot capture for the Mountain Pass oracle.

The game-side half is an UnrealScript mutator (KFOracleCapture) that reads a pose
list, places the player, hides the HUD, calls the console `shot` and logs each pose.
This module is the offline half: pose lists, the mutator's log parsing, the
Unreal-unit to port conversion (delegating to kf1_mountain_pass.world_point) and
BMP to PNG. See docs/kf1-mountain-pass.md and docs/development.md for the build and
run commands. Nothing game-derived is committed; outputs stay under .tools/kf1/oracle.
"""

import argparse
import json
import re
from dataclasses import dataclass
from pathlib import Path

ROTATIONS_PER_TURN = 65536


@dataclass(frozen=True)
class Pose:
    """One camera pose in Unreal units: location plus the pawn rotator and the controller view pitch."""

    id: str
    location: tuple[float, float, float]
    yaw: int
    pitch: int = 0
    roll: int = 0
    view_pitch: int | None = 0

    @classmethod
    def from_dict(cls, data: dict) -> "Pose":
        for key in ("id", "location", "yaw"):
            if key not in data:
                raise ValueError(f"pose is missing {key!r}: {data!r}")
        location = tuple(data["location"])
        if len(location) != 3 or not all(isinstance(n, (int, float)) for n in location):
            raise ValueError(f"pose {data.get('id')!r} location must be three numbers, got {data['location']!r}")
        view = data.get("viewPitch", data.get("view_pitch"))
        return cls(
            id=str(data["id"]),
            location=(float(location[0]), float(location[1]), float(location[2])),
            yaw=int(data["yaw"]),
            pitch=int(data.get("pitch", 0)),
            roll=int(data.get("roll", 0)),
            view_pitch=int(view) if view is not None else 0,
        )


def load_poses(path) -> list[Pose]:
    """Read a JSON pose list and reject duplicate ids so a replay is unambiguous."""
    path = Path(path)
    payload = json.loads(path.read_text())
    poses = [Pose.from_dict(entry) for entry in payload]
    seen: set[str] = set()
    for pose in poses:
        if pose.id in seen:
            raise ValueError(f"duplicate pose id {pose.id!r} in {path}")
        seen.add(pose.id)
    return poses


def signed_rotator(value: int) -> int:
    """An Unreal rotator component folded into its signed-short range, so 64931 reads as -605."""
    value %= ROTATIONS_PER_TURN
    return value - ROTATIONS_PER_TURN if value >= ROTATIONS_PER_TURN // 2 else value


def _permute(vector: tuple[float, float, float]) -> tuple[float, float, float]:
    """Unreal (X forward, Y right, Z up) onto the port's (Z forward, X right, Y up), matching world_point."""
    x, y, z = vector
    return (y, z, x)


def pose_to_unity(pose: Pose) -> tuple[list[float], tuple[float, float, float], tuple[float, float, float]]:
    """The port position plus the camera's forward and up vectors, derived the same way as world_point."""
    import kf1_mountain_pass as kf1

    position = kf1.world_point(list(pose.location), kf1.ORIGIN, kf1.SCALE)
    pitch = pose.view_pitch if pose.view_pitch is not None else pose.pitch
    matrix = kf1.rotation_matrix(signed_rotator(pitch), signed_rotator(pose.yaw), signed_rotator(pose.roll))
    forward = (matrix[0][0], matrix[1][0], matrix[2][0])
    up = (matrix[0][2], matrix[1][2], matrix[2][2])
    return position, _permute(forward), _permute(up)


_POSE_LINE = re.compile(r"LogKFOracle:\s+POSE\s+id=(?P<id>\S+)\s+shot=(?P<shot>\S+)\s+req=(?P<req>[^\s]+)\s+act=(?P<act>[^\s]+)")
_FRAME_LINE = re.compile(
    r"LogKFOracle: FRAME id=(?P<id>\S+) eye_z=(?P<eye_z>-?\d+(?:\.\d+)?) wave=\w+ monsters=\d+"
    r"(?: body_yaw=(?P<body_yaw>-?\d+))?"
)


def _parse_five(field: str) -> dict[str, float]:
    parts = field.split(",")
    if len(parts) != 5:
        raise ValueError(f"expected x,y,z,yaw,view_pitch, got {field!r}")
    x, y, z, yaw, view_pitch = parts
    return {"x": float(x), "y": float(y), "z": float(z), "yaw": int(float(yaw)), "view_pitch": int(float(view_pitch))}


def parse_pose_log(text: str) -> list[dict]:
    """Every 'LogKFOracle: POSE ...' line the mutator logged, with its requested and read-back pose."""
    records = []
    for line in text.splitlines():
        if match := _POSE_LINE.search(line):
            records.append(
                {
                    "id": match["id"],
                    "shot": match["shot"],
                    "req": _parse_five(match["req"]),
                    "act": _parse_five(match["act"]),
                }
            )
    return records


def poses_match(requested: dict, actual: dict, pos_tol: float, rot_tol: int) -> bool:
    """Whether a read-back pose is within pos_tol Unreal units and rot_tol rotation units of what was asked."""
    if any(abs(requested[axis] - actual[axis]) > pos_tol for axis in ("x", "y", "z")):
        return False
    return all(abs(signed_rotator(requested[key] - actual[key])) <= rot_tol for key in ("yaw", "view_pitch"))


def numbered_shots(shots: Path):
    for path in shots.iterdir():
        if match := re.fullmatch(r"Shot(\d+)\.bmp", path.name, re.IGNORECASE):
            yield int(match[1]), path


def capture_shots(records: list[dict], shots: Path, first: int = 0) -> list[Path]:
    names = [record["shot"] for record in records]
    files = {path.name: path for number, path in numbered_shots(shots) if number >= first}
    if not names or len(names) != len(files) or set(names) != files.keys():
        raise ValueError(f"logged screenshots {names} do not match captured BMPs {sorted(files)}")
    return [files[name] for name in names]


def convert_shot(src, out_dir) -> Path:
    """Convert one screenshot BMP to PNG under out_dir and return the PNG path."""
    from PIL import Image

    src, out_dir = Path(src), Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    out = out_dir / f"{src.stem}.png"
    with Image.open(src) as image:
        image.convert("RGB").save(out, "PNG")
    return out


def render_config_ini(poses: list[Pose], section: str = "KFOracle.KFOracleCapture") -> str:
    """Render the mutator's KFOracle.ini so the config array<OraclePose> Poses loads in place."""
    lines = [f"[{section}]\n"]
    for pose in poses:
        x, y, z = pose.location
        lines.append(
            f'Poses=(Id="{pose.id}",Loc=(X={x},Y={y},Z={z}),Yaw={int(pose.yaw)},ViewPitch={int(pose.view_pitch or 0)})\n'
        )
    return "".join(lines)


def _as_the_engine_had_it(pose: Pose, record: dict | None) -> Pose:
    """The requested pose replaced by the read-back values, so the port renders what the game actually had."""
    if record is None:
        return pose
    actual = record["act"]
    return Pose(
        pose.id,
        (actual["x"], actual["y"], actual["z"]),
        int(actual["yaw"]),
        pose.pitch,
        pose.roll,
        int(actual["view_pitch"]),
    )


def verify_poses(poses: list[Pose], log_text: str, pos_tol: float = 1.0, rot_tol: int = 1) -> list[dict]:
    """Pair each requested pose with its POSE log line and carry the port transform for the replay.

    A pose with no log line is reported, not dropped, so a capture that stopped early is visible.
    """
    records: dict[str, dict] = {}
    for record in parse_pose_log(log_text):
        records.setdefault(record["id"], record)

    frames = {match["id"]: match.groupdict() for match in _FRAME_LINE.finditer(log_text)}
    rows = []
    for pose in poses:
        record = records.get(pose.id)
        found = record is not None
        frame = frames.get(pose.id)
        x, y, z = pose.location
        requested = {"x": x, "y": y, "z": z, "yaw": pose.yaw, "view_pitch": pose.view_pitch or 0}
        matched = (
            found
            and poses_match(requested, record["req"], 0.01, 0)
            and poses_match(requested, record["act"], pos_tol, rot_tol)
        )
        if matched and frame and frame["body_yaw"] is not None:
            matched = abs(signed_rotator(pose.yaw - int(frame["body_yaw"]))) <= rot_tol
        recorded_pose = _as_the_engine_had_it(pose, record)
        position, forward, up = pose_to_unity(recorded_pose)
        port = {"position": position, "forward": forward, "up": up}
        if found and frame:
            from kf1_mountain_pass import ORIGIN, SCALE, world_point

            x, y, z = recorded_pose.location
            port["camera_position"] = world_point((x, y, z + float(frame["eye_z"])), ORIGIN, SCALE)
        rows.append(
            {
                "id": pose.id,
                "shot": record["shot"] if found else None,
                "found": found,
                "matched": bool(matched),
                "req": record["req"] if found else None,
                "act": record["act"] if found else None,
                "port": port,
            }
        )
    return rows


def main(argv=None) -> int:
    """CLI: print the pose table a capture logged; nonzero when a pose is missing or drifted."""
    parser = argparse.ArgumentParser(prog="kf1_oracle", description="Verify a KF1 oracle capture against its pose list.")
    sub = parser.add_subparsers(dest="command", required=True)
    verify = sub.add_parser("verify", help="pair each requested pose with its POSE log line")
    verify.add_argument("--poses", required=True, type=Path, help="pose list JSON the capture replayed")
    verify.add_argument("--log", required=True, type=Path, help="the game log holding the POSE lines")
    verify.add_argument("--pos-tol", type=float, default=1.0, help="Unreal units of read-back slack")
    verify.add_argument("--rot-tol", type=int, default=1, help="rotation units (65536 per turn) of slack")
    args = parser.parse_args(argv)

    rows = verify_poses(load_poses(args.poses), args.log.read_text(encoding="latin-1"), args.pos_tol, args.rot_tol)
    print(json.dumps(rows, indent=2))
    return 0 if rows and all(row["matched"] for row in rows) else 1


if __name__ == "__main__":
    raise SystemExit(main())
