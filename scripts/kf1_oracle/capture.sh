#!/usr/bin/env bash
# Run the mutator in the logged-in GUI session and convert its BMPs to PNG.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
GAME="${KF1_GAME:-$HOME/steamapps/common/KillingFloor}"
WINE="${MEGABONK_WINE:-$HOME/Applications/wine11/Wine Devel.app/Contents/Resources/wine/bin/wine}"
WINESERVER="$(dirname "$WINE")/wineserver"
export WINEPREFIX="${KF1_PREFIX:-$REPO/.tools/kf1/oracle/fresh11}"
export USER="${KF1_USER:-crossover}"
export LOGNAME="$USER"
export WINEDEBUG="${WINEDEBUG:--all}"
OUT="${KF1_ORACLE_OUT:-$REPO/.tools/kf1/oracle}"
POSES="${1:-$OUT/poses.json}"
LOG="$OUT/wine.log"
GLOG="$GAME/System/KFOracleCapture.log"
SHOTS="$GAME/ScreenShots"
U="$(id -u)"
LABEL="kf1.capture"
PLIST="$HOME/Library/Application Support/Megabonk/launchd/$LABEL.plist"

command -v launchctl >/dev/null || { echo "kf1:oracle:capture: launchctl not found" >&2; exit 1; }
[ -x "$WINE" ] || { echo "kf1:oracle:capture: no Wine at $WINE" >&2; exit 1; }
[ -x "$WINESERVER" ] || { echo "kf1:oracle:capture: no wineserver at $WINESERVER" >&2; exit 1; }
[ -f "$GAME/System/KFOracle.u" ] || { echo "kf1:oracle:capture: build KFOracle.u first (build.sh)" >&2; exit 1; }
[ -f "$POSES" ] || { echo "kf1:oracle:capture: no pose list at $POSES" >&2; exit 1; }

mkdir -p "$OUT" "$WINEPREFIX" "$SHOTS" "$(dirname "$PLIST")"
RUN="$(mktemp "$GAME/System/KFOracleRun.XXXXXX")"
RUN_NAME="${RUN##*/}"
GAME_INI="$RUN.Game.ini"
USER_INI="$RUN.User.ini"
trap 'rm -f -- "$RUN" "$GAME_INI" "$USER_INI"' EXIT

python3 - "$GAME/System/KillingFloor.ini" "$GAME_INI" <<'PY'
import re
import sys
from pathlib import Path

source, target = map(Path, sys.argv[1:])
game = source.read_text(encoding="latin-1")
if not re.search(r"(?m)^\[Engine\.Engine\]$", game):
    sys.exit("kf1:oracle:capture: missing [Engine.Engine] in KillingFloor.ini")
game = re.sub(r"(?m)^RenderDevice=.*\n", "", game)
game = re.sub(r"(?m)^ServerPackages=KFOracle\n", "", game)
game = game.replace(
    "[Engine.Engine]",
    "[Engine.Engine]\nServerPackages=KFOracle\nRenderDevice=D3DDrv.D3DRenderDevice",
    1,
)
target.write_text(game, encoding="latin-1")
PY

python3 - "$PLIST" "$LABEL" "$WINE" "$GAME/System" "$RUN_NAME" "$LOG" <<'PY'
import os
import plistlib
import sys

plist, label, wine, system, run, log = sys.argv[1:]
with open(plist, "wb") as stream:
    plistlib.dump({
        "EnvironmentVariables": {key: os.environ[key] for key in ("LOGNAME", "USER", "WINEDEBUG", "WINEPREFIX")},
        "Label": label,
        "ProgramArguments": [
            wine, "KillingFloor.exe",
            "KF-MountainPass.rom?Game=KFMod.KFGameType?Mutator=KFOracle.KFOracleCapture?QuickStart=1",
            "-windowed", "-nosplash", "-log=KFOracleCapture.log", "-FORCEFLUSH",
            f"ini={run}.Game.ini", f"userini={run}.User.ini",
        ],
        "RunAtLoad": True,
        "StandardErrorPath": log,
        "StandardOutPath": log,
        "WorkingDirectory": system,
    }, stream)
PY

# Stop the capture prefix so orphaned Wine processes cannot affect the next launch.
wipe_wine() {
    "$WINESERVER" -k 2>/dev/null || true
    "$WINESERVER" -w
}

wait_for() { # pattern deadline_seconds -> 0 found, 1 timeout
    local pat="$1" deadline=$(( $(date +%s) + $2 ))
    while [ "$(date +%s)" -lt "$deadline" ]; do
        if grep -aq "$pat" "$GLOG" 2>/dev/null; then return 0; fi
        sleep 3
    done
    return 1
}

