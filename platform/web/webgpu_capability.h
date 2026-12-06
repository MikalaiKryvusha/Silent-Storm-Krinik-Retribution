// Browser-side capability check shared by WASM entry points.
// [TESTED: 2026-12-06 · both WASM targets link and use the check · testcases/reports/2026-12-06_webgpu_preflight.md]
#pragma once

namespace kr::web {

bool hasWebGPU();

}  // namespace kr::web
