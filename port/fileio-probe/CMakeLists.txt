cmake_minimum_required(VERSION 3.24)
project(KrinikFileIOProbe LANGUAGES CXX)

if(NOT IS_DIRECTORY "${KR_FILEIO_SOURCE}")
  message(FATAL_ERROR "Run tools/test-port-fileio.mjs to prepare the staged source")
endif()

add_executable(kr_fileio_probe
  probe.cpp
  "${KR_FILEIO_SOURCE}/FileIO/FilesPackage.cpp"
  "${KR_FILEIO_SOURCE}/FileIO/Streams.cpp"
  "${KR_FILEIO_SOURCE}/FileIO/BasicChunk1.cpp"
  "${KR_FILEIO_SOURCE}/FileIO/Cruncher.cpp"
  "${KR_FILEIO_SOURCE}/Misc/Basic2.cpp")
target_include_directories(kr_fileio_probe PRIVATE "${KR_FILEIO_SOURCE}" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(kr_fileio_probe PRIVATE cxx_std_14)
if(MSVC)
  target_compile_definitions(kr_fileio_probe PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

if(EMSCRIPTEN)
  include("${CMAKE_CURRENT_SOURCE_DIR}/../wasm-probe.cmake")
  kr_enable_browser_probe(kr_fileio_probe)
else()
  if(NOT EXISTS "${KR_NODE}")
    message(FATAL_ERROR "Run tools/test-port-fileio.mjs to set the Node executable")
  endif()
  enable_testing()
  foreach(case IN ITEMS fileio_record fileio_missing fileio_bad_signature fileio_payload_control)
    add_test(NAME "${case}" COMMAND "${KR_NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/check.mjs" "$<TARGET_FILE:kr_fileio_probe>" "${case}")
  endforeach()
endif()
