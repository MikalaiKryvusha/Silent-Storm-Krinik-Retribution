// Execute the authored map script in Win32 and in browser WASM, then check its output against the native
// save.
import assert from 'node:assert/strict';
import {execFileSync, spawnSync} from 'node:child_process';
import {createHash} from 'node:crypto';
import {readFileSync, writeFileSync} from 'node:fs';
import {join, resolve} from 'node:path';
import {emscriptenEnv, tools} from './toolchain.mjs';
import {runWasmProbe} from './wasm-probe.mjs';
import {stageSceneScript} from './stage-scene-script.mjs';

const root = resolve(import.meta.dirname, '..');
const flags = process.argv.slice(2);
assert.ok(
    flags.length === 2 && flags[0] === '--native-save',
    'Usage: node tools/test-scene-script.mjs --native-save path/to/Entrance/game.sav');
const {runDir, staged, luaStaged} = stageSceneScript();
const exported = join(runDir, 'script');
execFileSync(
    'python', ['-B', join(root, 'tools', 'export-scene-script.py'), resolve(flags[1]), exported],
    {stdio: 'inherit'});
const meta = JSON.parse(readFileSync(join(exported, 'script.json')));
const code = readFileSync(join(exported, meta.file));
assert.deepEqual([meta.variantId, meta.templateId, meta.scriptId], [3845, 2292, 60]);
assert.equal(meta.sha256, '47d4e7e151f4be18a5518d4e6f61d93de67e05bc7ecdfaad5e1b1c5192c49877');
assert.equal(createHash('sha256').update(code).digest('hex'), meta.sha256);
assert.deepEqual(meta.savedVariables, {PlatformPlace: '0', ETStoreState: '0'});
assert.deepEqual(meta.objects.map(o => [o.name, o.stage, o.maxStage, o.hp, o.maxHp]), [
  ['PLATFORM', 0, 4, 1949, 1949],
  ['SW', 0, 1, 14, 14],
]);
const objects = Buffer.from(
    meta.objects.map(o => [o.name, o.classId, o.stage, o.maxStage, o.hp, o.maxHp].join(' ')).join('\n'));
writeFileSync(join(runDir, 'objects.txt'), objects);

const native = join(runDir, 'native'), wasm = join(runDir, 'wasm');
const args = [
  '-S', join(root, 'port', 'scene-script'), '-DKR_SCENE_SCRIPT_SOURCE:PATH=' + staged.replaceAll('\\', '/'),
  '-DKR_LUA_SOURCE:PATH=' + luaStaged.replaceAll('\\', '/')
];
function cmake(args, env = process.env) {
  execFileSync(tools.cmake, args, {env, stdio: 'inherit'});
}
cmake([...args, '-B', native, '-G', 'Visual Studio 17 2022', '-A', 'Win32']);
cmake(['--build', native, '--config', 'Release', '--parallel', '4']);
cmake(
    [
      ...args, '-B', wasm, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
      '-DCMAKE_TOOLCHAIN_FILE=' + tools.emToolchainFile, '-DCMAKE_MAKE_PROGRAM=' + tools.ninja
    ],
    emscriptenEnv());
cmake(['--build', wasm], emscriptenEnv());

const tests = [
  {name: 'startup'},
  {name: 'reset'},
  {name: 'retry'},
  {name: 'refresh-hp'},
  {name: 'audio', error: 'PlaySound requires native audio'},
  {name: 'stage', error: 'stage change requires native world effects'},
  {name: 'wrong-class', error: 'Entrance object name or class mismatch'},
];
function check(test, result) {
  const normalize = s => s.trim().replaceAll('\r\n', '\n');
  if (test.error) {
    assert.equal(result.status, 2, test.name);
    assert.equal(normalize(result.stdout), '');
    assert.ok(normalize(result.stderr).includes(test.error), result.stderr);
    return test.error;
  }
  assert.equal(result.status, 0, result.stderr);
  assert.equal(
      normalize(result.stderr), test.name === 'retry' ? 'error: PlaySound requires native audio' : '');
  const expected = [
    'stages=2 variables=' + (test.name === 'reset' ? 3 : 2),
    ...Object.entries(meta.savedVariables).map(([k, v]) => k + '=' + v)
  ];
  if (test.name === 'reset') expected.push('Unrelated=keep');
  expected.push(...meta.objects.map(o => `${o.name} stage=${o.stage}/${o.maxStage} hp=${o.hp}/${o.maxHp}`));
  assert.deepEqual(normalize(result.stdout).split('\n'), expected);
  return expected.join(' / ');
}
for (const test of tests) {
  const result = spawnSync(
      join(native, 'Release', 'kr_scene_script_probe.exe'),
      [join(exported, meta.file), join(runDir, 'objects.txt'), test.name],
      {encoding: 'utf8', timeout: 15000});
  if (result.error) throw result.error;
  console.log('Win32 ' + test.name + ': ' + check(test, result));
}
const cases = tests.map(t => ({
                          name: t.name,
                          args: ['/entrance.lua', '/objects.txt', t.name],
                          files: {'/entrance.lua': [...code], '/objects.txt': [...objects]}
                        }));
for await (const {testCase, result} of runWasmProbe(wasm, 'kr_scene_script_probe', cases))
  console.log('Chromium ' + testCase.name + ': ' + check(tests.find(t => t.name === testCase.name), result));
