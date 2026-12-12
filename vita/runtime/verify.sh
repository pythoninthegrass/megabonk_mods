#!/usr/bin/env bash
set -eu

emulator="${VITA3K:-$PWD/.tools/Vita3K.app/Contents/MacOS/Vita3K}"
vpk="${VITA_RUNTIME_BUILD_DIR:-$PWD/.tools/vita-runtime-build}/megabonk-vita-runtime.vpk"
test -x "$emulator" || { echo "Set VITA3K to the emulator executable" >&2; exit 1; }
test -f "$vpk" || { echo "Build with task vita:runtime first" >&2; exit 1; }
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
diff -u vita/runtime/expected.txt "$profile/ux0/data/runtime-orbit/log.txt"
echo "PASS: five matching framebuffer samples through frame 240"
