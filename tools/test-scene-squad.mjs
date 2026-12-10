// Exercise the squad manifest reader in Win32 and in browser WASM with authored records.
import assert from 'node:assert/strict';
import { execFileSync, spawnSync } from 'node:child_process';
import { mkdirSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';

const root = resolve(import.meta.dirname, '..');
const output = join(root, 'build', 'squad-probe');
const native = join(output, 'native');
const browser = join(output, 'browser');
const source = join(root, 'port', 'scene-squad');
const nativeTarget = 'kr_squad_probe';

function cmake(args, env = process.env) {
  execFileSync(tools.cmake, args, { cwd: root, env, stdio: 'inherit' });
}

cmake(['-S', source, '-B', native, '-G', 'Visual Studio 17 2022', '-A', 'Win32']);
cmake(['--build', native, '--config', 'Release']);
const em = emscriptenEnv();
cmake(['-S', source, '-B', browser, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
  '-DCMAKE_TOOLCHAIN_FILE=' + tools.emToolchainFile, '-DCMAKE_MAKE_PROGRAM=' + tools.ninja], em);
cmake(['--build', browser], em);

const first = 'Rocco 53 1 1 2 3 4 0.5 2 3 4 -0.5 1\n/Geometries/10 11 0';
const second = 'Klaus 14 2 0 5 6 7 0.25 -2 5 8 0.5 1\n/Klaus/fixture.geom 12 1';
const firstOutput = '1 Rocco 53 1 2 3 4 0.5 2 3 4 -0.5 1\n/Geometries/10 11 0';
const secondOutput = '2 Klaus 14 0 5 6 7 0.25 -2 5 8 0.5 1\n/Klaus/fixture.geom 12 1';
const cases = [
  { name: 'empty', input: '0\n', expected: '0' },
  { name: 'one-present', input: `1\n${second}\n`, expected: `1\n${secondOutput}` },
  { name: 'two-present', input: `2\n${first}\n${second}\n`, expected: `2\n${firstOutput}\n${secondOutput}` },
  { name: 'duplicate-slot', input: `2\n${first}\n${first}\n` },
  { name: 'invalid-progress', input: `1\n${first.replace('4 0.5', '4 1.5')}\n` },
  { name: 'parent-path', input: `1\n${second.replace('/Klaus/fixture.geom', '/Klaus/../fixture.geom')}\n` },
  { name: 'truncated-part', input: `1\n${first.split('\n')[0]}\n` },
  { name: 'trailing-data', input: '0\nextra' },
];

function verify(runtime, fixture, result) {
  assert.equal(result.status, fixture.expected === undefined ? 3 : 0, fixture.name);
  assert.equal(result.stderr.trim(), '', fixture.name);
  assert.equal(result.stdout.trim().replaceAll('\r\n', '\n'), fixture.expected ?? '', fixture.name);
  console.log(`${runtime} ${fixture.name}: pass`);
}

mkdirSync(output, { recursive: true });
for (const fixture of cases) {
  const file = join(output, fixture.name + '.txt');
  writeFileSync(file, fixture.input);
  const result = spawnSync(join(native, 'Release', nativeTarget + '.exe'), [file], { encoding: 'utf8' });
  if (result.error) throw result.error;
  verify('Win32', fixture, result);
}
const wasmCases = cases.map(fixture => ({
  ...fixture, args: ['/squad.txt'], files: { '/squad.txt': [...Buffer.from(fixture.input)] },
}));
for await (const { testCase, result } of runWasmProbe(browser, nativeTarget, wasmCases)) {
  verify('Chromium WASM', testCase, result);
}
