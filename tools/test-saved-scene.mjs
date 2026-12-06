import assert from 'node:assert/strict';
import { execFileSync, spawnSync } from 'node:child_process';
import { readFileSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { stageSavedScene } from './stage-saved-scene.mjs';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';

assert.equal(process.argv.length, 3, 'Usage: node tools/test-saved-scene.mjs <Entrance game.sav>');
const save = resolve(process.argv[2]);
const root = resolve(import.meta.dirname, '..');
const run = stageSavedScene();
const grids = join(run, 'reference');
execFileSync('python', ['-B', join(root, 'tools/export-native-terrain.py'), save, grids]);
const manifest = JSON.parse(readFileSync(join(grids, 'terrain.json')));
const oracle = [manifest.height, manifest.tiles, manifest.averageColor].map(grid => readFileSync(join(grids, grid.file)));
for (const h of manifest.holes) {
  const b = Buffer.alloc(9 + h.polygon.length * 8);
  b.writeInt32LE(h.height);
  b[4] = Number(h.visible);
  b.writeUInt32LE(h.polygon.length, 5);
  h.polygon.forEach(([x, y], i) => { b.writeFloatLE(x, 9 + i * 8); b.writeFloatLE(y, 13 + i * 8); });
  oracle.push(b);
}
const expected = Buffer.concat(oracle);
const args = ['-S', join(root, 'port/saved-scene'), `-DKR_SCENE_SAVE_SOURCE:PATH=${run.replaceAll('\\', '/')}`];
const native = join(run, 'native'), wasm = join(run, 'wasm');
function cmake(args, env = process.env) { execFileSync(tools.cmake, args, { stdio: 'inherit', env }); }
cmake([...args, '-B', native, '-G', 'Visual Studio 17 2022', '-A', 'Win32']);
cmake(['--build', native, '--config', 'Release']);
cmake([...args, '-B', wasm, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', `-DCMAKE_TOOLCHAIN_FILE=${tools.emToolchainFile}`,
  `-DCMAKE_MAKE_PROGRAM=${tools.ninja}`], emscriptenEnv());
cmake(['--build', wasm], emscriptenEnv());
const bytes = readFileSync(save);
const cases = [
  { name: 'Entrance', bytes, status: 0 },
  { name: 'incomplete slot header', bytes: bytes.subarray(0, 12), status: 3 },
];
function verify(test, result) {
  assert.equal(result.status, test.status, result.stderr);
  if (result.status === 0) {
    const [summary, hex] = result.stdout.trim().split(/\r?\n/);
    assert.equal(summary, [3845, ...manifest.cells, manifest.holes.length].join(' '));
    assert.equal(hex, expected.toString('hex'));
  } else assert.equal(result.stdout.trim(), '');
}
for (const test of cases) {
  const path = join(run, 'input.sav');
  writeFileSync(path, test.bytes);
  verify(test, spawnSync(join(native, 'Release/kr_saved_terrain.exe'), [path], { encoding: 'utf8' }));
}
const webCases = cases.map(test => ({ name: test.name, args: ['/input.sav'], files: { '/input.sav': [...test.bytes] } }));
for await (const { testCase, result } of runWasmProbe(wasm, 'kr_saved_terrain', webCases)) {
  verify(cases.find(t => t.name === testCase.name), result);
  console.log(`Win32 and Chromium ${testCase.name}: exit=${result.status}`);
}
