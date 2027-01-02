#!/usr/bin/env bash
set -euo pipefail

platform=$1
variant=$2
build=$3
mkdir -p "$build"
build=$(cd "$build" && pwd)
runtime=.tools/vita-runtime
runtime_revision=4f88eedd4e90b414c1aeab40b3efa4f79fb3e4e3
flags=(-std=gnu11 -Wall -Wextra -Werror)
sources=()
libs=()

require_runtime() {
    if [[ ! -d "$runtime" || "$(git -C "$runtime" rev-parse --show-prefix)" != "" ||
          "$(git -C "$runtime" rev-parse HEAD)" != "$runtime_revision" ]]; then
        echo "Check out the runtime revision in docs/vita-runtime.md" >&2
        exit 1
    fi
    flags+=("-I$runtime/include")
}

fetch_font_file() {
    local name=$1 destination=$2 checksum=$3
    local base=https://raw.githubusercontent.com/google/fonts/fffdadf0f0c9cc1ec8b407063424a8bfbee05611/ofl/abeezee
    if [[ -f "$destination" ]] &&
        printf '%s  %s\n' "$checksum" "$destination" | shasum -a 256 -c --status; then
        return
    fi
    curl --fail --silent --show-error --location --retry 3 "$base/$name" -o "$scratch/$name"
    printf '%s  %s\n' "$checksum" "$scratch/$name" | shasum -a 256 -c
    mv "$scratch/$name" "$destination"
}

prepare_font() {
    fetch_font_file ABeeZee-Regular.ttf "$build/font.ttf" 2901c8df256648cc2bb2e3afb381cb8d28e65ed3dbe11de20695ae4d5ffdeda9
    fetch_font_file OFL.txt "$build/OFL.txt" f0376d04eb58fb19e9f1690a99a1eb37380ad0246f7d503f2abd8e8a74ed12be
}

profile_flag_enabled() {
    case "$1" in
        1|[Oo][Nn]|[Tt][Rr][Uu][Ee]|[Yy][Ee][Ss]|[Yy]) return 0 ;;
        0|[Oo][Ff][Ff]|[Ff][Aa][Ll][Ss][Ee]|[Nn][Oo]|[Nn]) return 1 ;;
        *) echo "Expected a boolean profile setting, got: $1" >&2; exit 2 ;;
    esac
}

app=combat
case "$variant" in
    smoke) app=smoke ;;
    orbit|orbit-gxm) app=runtime ;;
esac

scratch=$(mktemp -d "$build/.build.XXXXXX")
trap 'rm -rf -- "$scratch"' EXIT

if [[ "$app" == combat ]]; then
    sources=(vita/combat/{main,combat,character,upgrades,render,sprite_assets,asset_loader,camera,actor_scale}.c)
    flags+=(-ffp-contract=off)
    title_id=MBVK00002
    title="Megabonk Vita Combat"
    version=01.02
    executable=vita-combat
    use_runtime=false
    case "$variant" in
        combat) ;;
        combat-runtime)
            use_runtime=true
            title_id=MBVK00005
            title="Combat Runtime"
            ;;
        forest|offline)
            use_runtime=true
            flags+=(-DCOMBAT_FOREST_RUN)
            sources+=(vita/combat/{forest,forest_progress,consistent_random}.c)
            if [[ "$platform" == vita ]]; then
                sources+=(vita/combat/forest_pacing.c)
            fi
            title_id=MBVK00008
            title="Megabonk Forest Run"
            if [[ "$variant" == offline ]]; then
                if [[ ! -f .tools/vita-offline/content_tables.h ]]; then
                    echo "Run task vita:offline:content to generate content_tables.h" >&2
                    exit 1
                fi
                flags+=(-DCOMBAT_OFFLINE -I.tools/vita-offline)
                sources+=(vita/combat/{desert,desert_scenery,loot,triggers,shrines,pots,spawning,scaling,targeting,quests,unlocks,shop}.c)
                title_id=MBVK00009
                title="Megabonk Offline Preview"
            fi
            ;;
        profile)
            use_runtime=true
            flags+=(-DCOMBAT_PROFILE)
            title_id=MBVK00006
            title="Combat Profile"
            if profile_flag_enabled "${COMBAT_PROFILE_PHASES:-ON}"; then
                flags+=(-DCOMBAT_PROFILE_PHASES)
            fi
            if profile_flag_enabled "${COMBAT_PROFILE_STRESS:-OFF}"; then
                flags+=(-DCOMBAT_PROFILE_STRESS)
                title_id=MBVK00007
                title="Combat Stress Profile"
            fi
            ;;
        *) echo "Unknown build variant: $variant" >&2; exit 2 ;;
    esac
