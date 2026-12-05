// Run the pinned read-only FileIO seam in Win32 and optionally Chromium.
// [TESTED: 2026-12-06 · four matching Win32 and Chromium cases · testcases/reports/2026-12-06_port_wasm.md]
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { join, resolve } from 'node:path';
import { fileioCases, fileioFixture, verifyFileio } from '../port/fileio-probe/cases.mjs';
import { stageReconstruction } from './stage-reconstruction.mjs';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';

const root = resolve(import.meta.dirname, '..');
const probe = join(root, 'port', 'fileio-probe');

const flags = process.argv.slice(2);
assert.ok(flags.length === 0 || (flags.length === 1 && ['--stage-only', '--wasm'].includes(flags[0])),
  'Usage: node tools/test-port-fileio.mjs [--stage-only|--wasm]');
const { runDir, staged } = stageReconstruction('fileio', [
  'port/fileio-probe/CMakeLists.txt', 'port/fileio-probe/cases.mjs', 'port/fileio-probe/check.mjs',
  'port/fileio-probe/compat.h', 'port/fileio-probe/probe.cpp', 'tools/test-port-fileio.mjs',
]);

const sourceArg = `-DKR_FILEIO_SOURCE:PATH=${staged.replaceAll('\\', '/')}`;
const run = (file, args, options = {}) => execFileSync(file, args, { cwd: root, stdio: 'inherit', ...options });
if (flags[0] !== '--stage-only') {
  const native = join(runDir, 'native');
  run(tools.cmake, ['-S', probe, '-B', native, '-G', 'Visual Studio 17 2022', '-A', 'Win32',
    sourceArg, `-DKR_NODE:FILEPATH=${process.execPath.replaceAll('\\', '/')}`]);
  run(tools.cmake, ['--build', native, '--config', 'Release']);
  run(tools.ctest, ['--test-dir', native, '-C', 'Release', '--verbose', '--output-on-failure']);
}
if (flags[0] === '--wasm') {
  const wasm = join(runDir, 'wasm');
  const options = { env: emscriptenEnv() };
  run(tools.cmake, ['-S', probe, '-B', wasm, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', sourceArg,
    `-DCMAKE_TOOLCHAIN_FILE=${tools.emToolchainFile}`, `-DCMAKE_MAKE_PROGRAM=${tools.ninja}`], options);
  run(tools.cmake, ['--build', wasm], options);

  const path = '/probe.res';
  const cases = fileioCases.map(name => {
    const bytes = fileioFixture(name);
    return { name, args: [path], files: bytes ? { [path]: [...bytes] } : {} };
  });
  for await (const { testCase, result } of runWasmProbe(wasm, 'kr_fileio_probe', cases)) {
    console.log(`Chromium ${testCase.name}: ${verifyFileio(testCase.name, result)}`);
  }
}
