# Expose a single controlled call to main and a new Emscripten filesystem per instance.
function(kr_enable_browser_probe target)
  set_target_properties(${target} PROPERTIES SUFFIX ".mjs")
  target_compile_options(${target} PRIVATE -fexceptions)
  target_link_options(${target} PRIVATE -fexceptions -sENVIRONMENT=web -sMODULARIZE=1 -sEXPORT_ES6=1
    -sINVOKE_RUN=0 -sEXIT_RUNTIME=1 -sEXPORTED_RUNTIME_METHODS=FS,callMain)
endfunction()
