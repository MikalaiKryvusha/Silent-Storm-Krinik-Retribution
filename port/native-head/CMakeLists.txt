cmake_minimum_required(VERSION 3.24)
project(KrinikNativeHead LANGUAGES CXX)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "The local LifeStudio runtime requires a Win32 host")
endif()
add_subdirectory("../actor-geometry" actor-geometry)
set(import_lib "${CMAKE_CURRENT_BINARY_DIR}/LifeStudioHeadAPI.lib")
add_custom_command(OUTPUT "${import_lib}"
  COMMAND "${CMAKE_AR}" /nologo /machine:x86 "/def:${KR_LS_SOURCE}/def/LifeStudioHeadAPI.def" "/out:${import_lib}"
  DEPENDS "${KR_LS_SOURCE}/def/LifeStudioHeadAPI.def" VERBATIM)
add_executable(kr_bake_head bake.cpp "${KR_LS_SOURCE}/src/lsglue.cpp" "${import_lib}")
target_compile_features(kr_bake_head PRIVATE cxx_std_17)
target_include_directories(kr_bake_head PRIVATE "${KR_ACTOR_SOURCE}" "${KR_LS_SOURCE}/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/../fileio-probe")
target_link_libraries(kr_bake_head PRIVATE kr_actor_geometry "${import_lib}")
