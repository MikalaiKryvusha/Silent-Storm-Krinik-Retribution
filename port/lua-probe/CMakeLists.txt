cmake_minimum_required(VERSION 3.24)
project(KrinikLuaProbe LANGUAGES CXX)

if(NOT IS_DIRECTORY "${KR_LUA_SOURCE}")
  message(FATAL_ERROR "Run tools/test-port-lua.mjs to prepare the staged source")
endif()

# Staging only writes the allowlisted Lua translation units and the four support files.
file(GLOB lua_sources CONFIGURE_DEPENDS "${KR_LUA_SOURCE}/Script/l*.cpp")
add_library(kr_lua_vm STATIC ${lua_sources}
  "${KR_LUA_SOURCE}/FileIO/BasicChunk1.cpp"
  "${KR_LUA_SOURCE}/FileIO/Cruncher.cpp"
  "${KR_LUA_SOURCE}/FileIO/Streams.cpp"
  "${KR_LUA_SOURCE}/Misc/Basic2.cpp")
target_include_directories(kr_lua_vm PUBLIC "${KR_LUA_SOURCE}" "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}/../fileio-probe")
target_compile_features(kr_lua_vm PUBLIC cxx_std_14)
set_target_properties(kr_lua_vm PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED ON)
if(MSVC)
  target_compile_definitions(kr_lua_vm PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
if(EMSCRIPTEN)
  target_compile_options(kr_lua_vm PRIVATE -fexceptions)
  target_link_options(kr_lua_vm INTERFACE -fexceptions)
endif()
if(PROJECT_IS_TOP_LEVEL)
  add_executable(kr_lua_probe probe.cpp)
  target_link_libraries(kr_lua_probe PRIVATE kr_lua_vm)
  if(EMSCRIPTEN)
    include("${CMAKE_CURRENT_SOURCE_DIR}/../wasm-probe.cmake")
    kr_enable_browser_probe(kr_lua_probe)
  endif()
endif()
