#!/usr/bin/env bash
# Scripted KF1 pose capture: renders KFOracle.ini from poses.json, launches the game
# in the logged-in GUI session with the mutator, waits for every pose to log, then
# converts the BMPs to PNG under the oracle output dir.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
GAME="${KF1_GAME:-$HOME/steamapps/common/KillingFloor}"
WINE="${MEGABONK_WINE:-$HOME/Applications/wine11/Wine Devel.app/Contents/Resources/wine/bin/wine}"
export WINEPREFIX="${KF1_PREFIX:-$HOME/Library/Application Support/CrossOver/Bottles/Steam}"
export USER="${KF1_USER:-crossover}"
export LOGNAME="$USER"
export WINEDEBUG="${WINEDEBUG:--all}"
OUT="${KF1_ORACLE_OUT:-$REPO/.tools/kf1/oracle}"
POSES="${1:-$OUT/poses.json}"
LOG="/tmp/kf1-wine.log"
U="$(id -u)"
LABEL="kf1.capture"
PLIST="$HOME/Library/Application Support/Megabonk/launchd/$LABEL.plist"

command -v launchctl >/dev/null || { echo "kf1:oracle:capture: launchctl not found" >&2; exit 1; }
[ -x "$WINE" ] || { echo "kf1:oracle:capture: no Wine at $WINE" >&2; exit 1; }
[ -f "$GAME/System/KFOracle.u" ] || { echo "kf1:oracle:capture: build KFOracle.u first (build.sh)" >&2; exit 1; }
[ -f "$POSES" ] || { echo "kf1:oracle:capture: no pose list at $POSES" >&2; exit 1; }

# Render the mutator's config from the pose list.
PYTHONPATH="$REPO/scripts" python3 - "$POSES" "$GAME/System/KFOracle.ini" <<'PY'
import sys
import kf1_oracle as oracle

poses = oracle.load_poses(sys.argv[1])
open(sys.argv[2], "w").write(oracle.render_config_ini(poses))
print(f"kf1:oracle:capture: rendered {len(poses)} pose(s) -> {sys.argv[2]}")
PY

# Make sure the game loads the package at startup.
[ -f "$GAME/System/KillingFloor.ini.bak-kforacle" ] || cp "$GAME/System/KillingFloor.ini" "$GAME/System/KillingFloor.ini.bak-kforacle"
python3 - "$GAME/System/KillingFloor.ini" <<'PY'
import sys
from pathlib import Path

p = Path(sys.argv[1])
t = p.read_text()
if "ServerPackages=KFOracle" not in t:
    if "[Engine.Engine]" in t:
        t = t.replace("[Engine.Engine]", "[Engine.Engine]\nServerPackages=KFOracle", 1)
    else:
        sys.exit("kf1:oracle:capture: no [Engine.Engine] to add ServerPackages")
    p.write_text(t)
    print("kf1:oracle:capture: added ServerPackages=KFOracle")
PY

