# Experimental native Linux build (x86-64, GCC/Clang). See docs/LINUX_PORT_PLAN.md.
#
#   cmake -S platform/linux -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
#   ninja -C build/linux punisher_linux
#
# Inputs are the same as on Windows: the pinned external/xboxrecomp with the
# reviewed patch stack applied, and private/generated/xboxrecomp produced from
# the user's ISO (scripts/setup_from_iso.py). This file never builds the
# Windows-only D3D11 renderer, probes or tests; the top-level CMakeLists.txt
# stays the Windows build.
cmake_minimum_required(VERSION 3.25)
project(punisher_linux LANGUAGES C CXX)
if(WIN32)
  message(FATAL_ERROR "platform/linux is the Linux build; use the top-level CMakeLists.txt on Windows")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(SDK "${ROOT}/external/xboxrecomp")
set(GEN "${ROOT}/private/generated/xboxrecomp")
find_package(Python3 COMPONENTS Interpreter REQUIRED)

# PUNISHER_GAME_MODULE: the translated code is a separate shared library,
# punisher_game.so, loaded by punisher_linux at start (src/module/module_abi.h,
# docs/RELEASE_MODEL_TENCHU.md). The runtime then contains no game code and is
# built against the framework's template header, with the guest registers in
# the module (RECOMP_REGS_IN_MODULE; ../../cmake/RegsInModule.cmake). Off: one executable.
option(PUNISHER_GAME_MODULE "Build the translated code as punisher_game.so (off: one executable)" ON)
if(PUNISHER_GAME_MODULE)
  set(RUNTIME_TYPES "${CMAKE_CURRENT_SOURCE_DIR}/../../external/xboxrecomp/templates/runtime")
else()
  set(RUNTIME_TYPES "${GEN}")
endif()
# Without the generated code (no disc: a release or CI build) only the runtime is built;
# the player's first start compiles the module (scripts/make_module.py).
if(EXISTS "${GEN}/recomp_types.h")
  set(PUNISHER_HAVE_GAME_CODE ON)
elseif(PUNISHER_GAME_MODULE)
  set(PUNISHER_HAVE_GAME_CODE OFF)
  message(STATUS "No generated game code: building the runtime only")
else()
  message(FATAL_ERROR "Generate the recompiled code first (scripts/setup_from_iso.py)")
endif()

# Project headers the locally patched framework includes, plus the Linux-only
# <windows.h> shim that forwards to the framework's POSIX layer.
include_directories(BEFORE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${SDK}/src"
  "${ROOT}/src/runtime"
  "${ROOT}/src/pfb_service")
file(GLOB GAME_CODE CONFIGURE_DEPENDS "${GEN}/*.c")
list(FILTER GAME_CODE EXCLUDE REGEX "recomp_stubs_unresolved\\.c$")
if(PUNISHER_GAME_MODULE)
  # Its own directory: the module owns the registers and is never built with
  # RECOMP_REGS_IN_MODULE.
  if(PUNISHER_HAVE_GAME_CODE)
    add_subdirectory(module "${CMAKE_BINARY_DIR}/module")
  endif()
  set(RUNTIME_GAME_CODE "${ROOT}/src/module/module_host.c" "${CMAKE_BINARY_DIR}/module/runtime_glue.c")
else()
  set(RUNTIME_GAME_CODE "${ROOT}/private/native_probe/strict_stubs.c" ${GAME_CODE})
endif()

add_subdirectory("${SDK}" "${CMAKE_BINARY_DIR}/xboxrecomp")
if(PUNISHER_GAME_MODULE)
  include("${ROOT}/cmake/RegsInModule.cmake")
  punisher_regs_in_module_setup("${SDK}" "${ROOT}")
