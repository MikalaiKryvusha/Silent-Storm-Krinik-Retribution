cmake_minimum_required(VERSION 3.24)
project(KrinikCodecProbe LANGUAGES C)

if(NOT IS_DIRECTORY "${KR_CODEC_SOURCE}")
  message(FATAL_ERROR "Set KR_CODEC_SOURCE to the pinned staged zlib directory")
endif()

file(GLOB codec_sources CONFIGURE_DEPENDS "${KR_CODEC_SOURCE}/*.c")
if(WIN32)
  # This upstream header imports zlib symbols on Windows.
  add_library(recon_codec SHARED ${codec_sources})
  target_compile_definitions(recon_codec PRIVATE ZLIB_DLL _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_DEPRECATE)
else()
  add_library(recon_codec STATIC ${codec_sources})
endif()
target_include_directories(recon_codec PUBLIC "${KR_CODEC_SOURCE}")

add_executable(kr_codec_probe probe.c)
target_link_libraries(kr_codec_probe PRIVATE recon_codec)
if(EMSCRIPTEN)
  set_target_properties(kr_codec_probe PROPERTIES SUFFIX ".js")
  target_link_options(kr_codec_probe PRIVATE -sENVIRONMENT=web -sEXIT_RUNTIME=1)
endif()