# Deterministic screenshot numbering: clear the dir (back up prior shots once).
SHOTS="$GAME/ScreenShots"
mkdir -p "$SHOTS"
if compgen -G "$SHOTS/*.bmp" >/dev/null; then
    BK="$SHOTS/pre-capture-$(date +%s)"
    mkdir -p "$BK" && mv "$SHOTS"/*.bmp "$BK"/ 2>/dev/null || true
fi

: > "$LOG"
rm -f "$GAME/System/KillingFloor.log"

cat > "$PLIST" <<PL
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>EnvironmentVariables</key>
  <dict>
    <key>LOGNAME</key><string>$USER</string>
    <key>USER</key><string>$USER</string>
    <key>WINEDEBUG</key><string>$WINEDEBUG</string>
    <key>WINEPREFIX</key><string>$WINEPREFIX</string>
  </dict>
  <key>KeepAlive</key><false/>
  <key>Label</key><string>$LABEL</string>
  <key>ProgramArguments</key><array>
    <string>$WINE</string>
    <string>KillingFloor.exe</string>
    <string>KF-MountainPass.rom?Game=KFMod.KFGameType?Mutator=KFOracle.KFOracleCapture</string>
    <string>-windowed</string>
  </array>
  <key>RunAtLoad</key><true/>
  <key>StandardErrorPath</key><string>$LOG</string>
  <key>StandardOutPath</key><string>$LOG</string>
  <key>WorkingDirectory</key><string>$GAME/System</string>
</dict>
</plist>
PL

# A game killed at a timeout leaves orphaned wineserver/winedevice processes, and the next
# launch then hangs at D3D window creation with an empty KillingFloor.log, so take the whole
# prefix down between attempts rather than killing only the game.
wipe_wine() {
    pkill -9 -f "KillingFloor.exe" 2>/dev/null || true
    pkill -9 -f "start.exe /exec KillingFloor" 2>/dev/null || true
    pkill -9 -x wine 2>/dev/null || true
    pkill -9 -x wine64 2>/dev/null || true
    pkill -9 -f "wineserver" 2>/dev/null || true
    pkill -9 -f "winedevice.exe" 2>/dev/null || true
    for _ in $(seq 1 10); do
        ps -ax -o comm 2>/dev/null | grep -qiE "wineserver|KillingFloor.exe$" || return 0
        sleep 1
    done
}

wait_for() { # pattern deadline_seconds -> 0 found, 1 timeout
    local pat="$1" deadline=$(( $(date +%s) + $2 ))
    while [ "$(date +%s)" -lt "$deadline" ]; do
        if grep -aq "$pat" "$GLOG" "$LOG" 2>/dev/null; then return 0; fi
        sleep 3
    done
    return 1
}

GLOG="$GAME/System/KillingFloor.log"
ATTEMPTS="${KF1_ORACLE_ATTEMPTS:-3}"
STATUS="incomplete"
for attempt in $(seq 1 "$ATTEMPTS"); do
    echo "kf1:oracle:capture: attempt $attempt/$ATTEMPTS ..."
    launchctl bootout "gui/$U/$LABEL" 2>/dev/null || true
    wipe_wine
    sleep 3
    : > "$LOG"; rm -f "$GLOG"
    echo "kf1:oracle:capture: launching game with mutator ..."
    launchctl bootstrap "gui/$U" "$PLIST" || { echo "  bootstrap failed"; sleep 3; continue; }

    # A pre-logging D3D-init stall shows as an empty KillingFloor.log; fail fast (~30s) and retry.
    if ! wait_for 'Log file open' "${KF1_ORACLE_PRELOG_TIMEOUT:-35}"; then
        echo "kf1:oracle:capture: attempt $attempt stalled before game logging; retrying (fast)"
        continue
    fi
    if ! wait_for 'KFOracleCapture loaded' "${KF1_ORACLE_LOAD_TIMEOUT:-75}"; then
        echo "kf1:oracle:capture: attempt $attempt logged but never loaded the mutator; retrying"
        continue
    fi
    if wait_for 'KFOracleCapture done' "${KF1_ORACLE_DONE_TIMEOUT:-120}"; then
        STATUS="done"
        break
    fi
    echo "kf1:oracle:capture: attempt $attempt loaded but never finished; retrying"
done

launchctl bootout "gui/$U/$LABEL" 2>/dev/null || true
wipe_wine
sleep 2
echo "kf1:oracle:capture: status=$STATUS"

echo "kf1:oracle:capture: mutator log lines:"
grep -a 'LogKFOracle' "$LOG" || echo "  (none found in $LOG)"
echo "kf1:oracle:capture: KillingFloor.log KFOracle lines:"
grep -a 'KFOracle' "$GAME/System/KillingFloor.log" 2>/dev/null | tail -20 || true

# Convert every produced BMP to PNG under the oracle dir (PIL lives in the project venv).
( cd "$REPO" && PYTHONPATH="$REPO/scripts" uv run --project "$REPO" --no-sync python - "$SHOTS" "$OUT/shots" <<'PY'
import sys
import kf1_oracle as oracle
from pathlib import Path

shots, out = Path(sys.argv[1]), Path(sys.argv[2])
made = sorted(shots.glob("Shot*.bmp"))
if not made:
    print("kf1:oracle:capture: no BMPs produced")
for bmp in made:
    png = oracle.convert_shot(bmp, out)
    print(f"  {bmp.name} -> {png}")
PY
)

[ "$STATUS" = "done" ] || { echo "kf1:oracle:capture: capture incomplete after $ATTEMPTS attempt(s); see $GLOG" >&2; exit 1; }
