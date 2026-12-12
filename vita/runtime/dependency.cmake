set(vr "${CMAKE_CURRENT_LIST_DIR}/../../.tools/vita-runtime")
execute_process(COMMAND git rev-parse HEAD WORKING_DIRECTORY "${vr}"
  OUTPUT_VARIABLE revision OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT revision STREQUAL "4f88eedd4e90b414c1aeab40b3efa4f79fb3e4e3")
  message(FATAL_ERROR "Check out the runtime revision in docs/vita-runtime.md")
endif()

if(NOT HOST_TEST)
  add_library(vita_runtime STATIC
    "${vr}/src/input_common.c" "${vr}/src/vita/input.c" "${vr}/src/vita/platform.c")
  target_include_directories(vita_runtime PUBLIC "${vr}/include")
  target_link_libraries(vita_runtime PUBLIC m SceLibKernel_stub SceIofilemgr_stub
    SceKernelThreadMgr_stub SceProcessmgr_stub SceTouch_stub SceCtrl_stub
    SceDisplay_stub SceSysmem_stub)
endif()