fi

harness=false
if [[ "$app" == combat ]] && profile_flag_enabled "${COMBAT_HARNESS:-OFF}"; then
    harness=true
    if [[ "$variant" != forest && "$variant" != offline ]]; then
        echo "COMBAT_HARNESS applies to the forest and offline variants" >&2
        exit 2
    fi
    flags+=(-DCOMBAT_HARNESS)
    sources+=(vita/combat/harness.c vita/combat/harness_json.c)
fi

if [[ "$app" == combat ]] && profile_flag_enabled "${COMBAT_SPRITE_PROBE:-OFF}"; then
    if [[ "$platform" != vita || "$variant" != offline ]] || $harness; then
        echo "COMBAT_SPRITE_PROBE applies to the Vita offline variant without the harness" >&2
        exit 2
    fi
    flags+=(-DCOMBAT_SPRITE_PROBE)
    sources+=(vita/combat/{sprite_probe,sprite_probe_vita}.c)
    title_id=MBVK00010
    title="Sprite Probe"
    flags+=("-Wl,--wrap=sceGxmCreateContext")
fi

if [[ "$platform" == desktop ]]; then
    compiler=${CC:-cc}
    require_runtime
    flags+=(-pthread)
    if [[ "$app" == runtime ]]; then
        "$compiler" "${flags[@]}" vita/runtime/{test_scene,scene}.c \
            "$runtime"/src/{gfx_common,host/gfx}.c -lm -o "$build/probe"
        "$compiler" "${flags[@]}" vita/combat/test_runtime.c -o "$build/test_runtime"
        "$build/probe"
        "$build/test_runtime"
        exit
    fi

    prepare_font
    sdl_flags=$(pkg-config --cflags SDL2_ttf 'sdl2 >= 2.0.18')
    sdl_libs=$(pkg-config --libs SDL2_ttf 'sdl2 >= 2.0.18')
    read -r -a sdl_cflags <<< "$sdl_flags"
    read -r -a sdl_ldflags <<< "$sdl_libs"
    flags+=(-DCOMBAT_DESKTOP -DCOMBAT_RUNTIME "-DCOMBAT_FONT=\"$build/font.ttf\"" "${sdl_cflags[@]}")
    sources+=(vita/combat/{desktop,desktop_pacing}.c
        "$runtime"/src/{path,input_common,gfx_common,shader_cache,audio_common}.c
        "$runtime"/src/host/{platform,gfx,audio,fs,input_sdl2}.c)
    libs=("${sdl_ldflags[@]}" -lm)
    if [[ "$variant" == profile ]]; then
        "$compiler" "${flags[@]}" -DVR_HOST_SDL2 -O3 -DNDEBUG "${sources[@]}" \
            vita/combat/{profile,benchmark}.c "${libs[@]}" -o "$build/combat-profile"
        exit
    fi

    objects=()
    for source in "${sources[@]}"; do
        object="$scratch/${#objects[@]}.o"
        "$compiler" "${flags[@]}" -DVR_HOST_SDL2 -c "$source" -o "$object"
        objects+=("$object")
    done
    fixture=vita/combat/test_desktop.c
    if [[ "$variant" == forest || "$variant" == offline ]]; then
        fixture=vita/combat/test_forest_play.c
    fi
    "$compiler" "${flags[@]}" vita/combat/desktop_main.c "${objects[@]}" "${libs[@]}" -o "$build/forest-combat"
    "$compiler" "${flags[@]}" "$fixture" "${objects[@]}" "${libs[@]}" -o "$build/test_desktop"
    if [[ "$variant" == offline ]]; then
        uv run python vita/combat/sprite_fixture.py "$scratch"
    fi
    (
        cd "$scratch"
        export SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software
        echo "Running desktop_play"
        "$build/test_desktop"
        if [[ "$variant" == forest || "$variant" == offline ]]; then
            echo "Running desktop_sprite"
            "$build/test_desktop" --sprite
        fi
        if [[ "$variant" == offline ]]; then
            echo "Running desktop_manifest_sprites"
            "$build/test_desktop" --manifest mapped
            "$build/test_desktop" --manifest fallback
            "$build/test_desktop" --residency mapped
        fi
    )
    exit
fi

