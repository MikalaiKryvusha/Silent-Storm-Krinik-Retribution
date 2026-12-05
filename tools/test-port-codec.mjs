// Compare the pinned upstream codec in Win32 and Chromium.
// [TESTED: 2026-12-06 · native and WASM CRC match · testcases/reports/2026-12-06_port_codec.md]
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { mkdirSync, readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { basename, join, resolve } from 'node:path';
import { crc32 } from 'node:zlib';
import { emscriptenEnv, tools } from './toolchain.mjs';

const root = resolve(import.meta.dirname, '..');
const upstream = join(root, 'Silent-Storm-Reconstruction');
const revision = '37357c5bdd414737d0b6f7825fb3d09d4e32a42b';
const sourcePath = 'third_party/zlib';
const probe = join(root, 'port', 'codec-probe');
const work = join(root, 'build', 'port-codec-probe');

function run(file, args, options = {}) {
  return execFileSync(file, args, { cwd: root, encoding: 'utf8', ...options });
}

assert.equal(run('git', ['-C', upstream, 'rev-parse', 'HEAD']).trim(), revision);
assert.equal(run('git', ['-C', upstream, 'status', '--porcelain', '--', sourcePath]).trim(), '',
  'The pinned codec source must match its checkout');

const source = join(upstream, sourcePath);
const excluded = new Set(['gzio.c', 'minigzip.c']);
const names = readdirSync(source).filter(name => /\.[ch]$/.test(name) && !excluded.has(name)).sort();
assert.ok(names.length > 0);

const wasmRules = [
  { from: 'extern __declspec(dllexport)', to: 'extern' },
  { from: 'extern __declspec(dllimport)', to: 'extern' },
  { from: '#  define ZEXPORTVA __cdecl', to: '#  define ZEXPORTVA' },
];

function stage(directory, target) {
  mkdirSync(directory, { recursive: true });
  return names.map(name => {
    let bytes = readFileSync(join(source, name));
    const rules = [];
    if (name === 'zconf.h' && target === 'wasm') {
      let header = bytes.toString('utf8');
      for (const { from, to } of wasmRules) {
        assert.equal(header.split(from).length, 2, `WASM codec rule must match once: ${from}`);
        header = header.replace(from, to);
      }
      bytes = Buffer.from(header);
      rules.push('wasm-static-linkage');
    }
    writeFileSync(join(directory, name), bytes);
    return { name, rules, sha256: createHash('sha256').update(readFileSync(join(directory, name))).digest('hex') };
  });
}

const nativeStage = join(work, 'native-source');
const wasmStage = join(work, 'wasm-source');
const nativeFiles = stage(nativeStage, 'native');
const wasmFiles = stage(wasmStage, 'wasm');
assert.deepEqual(stage(join(work, 'native-repeat'), 'native'), nativeFiles);
assert.deepEqual(stage(join(work, 'wasm-repeat'), 'wasm'), wasmFiles);
writeFileSync(join(work, 'sources.json'), JSON.stringify({
  origin: run('git', ['-C', upstream, 'remote', 'get-url', 'origin']).trim(), revision, sourcePath,
  excluded: [...excluded], nativeFiles, wasmFiles,
}, null, 2) + '\n');

const nativeBuild = join(work, 'native');
const wasmBuild = join(work, 'wasm');
const config = (staged) => ['-S', probe, `-DKR_CODEC_SOURCE:PATH=${staged.replaceAll('\\', '/')}`];
const wasmOptions = { env: emscriptenEnv(), stdio: 'inherit' };
run(tools.cmake, [...config(nativeStage), '-B', nativeBuild, '-G', 'Visual Studio 17 2022', '-A', 'Win32'], { stdio: 'inherit' });
run(tools.cmake, ['--build', nativeBuild, '--config', 'Release'], { stdio: 'inherit' });
run(tools.cmake, [...config(wasmStage), '-B', wasmBuild, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
  `-DCMAKE_TOOLCHAIN_FILE=${tools.emToolchainFile}`, `-DCMAKE_MAKE_PROGRAM=${tools.ninja}`], wasmOptions);
run(tools.cmake, ['--build', wasmBuild], wasmOptions);

const native = run(join(nativeBuild, 'Release', 'kr_codec_probe.exe'), []).trim();
const crc = crc32(Buffer.from('KRINIK-PORT-PROBE-V1')).toString(16).padStart(8, '0');
assert.match(native, new RegExp(`^upstream zlib .+: bytes=20 crc32=${crc}$`));

const require = createRequire(import.meta.url);
const { chromium } = require(tools.playwright);
const browser = await chromium.launch({ headless: true });
try {
  const page = await browser.newPage();
  const errors = [];
  page.on('pageerror', error => errors.push(error.message));
  const origin = 'http://127.0.0.1:49153';
  const artifactTypes = { 'kr_codec_probe.js': 'text/javascript', 'kr_codec_probe.wasm': 'application/wasm' };
  await page.route(`${origin}/**`, async (route) => {
    const path = new URL(route.request().url()).pathname;
    if (path === '/') {
      await route.fulfill({ contentType: 'text/html', body: `<!doctype html><meta charset="utf-8">
        <pre id="result"></pre><script>
          var Module = { print: (line) => document.querySelector('#result').textContent = line };
        </script><script src="kr_codec_probe.js"></script>` });
      return;
    }
    const file = basename(path);
    if (Object.hasOwn(artifactTypes, file)) {
      await route.fulfill({ contentType: artifactTypes[file], path: join(wasmBuild, file) });
    } else {
      await route.abort();
    }
  });
  await page.goto(origin);
  await page.waitForFunction(() => document.querySelector('#result').textContent.length > 0);
  const wasm = await page.locator('#result').textContent();
  assert.deepEqual(errors, []);
  assert.equal(wasm, native);
  console.log(`Pinned ${revision}. Win32 and Chromium agree: ${wasm}`);
} finally {
  await browser.close();
}
