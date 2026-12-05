// Compare the staged NGfx caller's EmdawnWebGPU output with the authored reference.
// [TESTED: 2026-12-06 · ten headed Chromium cases · testcases/reports/2026-12-06_ngfx_wasm.md]
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { join, resolve } from 'node:path';
import { stageReconstruction } from './stage-reconstruction.mjs';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';

assert.equal(process.argv.length, 2, 'Usage: node tools/test-ngfx-wasm.mjs');
const root = resolve(import.meta.dirname, '..');
const { runDir, staged } = stageReconstruction('ngfx', [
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
};
const cases = [1, 2].flatMap(dpr => ['draw', 'omit-draw', ...Object.keys(failures)].map(name => ({ name, args: [name], dpr })));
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
  const draw = name === 'draw';
  assert.ok(Math.abs(observed.dpr - dpr) < 0.000001, `Expected DPR ${dpr}, observed ${observed.dpr}`);
  assert.equal(observed.register, 1);
  assert.deepEqual(observed.rect, [0, 0, 64, 64]);
  assert.equal(observed.packed, 'ff669955');
  assert.deepEqual(observed.indexOrder, [0, 1, 2, 0, 2, 3]);
  assert.deepEqual(observed.geometry, { reserved: 512, vertices: 4, vertexBytes: 144, indices: 6, indexBytes: 24, draws: draw ? 1 : 0 });
  assert.equal(observed.samples, 64);
  assert.equal(observed.mismatches, 0);
  assert.deepEqual(observed.rgba, draw ? [64, 90, 28, 255] : [160, 150, 84, 255]);
  console.log(`DPR ${dpr} ${name}: ${JSON.stringify(observed)}`);
}
