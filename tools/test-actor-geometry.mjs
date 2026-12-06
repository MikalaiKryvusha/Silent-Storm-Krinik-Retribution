// Compare all exported vertex attributes, skin weights and triangles to the pinned mesh records.
import assert from 'node:assert/strict';
import { execFileSync, spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { stageActorGeometry } from './stage-actor-geometry.mjs';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';

const root = resolve(import.meta.dirname, '..');
const hash = data => createHash('sha256').update(data).digest('hex');
const cases = [
  [1793, 232, 852, '28e7f86ec529f7b24afdfc5265e1fa507fef1d3d0f4a74a351ee89f54edb6608', '53175a6904875b2d41267b5a5a473de1fd988d984f7a557c7c99e7c1be6f8fd7'],
  [67329, 576, 732, '2a8d4d613d1c4c5c72c51db158b129f3e3abdf29792ab3ec884141a063e07633', '27f324b6cf5fb47739d2aa32250dae8f7b9c243e0c889eb232c87e70ea95de99'],
  [132865, 462, 1908, '599d0ed664e259bafd382d6d3de3be9f6d1fc04de1bad3767ae8443431b9b200', 'a87e71242d64b0263e13cf22e7d525334a936db8671c4576a0fa5f5429b73b87'],
  [198401, 53, 159, '22eecfc75d86bea0ce8696e95d46ebf7f98e7ca7e1fd4b5ac7d5e82e5fa2d83d', '671e9ad111f4e01af1db75e3dc032502dc8c913f6f53b129336702fb821828c2'],
].map(([id, vertices, indices, sourceHash, digest]) => {
  const bytes = execFileSync('git', ['--no-replace-objects', '-C', join(root, 'upstream'), 'show',
    'ae9231708a0c5e375c67e3bd4615c59fe113cb11:Complete/Geometries/' + id]);
  assert.equal(hash(bytes), sourceHash);
  return { name: String(id), vertices, indices, bytes, digest };
});

// Independently construct a quad. Its fan diagonal and two unequal bone influences
// distinguish vertex order, triangle winding, bone order and implicit normalization.
function chunk(id, bytes) {
  const header = Buffer.alloc(bytes.length < 128 ? 2 : 5);
  header[0] = id;
  if (header.length === 2) header[1] = bytes.length * 2;
  else header.writeUInt32LE(bytes.length * 2 + 1, 1);
  return Buffer.concat([header, bytes]);
}
const u32 = n => { const b = Buffer.alloc(4); b.writeUInt32LE(n); return b; };
const vector = (id, count, bytes) => chunk(id, Buffer.concat([chunk(1, u32(count)), chunk(2, bytes)]));
function quad({ indices = [0, 1, 2, 3], end = 4, bone = 7, skip = false, badVertex = false } = {}) {
  const vertices = Buffer.alloc(4 * 60);
  const expected = Buffer.alloc(4 * 52 + 6 * 2);
  const weights = Buffer.alloc(8 * 12);
  for (let i = 0; i < 4; ++i) {
    const attrs = [i % 2, i >> 1, -0.5, 0, 0, 1, 0.25 * i, 0.125];
    attrs.forEach((v, k) => {
      vertices.writeFloatLE(v, 60 * i + 4 * k);
      expected.writeFloatLE(v, 52 * i + 4 * k);
    });
    for (let k = 0; k < 2; ++k) {
      const offset = (2 * i + k) * 12;
      const w = k === 0 ? 0.25 : 0.625;
      weights.writeFloatLE(w, offset);
      weights.writeInt32LE(skip && i === 1 ? 2 : i, offset + 4);
      weights.writeInt32LE(k === 0 ? 2 : bone, offset + 8);
      expected.writeFloatLE(w, 52 * i + 32 + k * 4);
      expected[52 * i + 48 + k] = k === 0 ? 2 : 7;
    }
  }
  if (badVertex) vertices.writeFloatLE(NaN);
  [0, 1, 2, 0, 2, 3].forEach((value, i) => expected.writeUInt16LE(value, 208 + 2 * i));
  const indexBytes = Buffer.alloc(8);
  indices.forEach((v, i) => indexBytes.writeUInt16LE(v, i * 2));
  const polys = Buffer.alloc(4);
  polys.writeUInt16LE(end, 2);
  const primary = Buffer.concat([vector(1, 4, vertices), vector(2, 4, indexBytes),
    vector(3, 2, polys), vector(5, 8, weights)]);
  const bytes = Buffer.concat([chunk(1, primary), chunk(0, Buffer.alloc(0)), chunk(2, Buffer.alloc(0))]);
  return { bytes, digest: hash(expected), vertices: 4, indices: 6 };
}
cases.push({ name: 'quad', ...quad() });
for (const [name, options] of [['index', { indices: [4, 1, 2, 3] }], ['end', { end: 3 }],
  ['bone', { bone: 46 }], ['weight_gap', { skip: true }], ['nan', { badVertex: true }]]) {
  cases.push({ name, bytes: quad(options).bytes });
}
cases.push({ name: 'truncated', bytes: cases[0].bytes.subarray(0, -1) });

const { runDir, staged } = stageActorGeometry();
const native = join(runDir, 'actor-native');
const wasm = join(runDir, 'actor-wasm');
const config = ['-S', join(root, 'port/actor-geometry'), '-DKR_ACTOR_SOURCE:PATH=' + staged.replaceAll('\\', '/')];
function cmake(args, env = process.env) {
  execFileSync(tools.cmake, args, { cwd: root, env, stdio: 'inherit' });
}
cmake([...config, '-B', native, '-G', 'Visual Studio 17 2022', '-A', 'Win32']);
cmake(['--build', native, '--config', 'Release']);
cmake([...config, '-B', wasm, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', '-DCMAKE_TOOLCHAIN_FILE=' + tools.emToolchainFile,
  '-DCMAKE_MAKE_PROGRAM=' + tools.ninja], emscriptenEnv());
cmake(['--build', wasm], emscriptenEnv());
function verify(test, result, platform) {
  assert.equal(result.status, test.digest ? 0 : 3, test.name + ': ' + result.stderr);
  assert.equal(result.stderr.trim(), '');
  if (test.digest) {
    const [counts, hex, ...extra] = result.stdout.trim().split(/\r?\n/);
    assert.equal(counts, test.vertices + ' ' + test.indices);
    assert.deepEqual(extra, []);
    assert.match(hex, /^[a-f0-9]+$/);
    assert.equal(hex.length, 2 * (52 * test.vertices + 2 * test.indices));
    assert.equal(hash(Buffer.from(hex, 'hex')), test.digest);
  } else assert.equal(result.stdout.trim(), '');
  console.log(`${platform} ${test.name}: ${test.digest ?? 'rejected'}`);
}
for (const test of cases) {
  const path = join(runDir, test.name + '.geom');
  writeFileSync(path, test.bytes);
  const result = spawnSync(join(native, 'Release/kr_actor_probe.exe'), [path], { encoding: 'utf8' });
  if (result.error) throw result.error;
  verify(test, result, 'Win32');
}
const browserCases = cases.map(test => ({ name: test.name, args: ['/part'], files: { '/part': [...test.bytes] } }));
for await (const { testCase, result } of runWasmProbe(wasm, 'kr_actor_probe', browserCases)) {
  verify(cases.find(t => t.name === testCase.name), result, 'Chromium');
}
