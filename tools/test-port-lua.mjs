// Compare the staged Lua VM on both platforms. --scene includes the local Nival data checkout.
// [TESTED: 2026-12-06 · authored scripts and native scene constants · testcases/reports/2026-12-06_port_wasm.md]
import assert from 'node:assert/strict';
import { execFileSync, spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { stageReconstruction } from './stage-reconstruction.mjs';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';

const root = resolve(import.meta.dirname, '..');
const probe = join(root, 'port', 'lua-probe');
const cases = [
  { name: 'lua_expression', args: ['kr_probe_result = 6 * 7'], status: 0, stdout: 'Lua 4.0 value=42' },
  { name: 'lua_syntax', args: ['return ('], status: 3, stdout: '',
    diagnostic: /Lua 4\.0 status=3 detail=<expression> expected;\n  last token read: .<eof>./ },
  { name: 'lua_expression_control', args: ['kr_probe_result = 6 * 8'], status: 0, stdout: 'Lua 4.0 value=48' },
];

function verify(testCase, result) {
  const normalize = output => output.replaceAll('\r\n', '\n').trim();
  const observation = { status: result.status, stdout: normalize(result.stdout), stderr: normalize(result.stderr) };
  assert.equal(observation.status, testCase.status, observation.stderr);
  assert.equal(observation.stdout, testCase.stdout);
  if (testCase.diagnostic) assert.match(observation.stderr, testCase.diagnostic);
  else assert.equal(observation.stderr, '');
  return observation;
}

const scene = process.argv[2] === '--scene';
assert.ok(process.argv.length === 2 || (scene && process.argv.length === 3), 'Usage: node tools/test-port-lua.mjs [--scene]');
const { runDir, staged } = stageReconstruction('lua', [
  'port/fileio-probe/compat.h', 'port/lua-probe/CMakeLists.txt', 'port/lua-probe/lua-compat.h',
  'port/lua-probe/probe.cpp', 'tools/test-port-lua.mjs',
]);
// Use the pinned game-data blob on both platforms, independent of checkout line endings.
if (scene) {
  const script = execFileSync('git', ['--no-replace-objects', '-C', join(root, 'upstream'), 'show',
    'ae9231708a0c5e375c67e3bd4615c59fe113cb11:Complete/Scripts/Constants.l']);
  assert.equal(createHash('sha256').update(script).digest('hex'),
    '023585eff1043fe193e1daeea2ea97e3a3a71e73501c8a921da26455f66d768d');
  for (const [global, value] of [['POSE_CROUCH', 1], ['POSE_WALK', 2]]) {
    cases.push({ name: global, args: ['--file', 'Constants.l', global], files: { 'Constants.l': [...script] },
      status: 0, stdout: `Constants were loaded\nLua 4.0 value=${value}` });
  }
  cases.push({ name: 'missing_script', args: ['--file', 'missing.l', 'POSE_WALK'],
    status: 2, stdout: '', diagnostic: /^cannot read script$/ });
  writeFileSync(join(runDir, 'Constants.l'), script);
}
const sourceArg = `-DKR_LUA_SOURCE:PATH=${staged.replaceAll('\\', '/')}`;
const run = (file, args, options = {}) => execFileSync(file, args, { cwd: root, stdio: 'inherit', ...options });
const native = join(runDir, 'native');
const wasm = join(runDir, 'wasm');
run(tools.cmake, ['-S', probe, '-B', native, '-G', 'Visual Studio 17 2022', '-A', 'Win32', sourceArg]);
run(tools.cmake, ['--build', native, '--config', 'Release']);
const nativeResults = new Map(cases.map(testCase => {
  const result = spawnSync(join(native, 'Release', 'kr_lua_probe.exe'), testCase.args,
    { cwd: runDir, encoding: 'utf8', timeout: 30_000 });
  if (result.error) throw result.error;
  const observation = verify(testCase, result);
  console.log(`Win32 ${testCase.name}: exit=${observation.status} ${observation.stdout || observation.stderr}`);
  return [testCase.name, observation];
}));

const options = { env: emscriptenEnv() };
run(tools.cmake, ['-S', probe, '-B', wasm, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', sourceArg,
  `-DCMAKE_TOOLCHAIN_FILE=${tools.emToolchainFile}`, `-DCMAKE_MAKE_PROGRAM=${tools.ninja}`], options);
run(tools.cmake, ['--build', wasm], options);
for await (const { testCase, result } of runWasmProbe(wasm, 'kr_lua_probe', cases)) {
  const observation = verify(testCase, result);
  assert.deepEqual(observation, nativeResults.get(testCase.name), testCase.name);
  console.log(`Chromium ${testCase.name}: exit=${observation.status} ${observation.stdout || observation.stderr}`);
}
