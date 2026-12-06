// Keep the JavaScript capability check ahead of Emdawn's adapter request.
// [TESTED: 2026-12-06 · main and standalone missing API cases · testcases/reports/2026-12-06_webgpu_preflight.md]
#include "webgpu_capability.h"

#include <emscripten.h>

EM_JS(int, browserHasWebGPU, (), { return navigator.gpu && typeof navigator.gpu.requestAdapter == 'function' ? 1 : 0; });

namespace kr::web {

bool hasWebGPU() { return browserHasWebGPU() != 0; }

}  // namespace kr::web