endif()
target_sources(xbox_kernel PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/cpu_interrupts_posix.c")
target_include_directories(xbox_kernel PRIVATE "${RUNTIME_TYPES}")
find_package(OpenSSL REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(EPOXY REQUIRED IMPORTED_TARGET epoxy)
add_executable(punisher_linux
  posix_main.c
  linux_support.c
  gl_renderer.cpp
  backend_recorder.cpp
  probe_graphics_posix.c
  "${ROOT}/src/probe_gpu_callbacks.c"
  diagnostics_posix.c
  manual_hooks_posix.c
  "${ROOT}/src/runtime/image_blit.c"
  "${ROOT}/src/patches/uncensored/env_kill_color.c"
  "${ROOT}/src/patches/widescreen/widescreen.c"
  "${ROOT}/src/patches/cheats/cheats.c"
  "${ROOT}/src/ui/recomp_settings.c"
  "${ROOT}/src/patches/frame_sync/frame_sync.c"
  "${ROOT}/src/patches/uncensored/asset_overlay.c"
  ${RUNTIME_GAME_CODE})
target_include_directories(punisher_linux PRIVATE "${RUNTIME_TYPES}" "${SDK}/include" "${ROOT}/src" "${ROOT}/src/module")
if(PUNISHER_GAME_MODULE)
  punisher_regs_in_module(punisher_linux)
endif()
# Host pieces shared with the renderer: PFB capture, fault handler registry.
add_library(punisher_renderer_support STATIC renderer_support_linux.c)
target_include_directories(punisher_renderer_support PRIVATE "${ROOT}/src" "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(punisher_renderer_support PUBLIC xboxrecomp)
target_link_libraries(punisher_linux PRIVATE punisher_renderer_support xboxrecomp OpenSSL::Crypto PkgConfig::EPOXY m)
# OpenGL back end (PUNISHER_RENDERER=gl): the executor interface and the
# project's header-only swizzle transfer helpers.
set(GL_BACKEND_INCLUDES "${SDK}/src/kernel;${SDK}/src/d3d;${ROOT}/src/renderer;${ROOT}/tools/backend_replay;${CMAKE_CURRENT_SOURCE_DIR}")
set_source_files_properties(gl_renderer.cpp backend_recorder.cpp PROPERTIES INCLUDE_DIRECTORIES "${GL_BACKEND_INCLUDES}")

# Offline replay of a recorded back-end stream through the GL renderer
# (tools/backend_replay; the Windows build of the same tool uses D3D11).
add_executable(gl_backend_replay "${ROOT}/tools/backend_replay/replay.cpp" gl_renderer.cpp)
target_include_directories(gl_backend_replay PRIVATE ${GL_BACKEND_INCLUDES})
target_compile_definitions(gl_backend_replay PRIVATE REPLAY_GL=1)
target_link_libraries(gl_backend_replay PRIVATE PkgConfig::EPOXY)
# Generated code: -O2 like MSVC /O2 on Windows. Warnings are off for the
# generated files only (MSVC builds them with its default level).
set(PUNISHER_GENERATED_OPT "-O2" CACHE STRING "Optimisation for the 116 generated translation units")
set_source_files_properties(${GAME_CODE} PROPERTIES COMPILE_OPTIONS "${PUNISHER_GENERATED_OPT};-w")

# ---- GP audio: the actual xemu DSP core, as cmake/AudioGp.cmake on Windows.
# PUNISHER_GP_DSP=1 selects it at run time (the C interpreter, or with
# PUNISHER_GP_DLL a JIT shared object built from the pinned dsp56300 release).
set(GP_DONOR "${ROOT}/external/xemu-reference")
set(GP_SOURCE "${GP_DONOR}/hw/xbox/mcpx/apu/dsp")
set(GP_COMPAT "${ROOT}/tools/xemu_dsp_probe/compat")
if(NOT EXISTS "${GP_SOURCE}/dsp.c")
  message(FATAL_ERROR "Pinned xemu DSP donor required at ${GP_DONOR} (scripts/setup_from_iso.py fetches it)")
endif()
if(EXISTS "${GP_DONOR}/.git")
  execute_process(COMMAND git -C "${GP_DONOR}" rev-parse HEAD OUTPUT_VARIABLE GP_REV OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(NOT GP_REV STREQUAL "aa54c34cae1c09410d74c69a44210a9867fe2d16")
    message(FATAL_ERROR "xemu DSP donor is not at the pinned commit")
  endif()
endif()
find_package(Python3 COMPONENTS Interpreter REQUIRED)
set(GP_PREPARED "${CMAKE_BINARY_DIR}/generated/dsp_ifcc")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ROOT}/scripts/prepare_dsp_ifcc.py"
  "${GP_SOURCE}/interp/dsp_cpu.c" "${GP_SOURCE}/interp/dsp_emu.c.inc")
execute_process(COMMAND "${Python3_EXECUTABLE}" "${ROOT}/scripts/prepare_dsp_ifcc.py" --output "${GP_PREPARED}"
  RESULT_VARIABLE GP_PREPARE_RESULT OUTPUT_QUIET)
if(NOT GP_PREPARE_RESULT EQUAL 0)
  message(FATAL_ERROR "Cannot prepare the reviewed DSP conditional-execution correction")
endif()
add_library(punisher_dsp_core STATIC
  "${GP_SOURCE}/dsp.c" "${GP_SOURCE}/dsp_c.c" "${GP_SOURCE}/dsp_dma.c"
  "${GP_PREPARED}/dsp_cpu.c" "${GP_SOURCE}/interp/debug.c" "${ROOT}/tools/xemu_dsp_probe/c_backend_only.c")
target_include_directories(punisher_dsp_core PUBLIC "${GP_COMPAT}" "${GP_SOURCE}" "${GP_SOURCE}/interp")
target_compile_definitions(punisher_dsp_core PRIVATE _USE_MATH_DEFINES)
target_compile_options(punisher_dsp_core PRIVATE -include "${GP_COMPAT}/qemu/osdep.h" -UNDEBUG -w)
set_target_properties(punisher_dsp_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
add_library(punisher_gp_transport STATIC "${ROOT}/src/audio_gp_transport.c" "${ROOT}/src/audio_gp_api.c")
target_include_directories(punisher_gp_transport PUBLIC "${ROOT}/src" PRIVATE "${SDK}/src/apu")
target_link_libraries(punisher_gp_transport PRIVATE punisher_dsp_core)
target_sources(xbox_apu PRIVATE "${ROOT}/src/audio_gp_runtime.c")
# process_vm_readv/writev (audio_gp_memory.h) are GNU extensions.
set_source_files_properties("${ROOT}/src/audio_gp_runtime.c" TARGET_DIRECTORY xbox_apu PROPERTIES COMPILE_DEFINITIONS _GNU_SOURCE)
target_include_directories(xbox_apu PRIVATE "${ROOT}/src")
target_compile_definitions(xbox_apu PRIVATE PUNISHER_GP_DSP_RUNTIME)
target_compile_definitions(xbox_kernel PRIVATE PUNISHER_GP_DSP_RUNTIME)
target_link_libraries(xbox_apu PRIVATE punisher_gp_transport ${CMAKE_DL_LIBS})

# ---- In-game F1 menu: shared UI (src/ui/f1_menu_ui.cpp) + SDL glue, drawn
# with Dear ImGui's SDL2 + SDL_Renderer backends into the framework's SDL
# presenter (framework patch fb-sdl-overlay-hooks).
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
set(IMGUI "${ROOT}/external/imgui")
if(NOT EXISTS "${IMGUI}/imgui.cpp")
  message(FATAL_ERROR "Pinned Dear ImGui required at ${IMGUI} (scripts/setup_from_iso.py fetches it)")
endif()
add_library(punisher_imgui STATIC "${IMGUI}/imgui.cpp" "${IMGUI}/imgui_draw.cpp" "${IMGUI}/imgui_tables.cpp"
  "${IMGUI}/imgui_widgets.cpp" "${IMGUI}/backends/imgui_impl_sdl2.cpp" "${IMGUI}/backends/imgui_impl_sdlrenderer2.cpp")
target_include_directories(punisher_imgui PUBLIC "${IMGUI}")
target_link_libraries(punisher_imgui PUBLIC PkgConfig::SDL2)
target_sources(punisher_linux PRIVATE f1_menu_sdl.cpp "${ROOT}/src/ui/f1_menu_ui.cpp")
target_include_directories(punisher_linux PRIVATE "${ROOT}/src/ui")
target_link_libraries(punisher_linux PRIVATE punisher_imgui)

# ---- Offline tests that also run on Windows (ctest --test-dir build/linux).
enable_testing()
add_executable(test_env_kill_color "${ROOT}/tests/test_env_kill_color.c" "${ROOT}/src/patches/uncensored/env_kill_color.c")
add_test(NAME env_kill_color COMMAND test_env_kill_color)
add_executable(test_asset_overlay "${ROOT}/tests/test_asset_overlay.c" "${ROOT}/src/patches/uncensored/asset_overlay.c")
add_test(NAME asset_overlay COMMAND test_asset_overlay)
add_executable(test_recomp_settings "${ROOT}/tests/test_recomp_settings.c" "${ROOT}/src/ui/recomp_settings.c")
add_test(NAME recomp_settings COMMAND test_recomp_settings "${CMAKE_CURRENT_BINARY_DIR}/test_recomp_settings.ini")
add_executable(test_texture_pack "${ROOT}/tests/test_texture_pack.cpp")
target_include_directories(test_texture_pack PRIVATE "${ROOT}/src")
add_test(NAME texture_pack COMMAND test_texture_pack)
add_executable(test_ultrawide "${ROOT}/tests/test_ultrawide.c")
target_include_directories(test_ultrawide PRIVATE "${ROOT}/src")
target_link_libraries(test_ultrawide PRIVATE m)
add_test(NAME ultrawide_math COMMAND test_ultrawide)
add_test(NAME vpp_pack COMMAND "${Python3_EXECUTABLE}" "${ROOT}/tests/test_vpp_pack.py" WORKING_DIRECTORY "${ROOT}")
add_executable(test_dsp_conditional "${ROOT}/tests/test_dsp_conditional.c")
target_link_libraries(test_dsp_conditional PRIVATE punisher_dsp_core m)
add_test(NAME dsp_conditional COMMAND test_dsp_conditional)
add_executable(test_audio_gp_transport "${ROOT}/tests/test_audio_gp_transport.c")
target_include_directories(test_audio_gp_transport PRIVATE "${SDK}/src/apu")
target_link_libraries(test_audio_gp_transport PRIVATE punisher_dsp_core m)
add_test(NAME audio_gp_transport COMMAND test_audio_gp_transport)
add_executable(test_linux_controller "${ROOT}/tests/test_linux_controller.c")
target_link_libraries(test_linux_controller PRIVATE xboxrecomp PkgConfig::SDL2)
add_test(NAME linux_controller COMMAND test_linux_controller)
set_tests_properties(env_kill_color asset_overlay vpp_pack dsp_conditional audio_gp_transport linux_controller PROPERTIES TIMEOUT 60)

# ---- The Windows D3D11 renderer, on DXVK-native (docs/LINUX_DXVK.md) --------
# The same src/renderer sources as Windows, through DXVK (D3D11 on Vulkan) and
# vkd3d-shader (D3DCompile). Dependencies: platform/linux/tools/setup_dxvk_deps.sh.
set(PUNISHER_DXVK_DIR "${ROOT}/build/linux-deps" CACHE PATH "DXVK and vkd3d install (setup_dxvk_deps.sh)")
option(PUNISHER_DXVK "Build the D3D11 renderer on DXVK-native" ON)
if(PUNISHER_DXVK AND EXISTS "${PUNISHER_DXVK_DIR}/dxvk/include/dxvk/d3d11.h")
  set(DXVK_INC "${PUNISHER_DXVK_DIR}/dxvk/include/dxvk")
  set(VKD3D_INC "${PUNISHER_DXVK_DIR}/vkd3d/include/vkd3d")
  set(COMPAT "${CMAKE_CURRENT_SOURCE_DIR}/d3d11_compat")
  # The shader sources embedded as on Windows (top-level CMakeLists.txt).
  file(READ "${ROOT}/src/renderer/nv2a.hlsl" RENDERER_SHADER_SOURCE)
  file(READ "${ROOT}/src/renderer/resident_geometry.hlsl" RESIDENT_GEOMETRY_SOURCE)
  string(APPEND RENDERER_SHADER_SOURCE "\n${RESIDENT_GEOMETRY_SOURCE}")
  file(READ "${ROOT}/src/renderer/fixed_function.hlsl" FIXED_FUNCTION_SOURCE)
  configure_file("${ROOT}/src/renderer/renderer_shader.h.in" "${CMAKE_BINARY_DIR}/generated/renderer_shader.h" @ONLY)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${ROOT}/src/renderer/nv2a.hlsl" "${ROOT}/src/renderer/resident_geometry.hlsl" "${ROOT}/src/renderer/fixed_function.hlsl")
  add_library(punisher_d3d11_renderer STATIC
    "${ROOT}/src/renderer/d3d11_renderer.cpp"
    "${ROOT}/src/renderer/resident_program.cpp"
    "${ROOT}/external/XboxXBERecomp/runtime/gpu/shaders.cpp"
    d3dcompile_vkd3d.cpp)
  # DXVK's windows.h (types, COM, D3D/DXGI) before the framework's shim.
  target_include_directories(punisher_d3d11_renderer BEFORE PRIVATE "${COMPAT}" "${DXVK_INC}" "${VKD3D_INC}")
  target_include_directories(punisher_d3d11_renderer PRIVATE "${SDK}/src/kernel" "${SDK}/src/d3d" "${SDK}/src/video" "${ROOT}/src/renderer"
    "${ROOT}/src" "${ROOT}/external/XboxXBERecomp/runtime" "${CMAKE_BINARY_DIR}/generated")
  target_compile_features(punisher_d3d11_renderer PRIVATE cxx_std_20)
  target_compile_options(punisher_d3d11_renderer PRIVATE -include "${COMPAT}/d3d11_linux.h" -Wno-format)
  target_link_libraries(punisher_d3d11_renderer PUBLIC "${PUNISHER_DXVK_DIR}/dxvk/lib/libdxvk_d3d11.so"
    "${PUNISHER_DXVK_DIR}/dxvk/lib/libdxvk_dxgi.so" "${PUNISHER_DXVK_DIR}/vkd3d/lib/libvkd3d-shader.so"
    OpenSSL::Crypto PkgConfig::SDL2 dl pthread)
  set_target_properties(punisher_d3d11_renderer PROPERTIES POSITION_INDEPENDENT_CODE ON)

  target_link_libraries(punisher_linux PRIVATE punisher_d3d11_renderer)
  target_compile_definitions(punisher_linux PRIVATE PUNISHER_HAVE_D3D11=1)
  # The F1 menu on the D3D11 window presenter: ImGui's DX11 backend, as on
  # Windows, against DXVK's headers (platform/linux/f1_menu_gpu.cpp).
  add_library(punisher_f1_gpu STATIC f1_menu_gpu.cpp "${IMGUI}/backends/imgui_impl_dx11.cpp")
  target_include_directories(punisher_f1_gpu BEFORE PRIVATE "${COMPAT}" "${DXVK_INC}")
  target_include_directories(punisher_f1_gpu PRIVATE "${IMGUI}" "${ROOT}/src/ui" "${CMAKE_CURRENT_SOURCE_DIR}")
  target_compile_options(punisher_f1_gpu PRIVATE -include "${COMPAT}/d3d11_linux.h")
  target_link_libraries(punisher_f1_gpu PUBLIC punisher_imgui punisher_d3d11_renderer)
  target_link_libraries(punisher_linux PRIVATE punisher_f1_gpu)
  # The Windows renderer tests, same sources.
  add_executable(test_renderer_dxvk "${ROOT}/tests/test_renderer.cpp" "${SDK}/src/kernel/nv2a_combiner.c")
  target_include_directories(test_renderer_dxvk BEFORE PRIVATE "${COMPAT}" "${DXVK_INC}")
  target_include_directories(test_renderer_dxvk PRIVATE "${SDK}/src/kernel" "${ROOT}/src/renderer" "${ROOT}/src"
    "${ROOT}/tools/fixed_function_probe")
  set_source_files_properties("${ROOT}/tests/test_renderer.cpp" PROPERTIES COMPILE_OPTIONS "-include;${COMPAT}/d3d11_linux.h;-Wno-format")
  target_link_libraries(test_renderer_dxvk PRIVATE punisher_d3d11_renderer punisher_renderer_support xboxrecomp)
  # The renderer's alias, deferred-readback, completion, async-release and
  # texture-tracking tests (tests/test_resource_alias.cpp).
  add_executable(test_resource_alias_dxvk "${ROOT}/tests/test_resource_alias.cpp")
  target_include_directories(test_resource_alias_dxvk BEFORE PRIVATE "${COMPAT}" "${DXVK_INC}")
  target_include_directories(test_resource_alias_dxvk PRIVATE "${SDK}/src/kernel" "${ROOT}/src/renderer" "${ROOT}/src/runtime"
    "${ROOT}/src" "${ROOT}/tools/fixed_function_probe")
  set_source_files_properties("${ROOT}/tests/test_resource_alias.cpp" PROPERTIES COMPILE_OPTIONS "-include;${COMPAT}/d3d11_linux.h;-Wno-format")
  target_link_libraries(test_resource_alias_dxvk PRIVATE punisher_d3d11_renderer punisher_renderer_support xboxrecomp)

  # Every Windows test that runs test_renderer or test_resource_alias, read from
  # the top-level CMakeLists.txt at configure time so the lists cannot drift.
  # Each runs the same test source against this build ("dxvk_" prefix), with the
  # same set_tests_properties.
  set(MIRRORED_TARGETS test_renderer test_resource_alias)
  set(MIRRORED_TESTS "")
  file(STRINGS "${ROOT}/CMakeLists.txt" WINDOWS_CMAKE_LINES)
  set(statement "")
  foreach(line IN LISTS WINDOWS_CMAKE_LINES)
    if(statement STREQUAL "" AND NOT line MATCHES "^(add_test[(]NAME |set_tests_properties[(])")
      continue()
    endif()
    string(APPEND statement "${line} ")
    string(REGEX MATCHALL "[(]" opens "${statement}")
    string(REGEX MATCHALL "[)]" closes "${statement}")
    list(LENGTH opens n_open)
    list(LENGTH closes n_close)
    if(n_open GREATER n_close)
      continue()
    endif()
    if(statement MATCHES "^add_test[(]NAME ([A-Za-z0-9_]+)")
      set(name "${CMAKE_MATCH_1}")
      set(mirror FALSE)
      foreach(target IN LISTS MIRRORED_TARGETS)
        if(statement MATCHES "COMMAND ${target}[ )]" OR statement MATCHES "TARGET_FILE:${target}>")
          set(mirror TRUE)
          string(REPLACE "TARGET_FILE:${target}>" "TARGET_FILE:${target}_dxvk>" statement "${statement}")
          string(REGEX REPLACE "COMMAND ${target}( |[)])" "COMMAND ${target}_dxvk\\1" statement "${statement}")
        endif()
      endforeach()
      if(mirror)
        list(APPEND MIRRORED_TESTS "${name}")
        string(REPLACE "add_test(NAME ${name}" "add_test(NAME dxvk_${name}" statement "${statement}")
        string(REPLACE "\${CMAKE_CURRENT_SOURCE_DIR}/tests" "\${ROOT}/tests" statement "${statement}")
        cmake_language(EVAL CODE "${statement}")
      endif()
    elseif(statement MATCHES "^set_tests_properties[(]([A-Za-z0-9_ ]+) PROPERTIES")
      string(REPLACE " " ";" names "${CMAKE_MATCH_1}")
      set(all_mirrored TRUE)
      foreach(name IN LISTS names)
        if(NOT name STREQUAL "" AND NOT name IN_LIST MIRRORED_TESTS)
          set(all_mirrored FALSE)
        endif()
      endforeach()
      if(all_mirrored)
        foreach(name IN LISTS names)
          if(NOT name STREQUAL "")
            string(REGEX REPLACE "([( ])${name} " "\\1dxvk_${name} " statement "${statement}")
          endif()
        endforeach()
        cmake_language(EVAL CODE "${statement}")
      endif()
    endif()
    set(statement "")
  endforeach()
else()
  message(STATUS "D3D11 renderer on DXVK: not built (run platform/linux/tools/setup_dxvk_deps.sh)")
endif()

# ---- Game module: the runtime's glue, from its own sources (no game data).
if(PUNISHER_GAME_MODULE)
  get_target_property(RUNTIME_SOURCES punisher_linux SOURCES)
  set(RUNTIME_SCAN "")
  foreach(source IN LISTS RUNTIME_SOURCES)
    if(source MATCHES "\\.(c|cpp)$" AND NOT source MATCHES "runtime_glue\\.c$")
      if(NOT IS_ABSOLUTE "${source}")
        set(source "${CMAKE_CURRENT_SOURCE_DIR}/${source}")
      endif()
      list(APPEND RUNTIME_SCAN "${source}")
    endif()
  endforeach()
  add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/module/runtime_glue.c"
    COMMAND "${Python3_EXECUTABLE}" "${ROOT}/tools/module_split/gen_runtime_glue.py"
            --out "${CMAKE_BINARY_DIR}/module/runtime_glue.c" ${RUNTIME_SCAN}
    DEPENDS "${ROOT}/tools/module_split/gen_runtime_glue.py" ${RUNTIME_SCAN}
            "${ROOT}/src/patches/shared_hooks.inc" "${ROOT}/src/patches/fixup_throttle.inc"
            "${ROOT}/src/patches/recomp_options.inc"
            "${ROOT}/src/patches/ultrawide.inc"
    VERBATIM)
  if(PUNISHER_HAVE_GAME_CODE)
    add_dependencies(punisher_linux punisher_game)
  endif()
endif()
