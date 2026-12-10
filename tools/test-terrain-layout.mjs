// Compare the native material planner's complete 256-square group color buffer across runtimes.
import assert from 'node:assert/strict';
import { execFileSync, spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { readFileSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { stageReconstruction } from './stage-reconstruction.mjs';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';

const root = resolve(import.meta.dirname, '..');
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
const flags = process.argv.slice(2);
assert.ok(flags.length === 0 || (flags.length === 2 && flags[0] === '--map3845-tiles'),
  'Usage: node tools/test-terrain-layout.mjs [--map3845-tiles path/to/tiles.u8]');
const dataPin = 'ae9231708a0c5e375c67e3bd4615c59fe113cb11';
const assets = {};
for (const [id, digest] of [
  [1913, '9fd171acbef0ae3ed45f81d6abaea9655c5cb67ee75f08026f4f20994078897a'],
  [1971, 'b5a9d8217732b64cb059724bb9e700e1960c8ac9cf9d3897bd52e200e2b70466'],
  [1716, '776dee48cfdc84834a589fde3b1d28468b5b8614e8c9bde5b6b34584f354a0e2'],
]) {
  const bytes = execFileSync('git', ['--no-replace-objects', '-C', join(root, 'upstream'), 'show',
    dataPin + ':Complete/Textures/' + id]);
  assert.equal(sha(bytes), digest);
  assets[id] = bytes;
}
const flat = Buffer.alloc(129 * 129, 79);
const mixed = Buffer.from(Array.from({ length: 81 }, (_, i) => ((i % 9) + Math.floor(i / 9)) % 3 === 0 ? 74 : 76));
const cases = [
  { name: 'flat', tiles: flat, dimensions: [128, 128], group: [0, 0], ids: [1971],
    digest: '89d0b1d29406b06d0940d9cd4ff06f2738c7b7b2a7ef0cbfe0bba70b4b26d448' },
  { name: 'mixed', tiles: mixed, dimensions: [8, 8], group: [0, 0], ids: [1913, 1971, 1716],
    digest: '11389cf2c63715add8daca84220f599ab21e2b6d8c842b88c2b384c2e4b5a2a5' },
  { name: 'missing_mask', tiles: mixed, dimensions: [8, 8], group: [0, 0], ids: [1913, 1971] },
  { name: 'unknown_tile', tiles: Buffer.alloc(81, 78), dimensions: [8, 8], group: [0, 0], ids: [1971] },
  { name: 'short_map', tiles: mixed.subarray(0, -1), dimensions: [8, 8], group: [0, 0], ids: [1913, 1971, 1716] },
];
if (flags.length) {
  const tiles = readFileSync(flags[1]);
  assert.equal(sha(tiles), '3422212c8d77c6cfb9a01f5930464997ee6e15eaad6fb8ad3715909a0f8439a1');
  for (const [x, y, digest] of [
    [0, 0, '27111c6e56beabeeaee4de3edbd7a8dc284750f2d1a82da8d7d7bc6942adbcd3'],
    [2, 9, 'e757b44c189d438aa2047ea57538b40746530e487a57fa453a18706db7c79fb6'],
    [3, 11, '02d713f043faebb6903e2c27ee448502ea8feb71d8b7785be1a9e8c17cef70b8'],
    [6, 14, '420d508d8f541c73090d1c8f206fb9fd1fb41dad22df24823406abe85389c817'],
  ]) cases.push({ name: 'map3845_' + x + '_' + y, tiles, dimensions: [56, 120], group: [x, y], ids: [1913, 1971, 1716], digest });
}
const adapters = ['CMakeLists.txt', 'terrain-layout.cpp', 'terrain-layout.h', 'layout-native.h',
  'terrain-spots.cpp', 'terrain-spots.h', 'spot-native.h', 'probe.cpp'];
const { runDir, staged } = stageReconstruction('terrainLayout', [...adapters.map(f => 'port/terrain-layout/' + f), 'tools/test-terrain-layout.mjs']);
const texture = stageReconstruction('terrain', ['port/terrain-texture/CMakeLists.txt', 'port/terrain-texture/terrain-texture.cpp',
  'port/terrain-texture/terrain-texture.h', 'port/terrain-texture/terrain-storage.h', 'port/fileio-probe/compat.h']);
const args = ['-S', join(root, 'port', 'terrain-layout'), '-DKR_TERRAIN_LAYOUT_SOURCE=' + staged.replaceAll('\\', '/'),
  '-DKR_TERRAIN_SOURCE=' + texture.staged.replaceAll('\\', '/')];
const native = join(runDir, 'native'), wasm = join(runDir, 'wasm');
function run(args, env = process.env) {
  execFileSync(tools.cmake, args, { cwd: root, env, stdio: 'inherit' });
}
run([...args, '-B', native, '-G', 'Visual Studio 17 2022', '-A', 'Win32']);
run(['--build', native, '--config', 'Release']);
run([...args, '-B', wasm, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
  '-DCMAKE_TOOLCHAIN_FILE=' + tools.emToolchainFile, '-DCMAKE_MAKE_PROGRAM=' + tools.ninja], emscriptenEnv());
run(['--build', wasm], emscriptenEnv());
function verify(runtime, test, result) {
  if (test.digest) {
    assert.equal(result.status, 0, result.stderr);
    const hex = result.stdout.trim();
    assert.equal(hex.length, 256 * 256 * 8);
    assert.equal(sha(Buffer.from(hex, 'hex')), test.digest, test.name);
    assert.equal(result.stderr.trim(), '');
  } else {
    assert.equal(result.status, 3);
    assert.equal(result.stderr.trim(), 'invalid terrain layout');
    assert.equal(result.stdout.trim(), '');
  }
  console.log(`${runtime} ${test.name}: ${test.digest ?? 'rejected'}`);
}
for (const [name, bytes] of Object.entries(assets)) writeFileSync(join(runDir, name), bytes);
const browser = [];
for (const test of cases) {
  const ids = [1913, 1971, 1716].map(id => test.ids.includes(id) ? String(id) : 'absent');
  const files = [...ids, test.name + '.tiles'];
  writeFileSync(join(runDir, files[3]), test.tiles);
  const coords = [...test.dimensions, ...test.group].map(String);
  const result = spawnSync(join(native, 'Release', 'kr_layout_probe.exe'), [...files.map(f => join(runDir, f)), ...coords], { encoding: 'utf8' });
  if (result.error) throw result.error;
  verify('Win32', test, result);
  browser.push({
    name: test.name, args: [...files.map(f => '/' + f), ...coords],
    files: {
      ...Object.fromEntries(test.ids.map(id => ['/' + id, [...assets[id]]])),
      ['/' + files[3]]: [...test.tiles],
    },
  });
}
for await (const { testCase, result } of runWasmProbe(wasm, 'kr_layout_probe', browser)) {
  verify('Chromium', cases.find(test => test.name === testCase.name), result);
}
