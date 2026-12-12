#!/usr/bin/env bash
set -eu

emulator="${VITA3K:-$PWD/.tools/Vita3K.app/Contents/MacOS/Vita3K}"
build="$PWD/.tools/vita-runtime-build"
name=runtime-orbit
if [[ ${1:-} == gxm ]]; then
    emulator="${VITA3K:-$PWD/.tools/Vita3K-readback.app/Contents/MacOS/Vita3K}"
    build="$PWD/.tools/vita-runtime-gxm"
    name=orbit-gxm
    export ORBIT_READBACK=1
elif [[ $# != 0 ]]; then
    echo "Usage: bash vita/runtime/verify.sh [gxm]" >&2
    exit 2
fi
vpk="${VITA_RUNTIME_BUILD_DIR:-$build}/megabonk-vita-runtime.vpk"
test -x "$emulator" || { echo "Set VITA3K to the emulator executable" >&2; exit 1; }
test -f "$vpk" || { echo "Missing $vpk" >&2; exit 1; }
profile="$(mktemp -d "$PWD/.tools/orbit.XXXXXXXX")"
echo "Vita3K evidence: $profile"
printf "pref-path: '%s/'\ninitial-setup: true\nbackend-renderer: Vulkan\n" \
    "${profile//\'/\'\'}" > "$profile/config.yml"

# The interactive probe keeps animating until Start. Bound only this emulator instance.
status=0
timeout -k 5 20 "$emulator" --frontend sdl -f -c "$profile/config.yml" "$vpk" \
    > "$profile/launch.log" 2>&1 || status=$?
if [[ $status != 0 && $status != 124 ]]; then
    tail -20 "$profile/launch.log" >&2
    exit "$status"
fi
log="$profile/ux0/data/$name/log.txt"
if [[ $name == orbit-gxm ]]; then
    grep -q 'frame=240 tick=240 ' "$log"
    awk -f vita/runtime/readback.awk vita/runtime/expected.txt "$profile/launch.log" || {
        echo "GPU sequence missing. Use the readback build of Vita3K (docs/vita-runtime.md)." >&2
        exit 1
    }
else
    diff -u vita/runtime/expected.txt "$log"
fi
echo "PASS: five matching framebuffer positions and guest progression through frame 240"
