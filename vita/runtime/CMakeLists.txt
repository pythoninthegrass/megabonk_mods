cmake_minimum_required(VERSION 3.20)
option(HOST_TEST "Run the scene on the host" OFF)
option(ORBIT_GXM "Draw the Vita scene with libvita2d" OFF)
if(NOT HOST_TEST)
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE FILEPATH "VitaSDK toolchain")
endif()
project(runtime_probe C)
set(CMAKE_C_STANDARD 11)
include(dependency.cmake)

if(HOST_TEST)
  set(VR_BUILD_D3D8 OFF CACHE BOOL "")
  add_subdirectory("${vr}" runtime EXCLUDE_FROM_ALL)
  add_executable(probe test_scene.c scene.c)
  enable_testing()
  add_test(NAME marker COMMAND probe)
  add_executable(test_runtime ../combat/test_runtime.c)
  target_link_libraries(test_runtime PRIVATE vita_runtime)
  add_test(NAME combat_input COMMAND test_runtime)
else()
  include("${VITASDK}/share/vita.cmake" REQUIRED)
  add_executable(probe main.c scene.c)
  if(ORBIT_GXM)
    set(title_id MBVK00004)
    set(title "Orbit GXM")
    target_compile_definitions(probe PRIVATE ORBIT_GXM)
    target_link_libraries(probe PRIVATE vita2d SceGxm_stub SceSysmodule_stub
      ScePgf_stub ScePvf_stub SceCommonDialog_stub SceAppMgr_stub freetype png jpeg z)
  else()
    set(title_id MBVK00003)
    set(title "Runtime Orbit")
    # Keep the reference rasterizer on both targets so pixel comparisons need no shader compiler.
    target_sources(vita_runtime PRIVATE "${vr}/src/host/gfx.c" "${vr}/src/gfx_common.c")
  endif()
  vita_create_self(probe.self probe)
  vita_create_vpk(megabonk-vita-runtime.vpk ${title_id} probe.self
    VERSION 01.00 NAME "${title}"
    FILE "${CMAKE_CURRENT_BINARY_DIR}/sce_sys/icon0.png" sce_sys/icon0.png
    FILE "${CMAKE_CURRENT_BINARY_DIR}/sce_sys/livearea/contents/bg.png" sce_sys/livearea/contents/bg.png
    FILE "${CMAKE_CURRENT_BINARY_DIR}/sce_sys/livearea/contents/startup.png" sce_sys/livearea/contents/startup.png
    FILE "${CMAKE_CURRENT_SOURCE_DIR}/livearea.xml" sce_sys/livearea/contents/template.xml)
endif()
target_compile_options(probe PRIVATE -Wall -Wextra -Werror)
target_link_libraries(probe PRIVATE vita_runtime)
