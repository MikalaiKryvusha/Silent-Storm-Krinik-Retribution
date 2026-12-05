cmake_minimum_required(VERSION 3.24)
project(KrinikNGfxProbe LANGUAGES CXX)

if(NOT EMSCRIPTEN OR NOT IS_DIRECTORY "${KR_NGFX_SOURCE}")
  message(FATAL_ERROR "Run tools/test-ngfx-wasm.mjs with the pinned stage and Emscripten toolchain")
endif()

add_executable(kr_ngfx_probe probe.cpp "${KR_NGFX_SOURCE}/Main/GfxUtils.cpp")
target_include_directories(kr_ngfx_probe PRIVATE "${KR_NGFX_SOURCE}" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(kr_ngfx_probe PRIVATE cxx_std_20)
target_compile_options(kr_ngfx_probe PRIVATE --use-port=emdawnwebgpu)
target_link_options(kr_ngfx_probe PRIVATE --use-port=emdawnwebgpu)
include("${CMAKE_CURRENT_SOURCE_DIR}/../wasm-probe.cmake")
kr_enable_browser_probe(kr_ngfx_probe ASYNC)