export VITASDK="${VITASDK:-$HOME/.local/opt/vitasdk}"
export PATH="$VITASDK/bin:$PATH"
if [[ "$(arm-vita-eabi-gcc -dumpfullversion)" != 15.2.0 ]]; then
    echo "VitaSDK 2026.08 with GCC 15.2.0 is required" >&2
    exit 1
fi

runtime_sources=("$runtime"/src/{input_common,vita/input,vita/platform}.c)
runtime_libs=(-lm -lSceLibKernel_stub -lSceIofilemgr_stub -lSceKernelThreadMgr_stub
    -lSceProcessmgr_stub -lSceTouch_stub -lSceCtrl_stub -lSceDisplay_stub -lSceSysmem_stub)
gxm_libs=(-lvita2d -lSceGxm_stub -lSceSysmodule_stub -lScePgf_stub -lScePvf_stub
    -lSceCommonDialog_stub -lSceAppMgr_stub -lfreetype -lpng -ljpeg -lz)
resources=(-a "$build/sce_sys/icon0.png=sce_sys/icon0.png"
    -a "$build/sce_sys/livearea/contents/bg.png=sce_sys/livearea/contents/bg.png"
    -a "$build/sce_sys/livearea/contents/startup.png=sce_sys/livearea/contents/startup.png"
    -a "vita/$app/livearea.xml=sce_sys/livearea/contents/template.xml")
case "$app" in
    combat)
        sources+=(vita/combat/{benchmark,sweep}.c)
        flags+=("-Wl,--wrap=sceDisplaySetFrameBuf,--wrap=sceDisplayWaitVblankStart")
        libs=("${gxm_libs[@]}" -lSceDisplay_stub -lSceCtrl_stub -lSceProcessmgr_stub
            -lSceSysmem_stub -lScePower_stub -lm)
        if $use_runtime; then
            require_runtime
            prepare_font
            flags+=(-DCOMBAT_RUNTIME)
            sources+=("${runtime_sources[@]}")
            libs+=(-lbz2 "${runtime_libs[@]}")
            resources+=(-a "$build/font.ttf=font.ttf" -a "$build/OFL.txt=OFL.txt")
        fi
        if [[ "$variant" == profile ]]; then
            sources+=(vita/combat/profile.c)
        fi
        ;;
    runtime)
        require_runtime
        executable=probe
        version=01.00
        sources=(vita/runtime/{main,scene}.c "${runtime_sources[@]}")
        libs=("${runtime_libs[@]}")
        if [[ "$variant" == orbit-gxm ]]; then
            flags+=(-DORBIT_GXM)
            libs=("${gxm_libs[@]}" "${libs[@]}")
            title_id=MBVK00004
            title="Orbit GXM"
        else
            sources+=("$runtime"/src/{host/gfx,gfx_common}.c)
            title_id=MBVK00003
            title="Runtime Orbit"
        fi
        ;;
    smoke)
        executable=vita-smoke
        version=01.01
        sources=(vita/smoke/main.c)
        libs=(-lSceCtrl_stub -lSceDisplay_stub -lScePower_stub -lSceProcessmgr_stub
            -lSceSysmem_stub -lSceKernelModulemgr_stub)
        title_id=MBVK00001
        title="Megabonk Vita Smoke"
        ;;
esac

skill=.agents/skills/vita-port/scripts
artifact="megabonk-vita-$app.vpk"
uv run --no-project python "$skill/make_placeholder_assets.py" "$build/sce_sys"
# Headroom after the code segment for vita-elf-create's metadata, whatever the code size.
arm-vita-eabi-gcc "${flags[@]}" -O3 -DNDEBUG -Wl,-q,-z,nocopyreloc,--defsym=__sce_headroom=0x10000 \
    "${sources[@]}" "${libs[@]}" -o "$build/$executable"
vita-elf-create "$build/$executable" "$build/$executable.velf"
vita-make-fself -c -s "$build/$executable.velf" "$build/$executable.self"
vita-mksfoex -s "APP_VER=$version" -s "TITLE_ID=$title_id" "$title" "$build/${artifact}_param.sfo"
vita-pack-vpk -s "$build/${artifact}_param.sfo" -b "$build/$executable.self" \
    "${resources[@]}" "$scratch/$artifact"
uv run --no-project python "$skill/check_vpk.py" "$scratch/$artifact"
if ! $harness; then
    uv run --no-project python scripts/check_vita_release.py "$scratch/$artifact"
fi
mv "$scratch/$artifact" "$build/$artifact"
