// Compare the staged clipper with the live mission's independently serialized terrain parts.
import assert from 'node:assert/strict';
import { execFileSync, spawnSync } from 'node:child_process';
import { readFileSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';
import { stageTerrainHoles } from './stage-terrain-holes.mjs';

const root = resolve(import.meta.dirname, '..');
const flags = process.argv.slice(2);
assert.ok(flags.length === 0 || (flags.length === 2 && flags[0] === '--native-save'),
  'Usage: node tools/test-terrain-holes.mjs [--native-save path/to/Entrance/game.sav]');
const { runDir, staged, meshStaged } = stageTerrainHoles();
const native = join(runDir, 'native'), wasm = join(runDir, 'wasm');
const args = ['-S', join(root, 'port', 'terrain-holes'), '-DKR_TERRAIN_HOLES_SOURCE:PATH=' + staged.replaceAll('\\', '/'),
  '-DKR_TERRAIN_MESH_SOURCE:PATH=' + meshStaged.replaceAll('\\', '/')];
function cmake(args, env = process.env) {
  execFileSync(tools.cmake, args, { cwd: root, env, stdio: 'inherit' });
}
cmake([...args, '-B', native, '-G', 'Visual Studio 17 2022', '-A', 'Win32']);
cmake(['--build', native, '--config', 'Release']);
cmake([...args, '-B', wasm, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', '-DCMAKE_TOOLCHAIN_FILE=' + tools.emToolchainFile,
  '-DCMAKE_MAKE_PROGRAM=' + tools.ninja], emscriptenEnv());
cmake(['--build', wasm], emscriptenEnv());

const rect = (x1, y1, x2, y2) => ({ visible: false, height: -200, polygon: [[x1, y1], [x2, y1], [x2, y2], [x1, y2]] });
const flat = Buffer.alloc(57 * 121 * 2);
const tests = [
  { name: 'rectangular_controls', heights: flat, holes: [rect(1.25, 1.5, 4.25, 4.5), rect(8, 8, 16, 16)], area: 6647, empty: ['1,1'] },
  { name: 'visible_floor', heights: flat, holes: [{ ...rect(1, 1, 3, 3), visible: true }], reject: true },
  { name: 'overlapping_holes', heights: flat, holes: [rect(1, 1, 3, 3), rect(2, 2, 4, 4)], reject: true },
];
let saved;
if (flags.length) {
  const file = resolve(flags[1]), terrain = join(runDir, 'export'), polygons = join(runDir, 'groups.json');
  for (const [script, target] of [['export-native-terrain.py', terrain], ['export-native-holes.py', polygons]]) {
    execFileSync('python', ['-B', join(root, 'tools', script), file, target], { stdio: 'inherit' });
  }
  const manifest = JSON.parse(readFileSync(join(terrain, 'terrain.json')));
  const oracle = JSON.parse(readFileSync(polygons));
  assert.equal(oracle.saveSha256, manifest.saveSha256);
  assert.deepEqual(manifest.cells, [56, 120]);
  saved = new Map(oracle.groups.map(g => [[g.x, g.y].join(','), g.polygons.map(p =>
    p.map(([x, y]) => [Math.round(x * 4096), Math.round(y * 4096)]))]));
  assert.equal(saved.size, 105);
  tests.push({ name: 'Entrance', heights: readFileSync(join(terrain, 'height.u16le')), holes: manifest.holes,
    area: 6464, empty: ['3,10', '3,11'], oracle: saved });
}
function canonical(polygon) {
  // Keep loop orientation, allow a different first vertex.
  return polygon.map((_, i) => JSON.stringify([...polygon.slice(i), ...polygon.slice(0, i)])).sort()[0];
}
function areaTicks(polygon) {
  return polygon.reduce((sum, [x, y], i) => {
    const [nx, ny] = polygon[(i+1)%polygon.length];
    return sum + x*ny-y*nx;
  }, 0) / (2*4096*4096);
}
function verify(runtime, test, result) {
  if (test.reject) {
    assert.equal(result.status, 3, test.name);
    assert.equal(result.stdout.trim(), '');
    console.log(`${runtime} ${test.name}: rejected`);
    return;
  }
  assert.equal(result.status, 0, test.name + ': ' + result.stderr);
  assert.equal(result.stderr.trim(), '');
  const groups = new Map();
  let g;
  for (const line of result.stdout.trim().split(/\r?\n/)) {
    const [tag, ...rest] = line.split(' '), values = rest.map(Number);
    assert.ok(values.every(Number.isFinite));
    if (tag === 'g') {
      assert.equal(values.length, 2);
      assert.ok(!groups.has(rest.join(',')));
      g = { polys: [] };
      groups.set(rest.join(','), g);
    } else if (tag === 'p') {
      assert.ok(g && values.length >= 6 && values.length % 2 === 0);
      g.polys.push(Array.from({ length: values.length/2 }, (_, i) => values.slice(2*i, 2*i+2)));
    } else {
      assert.equal(tag, 'm');
      assert.equal(values.length, 3);
      assert.ok(g && g.area === undefined);
      [g.vertices, g.triangles, g.area] = values;
    }
  }
  let total=0, triangles=0;
  const empty=[];
  assert.equal(groups.size, 105);
  for (const [key, group] of groups) {
    const expected = test.oracle?.get(key) ?? group.polys;
    assert.deepEqual(group.polys.map(canonical).sort(), expected.map(canonical).sort(), key);
    const expectedArea = expected.reduce((sum, poly) => sum+areaTicks(poly), 0);
    assert.ok(Math.abs(group.area-expectedArea)<1e-6, key + ': triangle area differs');
    if (group.area===0) { assert.equal(group.triangles, 0); empty.push(key); }
    total+=group.area; triangles+=group.triangles;
  }
  assert.deepEqual(empty.sort(), test.empty.slice().sort());
  assert.ok(Math.abs(total-test.area)<1e-6);
  console.log(`${runtime} ${test.name}: 105 groups, ${triangles} triangles, area ${total.toFixed(5)}, open groups ${empty.join(' ')}`);
}

const cases = [];
for (const test of tests) {
  const holes = [test.holes.length, ...test.holes.flatMap(h => [
    [h.height, Number(h.visible), h.polygon.length].join(' '), ...h.polygon.map(pt => pt.join(' '))])].join('\n') + '\n';
  const filenames = [test.name + '.height', test.name + '.holes'];
  writeFileSync(join(runDir, filenames[0]), test.heights);
  writeFileSync(join(runDir, filenames[1]), holes);
  const result = spawnSync(join(native, 'Release', 'kr_holes_probe.exe'), filenames.map(f => join(runDir, f)),{ encoding: 'utf8', timeout:30000 });
  if (result.error) throw result.error;
  verify('Win32', test, result);
  const [heightPath, holePath] = filenames.map(f => '/' + f);
  cases.push({ name: test.name, args: [heightPath, holePath], files: { [heightPath]: [...test.heights], [holePath]: [...Buffer.from(holes)] } });
}
for await (const { testCase, result } of runWasmProbe(wasm, 'kr_holes_probe', cases)) {
  verify('Chromium', tests.find(test => test.name === testCase.name), result);
}
