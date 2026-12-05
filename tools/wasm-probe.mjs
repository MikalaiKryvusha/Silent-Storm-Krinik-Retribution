// Exercise a modular Emscripten program with fresh filesystem and process output per case.
// [TESTED: 2026-12-06 · FileIO and Lua Chromium cases read their WASM binaries · testcases/reports/2026-12-06_port_wasm.md]
import assert from 'node:assert/strict';
import { createRequire } from 'node:module';
import { join } from 'node:path';
import { tools } from './toolchain.mjs';

const origin = 'http://127.0.0.1:49153';
const require = createRequire(import.meta.url);

export async function* runWasmProbe(build, target, cases) {
  const { chromium } = require(tools.playwright);
  const wasmPath = `/${target}.wasm`;
  const artifacts = { [`/${target}.mjs`]: 'text/javascript', [wasmPath]: 'application/wasm' };
  const browser = await chromium.launch({ headless: true });
  try {
    for (const testCase of cases) {
      const page = await browser.newPage();
      const errors = [];
      let wasmServed = false;
      page.on('pageerror', error => errors.push(error.message));
      try {
        // Fulfill only the generated program and its WASM. The fixture enters Emscripten's FS.
        await page.route(`${origin}/**`, async route => {
          const path = new URL(route.request().url()).pathname;
          if (path === '/') {
            await route.fulfill({ contentType: 'text/html', body: '<!doctype html><meta charset="utf-8">' });
          } else if (Object.hasOwn(artifacts, path)) {
            await route.fulfill({ path: join(build, path), contentType: artifacts[path] });
            if (path === wasmPath) wasmServed = true;
          } else {
            await route.abort();
          }
        });
        await page.goto(origin);
        await page.evaluate(({ target, args, files }) => {
          async function run() {
            const { default: instantiate } = await import(`/${target}.mjs`);
            const stdout = [];
            const stderr = [];
            const program = await instantiate({ print: line => stdout.push(line), printErr: line => stderr.push(line) });
            for (const [path, bytes] of Object.entries(files)) program.FS.writeFile(path, Uint8Array.from(bytes));
            const status = await program.callMain(args);
            globalThis.probeResult = { status, stdout: stdout.join('\n'), stderr: stderr.join('\n') };
          }
          void run().catch(error => { globalThis.probeResult = { error: String(error) }; });
        }, { target, args: testCase.args, files: testCase.files ?? {} });
        await page.waitForFunction(() => globalThis.probeResult, null, { timeout: 30_000 });
        const result = await page.evaluate(() => globalThis.probeResult);
        assert.deepEqual(errors, [], testCase.name);
        assert.equal(result.error, undefined, testCase.name);
        assert.ok(wasmServed, `WASM binary was not served for ${testCase.name}`);
        yield { testCase, result };
      } finally {
        await page.close();
      }
    }
  } finally {
    await browser.close();
  }
}
