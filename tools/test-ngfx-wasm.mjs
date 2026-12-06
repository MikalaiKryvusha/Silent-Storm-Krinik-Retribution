// Compare the staged NGfx caller's EmdawnWebGPU output with the authored reference.
// [TESTED: 2026-12-06 · 32 headed Chromium cases · testcases/reports/2026-12-06_webgpu_preflight.md]
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { join, resolve } from 'node:path';
import { stageReconstruction } from './stage-reconstruction.mjs';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';

assert.equal(process.argv.length, 2, 'Usage: node tools/test-ngfx-wasm.mjs');
const root = resolve(import.meta.dirname, '..');
const { runDir, staged } = stageReconstruction('ngfx', [
  'platform/web/webgpu_capability.cpp', 'platform/web/webgpu_capability.h',
  'port/ngfx-probe/CMakeLists.txt', 'port/ngfx-probe/ngfx-contract.h', 'port/ngfx-probe/probe.cpp',
  'tools/test-ngfx-wasm.mjs',
]);
const wasm = join(runDir, 'wasm');
const run = (file, args) => execFileSync(file, args, { cwd: root, env: emscriptenEnv(), stdio: 'inherit' });
run(tools.cmake, ['-S', join(root, 'port', 'ngfx-probe'), '-B', wasm, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
  `-DKR_NGFX_SOURCE:PATH=${staged.replaceAll('\\', '/')}`, `-DCMAKE_TOOLCHAIN_FILE=${tools.emToolchainFile}`, `-DCMAKE_MAKE_PROGRAM=${tools.ninja}`]);
run(tools.cmake, ['--build', wasm]);

const failures = {
  'omit-index': { status: 3, diagnostic: /index buffer/i },
  'missing-register': { status: 2, diagnostic: /register 2 unavailable/ },
  'unexpected-validation': { status: 4, diagnostic: /uncaptured WebGPU error.*buffer usages/i },
  'missing-source': { status: 5, diagnostic: /source register 3 unavailable/ },
  'alias-source': { status: 6, diagnostic: /source and destination both register 2/ },
  'missing-api': { status: 4, diagnostic: /WebGPU API is unavailable/ },
  'missing-adapter': { status: 4, diagnostic: /WebGPU adapter:/ },
};
const clear = [160, 150, 84, 255];
const pattern = [[17, 53, 131, 64], [201, 37, 5, 128], [33, 160, 20, 0], [44, 12, 175, 255]];
const near = [28, 104, 219, 255];
const far = [205, 97, 30, 255];
const equal = [91, 31, 173, 255];
const writeWitness = [12, 200, 91, 255];
const firstStencil = [194, 25, 55, 255];
const masked = [120, 73, 203, 255];
const retainedStencil = [73, 190, 103, 255];
const color = [71, 29, 203, 255];
const alpha = [71, 29, 203, 96];
const states = {
  'depth-normal': { draws: 4, colors: [near, equal, near, equal], depthWriteControl: near },
  'depth-disabled': { draws: 4, colors: [far, equal, far, equal], depthWriteControl: writeWitness },
  'stencil-test': { draws: 4, colors: [firstStencil, clear, masked, retainedStencil] },
  'stencil-disabled': { draws: 4, colors: [firstStencil, firstStencil, masked, retainedStencil] },
  'rgb-mask': { draws: 1, colors: [color, color, color, color] },
  'rgba-mask': { draws: 1, colors: [alpha, alpha, alpha, alpha] },
};
const cases = [
  { name: 'missing-api', args: ['draw'], dpr: 1, initScript: () => {
    Object.defineProperty(navigator, 'gpu', { configurable: true, value: undefined });
  } },
  { name: 'missing-adapter', args: ['draw'], dpr: 1, initScript: () => {
    Object.defineProperty(navigator, 'gpu', { configurable: true, value: { requestAdapter: () => Promise.resolve(null) } });
  } },
  ...[1, 2].flatMap(dpr => ['draw', 'omit-draw', 'copy', 'copy-omit-draw',
    'omit-index', 'missing-register', 'unexpected-validation', 'missing-source', 'alias-source', ...Object.keys(states)]
    .map(name => ({ name, args: [name], dpr }))),
];
for await (const { testCase, result } of runWasmProbe(wasm, 'kr_ngfx_probe', cases, { headed: true, asynchronous: true })) {
  const { name, dpr } = testCase;
  const failure = failures[name];
  if (failure) {
    assert.equal(result.status, failure.status);
    assert.match(result.stderr, failure.diagnostic);
    console.log(`DPR ${dpr} ${name}: exit=${result.status} ${result.stderr}`);
    continue;
  }

  assert.equal(result.status, 0, result.stderr);
  assert.equal(result.stderr, '');
  const observed = JSON.parse(result.stdout);
  assert.ok(Math.abs(observed.dpr - dpr) < 0.000001, `Expected DPR ${dpr}, observed ${observed.dpr}`);
  assert.equal(observed.samples, 64);
  assert.equal(observed.mismatches, 0);
  const state = states[name];
  if (state) {
    assert.equal(observed.geometry.draws, state.draws);
    assert.deepEqual(observed.quadrants, state.colors);
    assert.deepEqual(observed.depthWriteControl, state.depthWriteControl);
    console.log(`DPR ${dpr} ${name}: ${JSON.stringify(observed)}`);
    continue;
  }

  const copy = name.startsWith('copy');
  const draw = name === 'draw' || name === 'copy';
  assert.equal(observed.register, copy ? 2 : 1);
  assert.deepEqual(observed.rect, [0, 0, 64, 64]);
  assert.equal(observed.packed, copy ? 'ffffffff' : 'ff669955');
  assert.deepEqual(observed.indexOrder, [0, 1, 2, 0, 2, 3]);
  assert.deepEqual(observed.geometry, { reserved: 512, vertices: 4, vertexBytes: 144, indices: 6, indexBytes: 24, draws: draw ? 1 : 0 });
  if (copy) {
    assert.equal(observed.source, 1);
    assert.deepEqual(observed.quadrants, draw ? pattern : pattern.map(() => clear));
  } else {
    assert.deepEqual(observed.rgba, draw ? [64, 90, 28, 255] : clear);
  }
  console.log(`DPR ${dpr} ${name}: ${JSON.stringify(observed)}`);
}
