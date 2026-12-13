#!/usr/bin/env bash
set -eu

emulator="${VITA3K:-$PWD/.tools/Vita3K.app/Contents/MacOS/Vita3K}"
vpk="${VITA_PROFILE_VITA_DIR:-$PWD/.tools/profile-vita}/megabonk-vita-combat.vpk"
backend="${1:-}"
shift || true
limit=85
if [[ $# = 1 && $1 = --stress ]]; then
    limit=180
elif [[ $# != 0 ]]; then
    echo "Usage: bash vita/combat/profile.sh mac|vita3k [--stress]" >&2
    exit 2
fi
case "$backend" in
    mac)
        root="$(mktemp -d "$PWD/.tools/mac-profile.XXXXXXXX")"
        echo "Native evidence: $root"
        binary="${VITA_PROFILE_MAC_DIR:-$PWD/.tools/profile-mac}/combat-profile"
        [[ "$binary" = /* ]] || binary="$PWD/$binary"
        (cd "$root" && /usr/bin/time -l "$binary" >run.log 2>&1)
        frames="$root/frames.csv"
        ;;
    vita3k)
        root="$(mktemp -d "$PWD/.tools/vita3k-profile.XXXXXXXX")"
        echo "Vita3K evidence: $root"
        unset ORBIT_READBACK VITA_MCP_CONTROL_DIR
        printf "pref-path: '%s/'\ninitial-setup: true\nbackend-renderer: Vulkan\nresolution-multiplier: 1\nv-sync: true\n" \
            "${root//\'/\'\'}" > "$root/config.yml"
        status=0
        /usr/bin/time -l timeout -k 5 "$limit" "$emulator" --frontend sdl -f -c "$root/config.yml" "$vpk" \
            > "$root/run.log" 2>&1 || status=$?
        if [[ $status != 0 && $status != 124 ]]; then
            tail -25 "$root/run.log" >&2
            exit "$status"
        fi
        frames="$root/ux0/data/combat-profile/frames.csv"
        ;;
    *)
        echo "Usage: bash vita/combat/profile.sh mac|vita3k [--stress]" >&2
        exit 2
        ;;
esac
grep -q 'profile complete' "$root/run.log" || { tail -25 "$root/run.log" >&2; exit 1; }
uv run --no-project python vita/combat/report.py "$frames" --run-log "$root/run.log" "$@"
