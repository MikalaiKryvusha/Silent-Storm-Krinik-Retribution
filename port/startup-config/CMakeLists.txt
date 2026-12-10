# Compile the retained config reader and the existing stdio FileIO adaptation.
# [TESTED: 2026-12-10 · linked in the Entrance browser build · testcases/reports/2026-12-10_browser_startup_config.md]
add_library(kr_startup_config STATIC
  startup-config.cpp
  "${KR_STARTUP_SOURCE}/FileIO/Streams.cpp"
  "${KR_STARTUP_SOURCE}/Misc/Basic2.cpp"
  "${KR_STARTUP_SOURCE}/Misc/StrProc.cpp"
  "${KR_STARTUP_SOURCE}/MiscDll/Commands.cpp"
  "${KR_STARTUP_SOURCE}/Main/iSideMenu.cpp"
  "${KR_STARTUP_SOURCE}/Main/iHeroMenu.cpp")
set_target_properties(kr_startup_config PROPERTIES CXX_STANDARD 14)
target_include_directories(kr_startup_config PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
  PRIVATE "${KR_STARTUP_SOURCE}" "${CMAKE_CURRENT_SOURCE_DIR}/../fileio-probe")
target_compile_options(kr_startup_config PRIVATE -fexceptions)
target_link_options(kr_startup_config INTERFACE -fexceptions)
