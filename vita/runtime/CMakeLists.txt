cmake_minimum_required(VERSION 3.20)
option(HOST_TEST "Run the scene on the host" OFF)
option(ORBIT_GXM "Draw the Vita scene with libvita2d" OFF)
if(NOT HOST_TEST)
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE FILEPATH "VitaSDK toolchain")
endif()
project(runtime_probe C)
set(CMAKE_C_STANDARD 11)
set(vr "${CMAKE_CURRENT_SOURCE_DIR}/../../.tools/vita-runtime")
execute_process(COMMAND git rev-parse HEAD WORKING_DIRECTORY "${vr}"
  OUTPUT_VARIABLE revision OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT revision STREQUAL "4f88eedd4e90b414c1aeab40b3efa4f79fb3e4e3")
  message(FATAL_ERROR "Check out the runtime revision in docs/vita-runtime.md")
endif()

if(HOST_TEST)
  set(VR_BUILD_D3D8 OFF CACHE BOOL "")
  add_subdirectory("${vr}" runtime EXCLUDE_FROM_ALL)
  add_executable(probe test_scene.c scene.c)
  enable_testing()
  add_test(NAME marker COMMAND probe)
else()
  include("${VITASDK}/share/vita.cmake" REQUIRED)
  add_library(vita_runtime STATIC
    "${vr}/src/input_common.c" "${vr}/src/vita/input.c" "${vr}/src/vita/platform.c")
  target_include_directories(vita_runtime PUBLIC "${vr}/include")
  target_link_libraries(vita_runtime PUBLIC m SceLibKernel_stub SceIofilemgr_stub
    SceKernelThreadMgr_stub SceProcessmgr_stub SceTouch_stub SceCtrl_stub
    SceDisplay_stub SceSysmem_stub)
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
