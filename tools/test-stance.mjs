import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { join, resolve } from 'node:path';
import { stageStance } from './stage-stance.mjs';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';

const root = resolve(import.meta.dirname, '..');
const flags = process.argv.slice(2);
const cases = [{ name: 'authored controls', args: [], expected: 'stance controls passed' }];
if (flags.length) {
  assert.ok(flags[0] === '--complete' && flags.length >= 7 && (flags.length - 2) % 5 === 0,
    'Usage: node tools/test-stance.mjs [--complete Complete --pair before.sav after.sav crouch|stand changed|rejected|unchanged ...]');
  const complete = resolve(flags[1]);
  function observation(path) {
    return JSON.parse(execFileSync('python', ['-B', 'tools/export-native-actor.py', resolve(path),
      '--complete', complete, '--stance-only'], { cwd: root, encoding: 'utf8' }));
  }
  for (let i = 2; i < flags.length; i += 5) {
    const [option, beforePath, afterPath, name, status] = flags.slice(i, i + 5);
    assert.equal(option, '--pair');
    const target = { crouch: 1, stand: 2 }[name];
    const code = { unchanged: 1, rejected: 2, changed: 3 }[status];
    assert.ok(target && code);
    const before = observation(beforePath), after = observation(afterPath);
    assert.deepEqual(before.gridCell, after.gridCell);
    assert.equal(before.persona, after.persona);
    const s = before.stance;
    for (const key of ['maxAP', 'realTime', 'cheatFlags', 'frozenToMax', 'hasCheapPose',
      'baseCostPresent', 'baseCostAP', 'cheapPoseParameter']) assert.equal(s[key], after.stance[key], key);
    const args = [s.pose, s.currentAP, s.maxAP, +s.frozenToMax, +s.realTime, s.cheatFlags,
      +s.hasCheapPose, s.cheapPoseParameter, +s.baseCostPresent, s.baseCostAP, target].map(String);
    // Paired-slot validation is pinned to Complete's missing RPGAP 21; with a
    // real change the native paid-cost floor is one. Synthetic controls cover other costs.
    assert.equal(s.baseCostPresent, false);
    cases.push({ name: `${before.saveSha256.slice(0, 8)} -> ${after.saveSha256.slice(0, 8)}`, args,
      expected: `status=${code} cost=${s.pose === target ? 0 : 1} pose=${after.stance.pose} raw=${after.stance.currentAP} displayed=${after.actionPoints}` });
  }
}
const { runDir, staged } = stageStance();
const common = ['-S', join(root, 'port', 'stance'), '-DKR_STANCE_SOURCE:PATH=' + staged.replaceAll('\\', '/')];
const native = join(runDir, 'native'), wasm = join(runDir, 'wasm');
function cmake(args, env = process.env) {
  execFileSync(tools.cmake, args, { cwd: root, stdio: 'inherit', env });
}
cmake([...common, '-B', native, '-G', 'Visual Studio 17 2022', '-A', 'Win32']);
cmake(['--build', native, '--config', 'Release']);
for (const test of cases) {
  assert.equal(execFileSync(join(native, 'Release', 'kr_stance_probe.exe'), test.args,
    { encoding: 'utf8' }).trim(), test.expected, test.name);
}
cmake([...common, '-B', wasm, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
  '-DCMAKE_TOOLCHAIN_FILE=' + tools.emToolchainFile, '-DCMAKE_MAKE_PROGRAM=' + tools.ninja], emscriptenEnv());
cmake(['--build', wasm], emscriptenEnv());
for await (const { testCase, result } of runWasmProbe(wasm, 'kr_stance_probe', cases)) {
  assert.equal(result.status, 0, result.stderr);
  assert.equal(result.stdout.trim(), testCase.expected, testCase.name);
  console.log(`Win32/Chromium ${testCase.name}: ${testCase.expected}`);
}
