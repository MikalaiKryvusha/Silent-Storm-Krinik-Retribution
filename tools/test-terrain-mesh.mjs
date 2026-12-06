// Verify the retained terrain group geometry in the native executable and in the browser WASM.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { stageReconstruction } from './stage-reconstruction.mjs';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';

const root = resolve(import.meta.dirname, '..');
const flags = process.argv.slice(2);
assert.ok(flags.length === 0 || (flags.length === 2 && flags[0] === '--map3845-height'),
  'Usage: node tools/test-terrain-mesh.mjs [--map3845-height path/to/height.u16le]');
const mapFile = flags.length ? resolve(flags[1]) : null;
const mapBytes = mapFile ? readFileSync(mapFile) : null;
if (mapBytes) assert.equal(createHash('sha256').update(mapBytes).digest('hex'),
  'eb92adb9cd91af077f65d03f862e90fe8a9065917672ef99b1cb194772a589e9');
const files = ['CMakeLists.txt', 'terrain-mesh.h', 'terrain-mesh.cpp', 'terrain-native.h', 'probe.cpp'];
const { runDir, staged } = stageReconstruction('terrainMesh', [
  ...files.map(name => 'port/terrain-mesh/' + name), 'tools/test-terrain-mesh.mjs',
]);
const source = join(root, 'port', 'terrain-mesh');
const args = ['-S', source, '-DKR_TERRAIN_MESH_SOURCE:PATH=' + staged.replaceAll('\\', '/')];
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
const expected = [
  'default vertices=20736 triangles=32768 farCorner=(80,80,0)',
  'height control pos=(31.25,71.875,1.01562) uv=(0.25,0.375)',
  'invalid inputs rejected; previous mesh intact',
];
if (mapBytes) expected.push('map 3845 group=(0,0) heightTicks=271..321', 'map 3845 group=(6,14) heightTicks=723..881');
function verify(runtime, stdout) {
  assert.deepEqual(stdout.trim().split(/\r?\n/), expected);
  console.log(`${runtime}: ${expected.join(' / ')}`);
}
verify('Win32', execFileSync(join(native, 'Release', 'kr_mesh_probe.exe'), mapFile ? [mapFile] : [], { encoding: 'utf8' }));
const testCase = { name: 'terrain mesh', args: mapBytes ? ['/heights'] : [], files: mapBytes ? { '/heights': [...mapBytes] } : {} };
for await (const { result } of runWasmProbe(wasm, 'kr_mesh_probe', [testCase])) {
  assert.equal(result.status, 0, result.stderr);
  assert.equal(result.stderr, '');
  verify('Chromium', result.stdout);
}