ATTEMPTS="${KF1_ORACLE_ATTEMPTS:-3}"
STATUS="incomplete"
for attempt in $(seq 1 "$ATTEMPTS"); do
    echo "kf1:oracle:capture: attempt $attempt/$ATTEMPTS ..."
    launchctl bootout "gui/$U/$LABEL" 2>/dev/null || true
    wipe_wine
    sleep 3
    : > "$LOG"
    rm -f "$GLOG"
    FIRST_SHOT="$(PYTHONPATH="$REPO/scripts" python3 - "$POSES" "$GLOG" "$USER_INI" "$SHOTS" <<'PY'
import re
import sys
from pathlib import Path

import kf1_oracle as oracle

poses_path, game_log, user_ini, shots = map(Path, sys.argv[1:])
poses = oracle.load_poses(poses_path)
if not poses:
    sys.exit("kf1:oracle:capture: the pose list is empty")
first = max((n for n, _ in oracle.numbered_shots(shots)), default=-1) + 1
(game_log.parent / "KFOracle.ini").write_text(oracle.render_config_ini(poses) + f"FirstShotNumber={first}\n")
user = (game_log.parent / "User.ini").read_text(encoding="latin-1")
user = re.sub(r"(?msi)^\[Screenshots\]\n.*?(?=^\[|\Z)", "", user)
user_ini.write_text(
    f"{user.rstrip()}\n\n[Screenshots]\nShotMask=Shot%c\nShotCount={first}\nShotDir=..\\ScreenShots\n",
    encoding="latin-1",
)
print(first)
PY
)"
    echo "kf1:oracle:capture: launching game with mutator ..."
    launchctl bootstrap "gui/$U" "$PLIST" || { echo "  bootstrap failed"; sleep 3; continue; }

    if ! wait_for 'Log file open' "${KF1_ORACLE_PRELOG_TIMEOUT:-35}"; then
        echo "kf1:oracle:capture: attempt $attempt stalled before game logging; retrying (fast)"
        continue
    fi
    if ! wait_for 'KFOracleCapture loaded' "${KF1_ORACLE_LOAD_TIMEOUT:-75}"; then
        echo "kf1:oracle:capture: attempt $attempt logged but never loaded the mutator; retrying"
        continue
    fi
    if wait_for 'KFOracleCapture done' "${KF1_ORACLE_DONE_TIMEOUT:-120}" &&
        wait_for 'Log file closed' 20; then
        STATUS="done"
        break
    fi
    echo "kf1:oracle:capture: attempt $attempt loaded but never finished; retrying"
done

launchctl bootout "gui/$U/$LABEL" 2>/dev/null || true
wipe_wine
sleep 2
echo "kf1:oracle:capture: status=$STATUS"

[ -f "$GLOG" ] && cp "$GLOG" "$OUT/KFOracleCapture.log"
grep -a 'LogKFOracle' "$GLOG" 2>/dev/null || true
[ "$STATUS" = "done" ] || { echo "kf1:oracle:capture: capture incomplete after $ATTEMPTS attempt(s); see $GLOG" >&2; exit 1; }

# Convert every produced BMP to PNG under the oracle dir (PIL lives in the project venv).
PYTHONPATH="$REPO/scripts" uv run --project "$REPO" --no-sync python - "$SHOTS" "$OUT" "$POSES" "$GLOG" "$FIRST_SHOT" <<'PY'
import shutil
import sys
from pathlib import Path

import kf1_oracle as oracle

shots, out, poses, game_log = map(Path, sys.argv[1:5])
first = int(sys.argv[5])
log_text = game_log.read_text(encoding="latin-1")
records = oracle.parse_pose_log(log_text)
expected = oracle.load_poses(poses)
if [record["id"] for record in records] != [pose.id for pose in expected]:
    sys.exit("kf1:oracle:capture: logged poses do not match the pose list")
try:
    bmps = oracle.capture_shots(records, shots, first)
except ValueError as exc:
    sys.exit(f"kf1:oracle:capture: {exc}")
(out / "bmp").mkdir(exist_ok=True)
for bmp in bmps:
    png = oracle.convert_shot(bmp, out / "shots")
    shutil.move(bmp, out / "bmp" / bmp.name)
    print(f"  {bmp.name} -> {png}")
if not all(row["matched"] for row in oracle.verify_poses(expected, log_text)):
    sys.exit("kf1:oracle:capture: pose drift; see the game log for read-back values")
PY
