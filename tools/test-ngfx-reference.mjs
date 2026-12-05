// Verify a small authored WebGPU reference for the traced NGfx register operation.
// [TESTED: 2026-12-06 · indexed readback and controls at DPR 1 and 2 · testcases/reports/2026-12-06_ngfx_reference.md]
import assert from 'node:assert/strict';
import { mkdirSync, readFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { platform, release } from 'node:os';
import { join, resolve } from 'node:path';
import { tools } from './toolchain.mjs';

const root = resolve(import.meta.dirname, '..');
const artifacts = join(root, 'build', 'ngfx-reference');
const moduleSource = readFileSync(join(root, 'port', 'ngfx-reference', 'fixture.mjs'));
const require = createRequire(import.meta.url);
const { chromium } = require(tools.playwright);
const origin = 'http://127.0.0.1:49153';

mkdirSync(artifacts, { recursive: true });
const browser = await chromium.launch({ headless: false });
try {
  for (const dpr of [1, 2]) {
    const page = await browser.newPage({ viewport: { width: 320, height: 240 }, deviceScaleFactor: dpr });
    const pageErrors = [];
    page.on('pageerror', error => pageErrors.push(error.message));
    try {
      await page.route(`${origin}/**`, async route => {
        const path = new URL(route.request().url()).pathname;
        if (path === '/') {
          await route.fulfill({ contentType: 'text/html', body: '<!doctype html><meta charset="utf-8"><canvas></canvas>' });
        } else if (path === '/fixture.mjs') {
          await route.fulfill({ contentType: 'text/javascript', body: moduleSource });
        } else {
          await route.abort();
        }
      });
      await page.goto(origin);

      const run = name => page.evaluate(async name => {
        const { runReference } = await import('/fixture.mjs');
        return runReference(name);
      }, name);
      const draw = await run('draw');
      assert.equal(draw.error, undefined);
      assert.ok(Math.abs(draw.dpr - dpr) < 0.000001, `Expected DPR ${dpr}, observed ${draw.dpr}`);
      assert.equal(draw.target, 'bgra8unorm');
      assert.deepEqual(draw.geometry, { reserved: 512, vertices: 4, vertexBytes: 144, indices: 6, indexBytes: 24, draws: 1 });
      assert.equal(draw.samples, 64);
      assert.deepEqual(draw.colors, [[64, 90, 28, 255]]);
      await page.locator('canvas').screenshot({ path: join(artifacts, `draw-dpr-${dpr}.png`) });

      const omitted = await run('omit-draw');
      assert.equal(omitted.error, undefined);
      assert.equal(omitted.geometry.draws, 0);
      assert.equal(omitted.samples, 64);
      assert.deepEqual(omitted.colors, [[160, 150, 84, 255]]);

      const missing = await run('omit-index');
      assert.equal(missing.error?.type, 'GPUValidationError');
      assert.match(missing.error?.message, /index buffer/i);
      assert.deepEqual(pageErrors, []);
      console.log(JSON.stringify({ os: `${platform()} ${release()}`, dpr, browser: browser.version(), draw,
        omitted: omitted.colors, missing: missing.error.type }));
    } finally {
      await page.close();
    }
  }
} finally {
  await browser.close();
}
