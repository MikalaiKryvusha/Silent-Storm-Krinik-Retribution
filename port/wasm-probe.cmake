# Expose a single controlled call to main and a new Emscripten filesystem per instance.
function(kr_enable_browser_probe target)
  cmake_parse_arguments(PARSE_ARGV 1 PROBE "ASYNC" "" "")
  set(exit_runtime 1)
  if(PROBE_ASYNC)
    set(exit_runtime 0)
  endif()
  set_target_properties(${target} PROPERTIES SUFFIX ".mjs")
  target_compile_options(${target} PRIVATE -fexceptions)
  target_link_options(${target} PRIVATE -fexceptions -sENVIRONMENT=web -sMODULARIZE=1 -sEXPORT_ES6=1
    -sINVOKE_RUN=0 -sEXIT_RUNTIME=${exit_runtime} -sEXPORTED_RUNTIME_METHODS=FS,callMain)
endfunction()
