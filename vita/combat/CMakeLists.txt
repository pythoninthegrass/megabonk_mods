cmake_minimum_required(VERSION 3.20)
option(COMBAT_DESKTOP "Build native SDL2 combat" OFF)
option(COMBAT_PROFILE "Run the paired macOS and Vita3K timing sweep" OFF)
option(COMBAT_PROFILE_PHASES "Record phase timings in the combat timing sweep" ON)
if(COMBAT_PROFILE)
  set(COMBAT_RUNTIME ON)
  add_compile_definitions(COMBAT_PROFILE)
  if(COMBAT_PROFILE_PHASES)
    add_compile_definitions(COMBAT_PROFILE_PHASES)
  endif()
endif()
option(COMBAT_RUNTIME "Build the vita-runtime controller and font variant" OFF)
if(COMBAT_DESKTOP OR COMBAT_RUNTIME)
  set(font_url "https://raw.githubusercontent.com/google/fonts/fffdadf0f0c9cc1ec8b407063424a8bfbee05611/ofl/abeezee")
  file(DOWNLOAD "${font_url}/ABeeZee-Regular.ttf" "${CMAKE_CURRENT_BINARY_DIR}/font.ttf"
    EXPECTED_HASH SHA256=2901c8df256648cc2bb2e3afb381cb8d28e65ed3dbe11de20695ae4d5ffdeda9)
  file(DOWNLOAD "${font_url}/OFL.txt" "${CMAKE_CURRENT_BINARY_DIR}/OFL.txt"
    EXPECTED_HASH SHA256=f0376d04eb58fb19e9f1690a99a1eb37380ad0246f7d503f2abd8e8a74ed12be)
endif()
set(combat_sources main.c combat.c character.c upgrades.c render.c)
if(COMBAT_DESKTOP)
  project(forest_combat C)
  set(CMAKE_C_STANDARD 11)
  set(HOST_TEST ON)
  include(../runtime/dependency.cmake)
  set(VR_BUILD_D3D8 OFF CACHE BOOL "")
  set(VR_HOST_SDL2 ON CACHE BOOL "")
  add_subdirectory("${vr}" runtime EXCLUDE_FROM_ALL)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(TTF REQUIRED IMPORTED_TARGET SDL2_ttf sdl2>=2.0.18)
  add_library(combat_host STATIC ${combat_sources} desktop.c desktop_pacing.c)
  target_compile_definitions(combat_host PUBLIC COMBAT_DESKTOP COMBAT_RUNTIME
    PRIVATE COMBAT_FONT="${CMAKE_CURRENT_BINARY_DIR}/font.ttf")
  target_compile_options(combat_host PRIVATE -Wall -Wextra -Werror -ffp-contract=off)
  target_link_libraries(combat_host PUBLIC vita_runtime PkgConfig::TTF)
  add_executable(forest-combat desktop_main.c)
  target_link_libraries(forest-combat PRIVATE combat_host)
  if(COMBAT_PROFILE)
    add_executable(combat-profile profile.c benchmark.c)
    target_link_libraries(combat-profile PRIVATE combat_host)
    target_compile_options(combat-profile PRIVATE -Wall -Wextra -Werror)
  endif()
  enable_testing()
  add_executable(test_desktop test_desktop.c)
  target_link_libraries(test_desktop PRIVATE combat_host)
  add_test(NAME desktop_play COMMAND test_desktop)
  set_tests_properties(desktop_play PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
  return()
endif()
set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE FILEPATH "VitaSDK toolchain")
project(megabonk_vita_combat C)
include("${VITASDK}/share/vita.cmake" REQUIRED)

add_executable(vita-combat ${combat_sources} benchmark.c sweep.c)
set_target_properties(vita-combat PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
target_compile_options(vita-combat PRIVATE -Wall -Wextra -Werror -ffp-contract=off)
target_link_options(vita-combat PRIVATE -Wl,--wrap=sceDisplaySetFrameBuf,--wrap=sceDisplayWaitVblankStart)
target_link_libraries(vita-combat PRIVATE vita2d SceDisplay_stub SceGxm_stub SceSysmodule_stub
  SceCtrl_stub ScePgf_stub ScePvf_stub SceCommonDialog_stub SceAppMgr_stub
  SceProcessmgr_stub SceSysmem_stub ScePower_stub freetype png jpeg z m)

set(title_id MBVK00002)
set(title "Megabonk Vita Combat")
if(COMBAT_RUNTIME)
  include(../runtime/dependency.cmake)
  target_compile_definitions(vita-combat PRIVATE COMBAT_RUNTIME)
  target_link_libraries(vita-combat PRIVATE vita_runtime bz2)
  set(title_id MBVK00005)
  set(title "Combat Runtime")
  if(COMBAT_PROFILE)
    target_sources(vita-combat PRIVATE profile.c)
    set(title_id MBVK00006)
    set(title "Combat Profile")
  endif()
  set(font_files FILE "${CMAKE_CURRENT_BINARY_DIR}/font.ttf" font.ttf
                 FILE "${CMAKE_CURRENT_BINARY_DIR}/OFL.txt" OFL.txt)
endif()

vita_create_self(vita-combat.self vita-combat)
vita_create_vpk(megabonk-vita-combat.vpk ${title_id} vita-combat.self
  VERSION 01.02
  NAME "${title}"
  ${font_files}
  FILE "${CMAKE_CURRENT_BINARY_DIR}/sce_sys/icon0.png" sce_sys/icon0.png
  FILE "${CMAKE_CURRENT_BINARY_DIR}/sce_sys/livearea/contents/bg.png" sce_sys/livearea/contents/bg.png
  FILE "${CMAKE_CURRENT_BINARY_DIR}/sce_sys/livearea/contents/startup.png" sce_sys/livearea/contents/startup.png
  FILE "${CMAKE_CURRENT_SOURCE_DIR}/livearea.xml" sce_sys/livearea/contents/template.xml
)
