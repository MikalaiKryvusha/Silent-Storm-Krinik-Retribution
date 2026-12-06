// Compare the native terrain tile's base mip from the same pinned reader in Win32 and Chromium.
import assert from 'node:assert/strict';
import { execFileSync, spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { stageReconstruction } from './stage-reconstruction.mjs';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';

const root = resolve(import.meta.dirname, '..');
const sha256 = bytes => createHash('sha256').update(bytes).digest('hex');
const asset = execFileSync('git', ['--no-replace-objects', '-C', join(root, 'upstream'), 'show',
  'ae9231708a0c5e375c67e3bd4615c59fe113cb11:Complete/Textures/1971']);
assert.equal(sha256(asset), 'b5a9d8217732b64cb059724bb9e700e1960c8ac9cf9d3897bd52e200e2b70466');

// Two distinct colors and alpha values independently check conversion into browser channel order.
const patch = Buffer.alloc(32);
[0x504d4d, 6, 0, 2, 1, 1].forEach((value, i) => patch.writeUInt32LE(value, 4 * i));
Buffer.from([1, 23, 45, 67, 89, 101, 123, 145]).copy(patch, 24);
function withField(offset, value) {
  const bytes = Buffer.from(patch);
  bytes.writeUInt32LE(value, offset);
  return bytes;
}
const cases = [
  { name: 'terrain_1971', bytes: asset, dimensions: '256 64 7',
    digest: '67d21fe0ef3308f2d71a38ebaf0adc93ac17b3c8f58aaae2292e596df9272c5c' },
  { name: 'channel_order', bytes: patch, dimensions: '2 1 1',
    digest: sha256(Buffer.from([45, 23, 1, 67, 123, 101, 89, 145])) },
  { name: 'bad_signature', bytes: withField(0, 0) },
  { name: 'bad_format', bytes: withField(4, 1) },
  { name: 'bad_dimensions', bytes: withField(12, 0x7fffffff) },
  { name: 'bad_levels', bytes: withField(20, 2) },
  { name: 'short_header', bytes: patch.subarray(0, 12) },
  { name: 'short_last_mip', bytes: asset.subarray(0, -1) },
  { name: 'extra_data', bytes: Buffer.concat([patch, Buffer.from([0])]) },
];
const sources = ['terrain-texture.h', 'terrain-texture.cpp', 'terrain-storage.h', 'probe.cpp', 'CMakeLists.txt'];
const { runDir, staged } = stageReconstruction('terrain', [...sources.map(f => 'port/terrain-texture/' + f),
  'port/fileio-probe/compat.h', 'tools/test-terrain-texture.mjs']);
const source = join(root, 'port', 'terrain-texture');
const args = ['-S', source, '-DKR_TERRAIN_SOURCE:PATH=' + staged.replaceAll('\\', '/')];
const native = join(runDir, 'native');
const wasm = join(runDir, 'wasm');
function run(args, env = process.env) {
  execFileSync(tools.cmake, args, { cwd: root, env, stdio: 'inherit' });
}
run([...args, '-B', native, '-G', 'Visual Studio 17 2022', '-A', 'Win32']);
run(['--build', native, '--config', 'Release']);
run([...args, '-B', wasm, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
  '-DCMAKE_TOOLCHAIN_FILE=' + tools.emToolchainFile, '-DCMAKE_MAKE_PROGRAM=' + tools.ninja], emscriptenEnv());
run(['--build', wasm], emscriptenEnv());

function verify(test, { status, stdout, stderr }, runtime) {
  if (test.digest) {
    assert.equal(status, 0, stderr);
    const [dimensions, hex, ...extra] = stdout.trim().split(/\r?\n/);
    assert.equal(dimensions, test.dimensions);
    assert.deepEqual(extra, []);
    assert.match(hex, /^[0-9a-f]+$/);
    const [width, height] = dimensions.split(' ').map(Number);
    assert.equal(hex.length, width * height * 8);
    assert.equal(sha256(Buffer.from(hex, 'hex')), test.digest);
    assert.equal(stderr.trim(), '');
  } else {
    assert.equal(status, 3, test.name);
    assert.equal(stderr.trim(), 'invalid terrain MMP');
    assert.equal(stdout.trim(), '');
  }
  console.log(`${runtime} ${test.name}: ${test.digest ?? 'rejected'}`);
}

for (const test of cases) {
  const file = join(runDir, test.name + '.mmp');
  writeFileSync(file, test.bytes);
  const result = spawnSync(join(native, 'Release', 'kr_terrain_probe.exe'), [file], { encoding: 'utf8' });
  if (result.error) throw result.error;
  verify(test, result, 'Win32');
}
const browserCases = cases.map(test => ({ name: test.name, args: ['/tile.mmp'], files: { '/tile.mmp': [...test.bytes] } }));
for await (const { testCase, result } of runWasmProbe(wasm, 'kr_terrain_probe', browserCases)) {
  verify(cases.find(test => test.name === testCase.name), result, 'Chromium');
}
