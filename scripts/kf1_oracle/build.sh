#!/usr/bin/env bash
# Build the KFOracle mutator package with the SDK's UCC.exe under Wine.
# The game tree, Wine binary and prefix are host settings (override via env).
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
GAME="${KF1_GAME:-$HOME/steamapps/common/KillingFloor}"
WINE="${MEGABONK_WINE:-$HOME/Applications/wine11/Wine Devel.app/Contents/Resources/wine/bin/wine}"
export WINEPREFIX="${KF1_PREFIX:-$HOME/Library/Application Support/CrossOver/Bottles/Steam}"
export USER="${KF1_USER:-crossover}"
export LOGNAME="$USER"
export WINEDEBUG="${WINEDEBUG:--all}"
OUT="${KF1_ORACLE_OUT:-$HERE/../../.tools/kf1/oracle}"

[ -x "$WINE" ] || { echo "kf1:oracle:build: no Wine at $WINE (set MEGABONK_WINE)" >&2; exit 1; }
[ -x "$GAME/System/UCC.exe" ] || { echo "kf1:oracle:build: no UCC.exe in $GAME/System" >&2; exit 1; }

mkdir -p "$GAME/KFOracle/Classes"
cp "$HERE/Classes/KFOracleCapture.uc" "$GAME/KFOracle/Classes/KFOracleCapture.uc"
[ -f "$GAME/System/KillingFloor.ini.bak-kforacle" ] || cp "$GAME/System/KillingFloor.ini" "$GAME/System/KillingFloor.ini.bak-kforacle"

python3 - "$GAME/System/KillingFloor.ini" <<'PY'
import sys
from pathlib import Path
p = Path(sys.argv[1])
t = p.read_text()
if "EditPackages=KFOracle" not in t:
    for anchor in ("EditPackages=FrightScript", "EditPackages=KFStoryUI", "EditPackages=KFMutators"):
        if anchor in t:
            t = t.replace(anchor, anchor + "\nEditPackages=KFOracle", 1)
            break
    else:
        sys.exit("kf1:oracle:build: no EditPackages anchor to register KFOracle")
    p.write_text(t)
    print("kf1:oracle:build: registered KFOracle in EditPackages")
PY

# UCC make skips a package whose .u already exists, so force a real recompile each build.
rm -f "$GAME/System/KFOracle.u"
( cd "$GAME/System" && "$WINE" UCC.exe make ) 2>&1 | grep -viE "vulkan|VK_|supported|GPU Features|extensions|^\s*$|mvk-info" | tail -40
if [ -f "$GAME/System/KFOracle.u" ]; then
    mkdir -p "$OUT"
    cp "$GAME/System/KFOracle.u" "$OUT/KFOracle.u"
    echo "kf1:oracle:build: KFOracle.u built ($(wc -c < "$GAME/System/KFOracle.u") bytes) -> $OUT/KFOracle.u"
else
    echo "kf1:oracle:build: compile failed; see UCC.log in $GAME/System" >&2
    exit 1
fi
