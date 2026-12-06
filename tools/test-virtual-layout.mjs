// Compare two authored UI coordinate policies with observable geometry and input.
// [TESTED: 2026-12-06 · viewport, live DPR and pointer/tap comparison · testcases/reports/2026-12-06_virtual_layout_comparison.md]
import assert from 'node:assert/strict';
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { join, resolve } from 'node:path';
import { tools } from './toolchain.mjs';

const root = resolve(import.meta.dirname, '..');
const artifacts = join(root, 'build', 'layout-comparison');
const fixture = readFileSync(join(root, 'design', 'layout-comparison', 'index.html'));
const require = createRequire(import.meta.url);
const { chromium } = require(tools.playwright);
const origin = 'http://127.0.0.1:49153';
const cases = [
  { name: '16x9', width: 960, height: 540, dpr: 1 },
  { name: '21x9', width: 1260, height: 540, dpr: 1 },
  { name: 'portrait', width: 390, height: 844, dpr: 1 },
  { name: 'desktop-dpr-125', width: 960, height: 540, dpr: 1.25 },
  { name: 'desktop-dpr-2', width: 960, height: 540, dpr: 2 },
];
const modes = [{ id: 'fixed', label: 'Фиксированная рамка' }, { id: 'responsive', label: 'Адаптивные якоря' }];

function close(actual, expected, tolerance = 0.01) {
  assert.ok(Math.abs(actual - expected) <= tolerance, `Expected ${expected}, observed ${actual}`);
}

function sameBounds(actual, expected) {
  const compare = (a, b) => {
    for (const key of ['x', 'y', 'width', 'height']) close(a[key], b[key], 1);
  };
  compare(actual.stage, expected.stage);
  for (const control of Object.keys(expected.controls)) compare(actual.controls[control], expected.controls[control]);
}

function checkRaster(observed, dpr, scale) {
  assert.deepEqual(observed.raster, [Math.round(observed.stage.width * dpr * scale), Math.round(observed.stage.height * dpr * scale)]);
}

async function observeLiveDpr(page, frames, layouts) {
  const cdp = await page.context().newCDPSession(page);
  const { width, height } = page.viewportSize();
  const readings = [];
  try {
    for (const deviceScaleFactor of [1.25, 2]) {
      await cdp.send('Emulation.setDeviceMetricsOverride', { width, height, deviceScaleFactor, mobile: false });
      const observation = { dpr: deviceScaleFactor, raster: {} };
      for (const [id, frame] of frames) {
        await frame.waitForFunction(expected => {
          const current = window.layoutFixture.read();
          return Math.abs(current.dpr - expected) < 0.000001 &&
            current.raster[0] === Math.round(current.stage.width * current.dpr) &&
            current.raster[1] === Math.round(current.stage.height * current.dpr);
        }, deviceScaleFactor, { timeout: 5000 }).catch(async error => {
          const current = await frame.evaluate(() => window.layoutFixture.read());
          throw new Error(`DPR ${deviceScaleFactor} did not update ${id}: observed ${current.dpr}, raster ${current.raster}`, { cause: error });
        });
        const current = await frame.evaluate(() => window.layoutFixture.read());
        assert.deepEqual(current.viewport, layouts[id].base.viewport);
        sameBounds(current, layouts[id].base);
        observation.raster[id] = current.raster;
      }
      readings.push(observation);
    }
  } finally {
    await cdp.detach();
  }
  return readings;
}

function comparisonBody(testCase) {
  const { width, height } = testCase;
  return `<!doctype html><html lang="ru"><meta charset="utf-8"><style>
    body { margin: 0; color: #e4edf0; background: #10191e; font: 14px system-ui, sans-serif; }
    main { display: flex; padding: 12px; gap: 12px; }
    h2 { font-size: 15px; font-weight: 600; margin: 0 0 8px; }
    iframe { display: block; border: 0; width: ${width}px; height: ${height}px; }
  </style><main>${modes.map(({ id, label }) => `<section><h2>${label}</h2>
    <iframe id="${id}" title="${label}" src="/fixture?mode=${id}"></iframe></section>`).join('')}</main></html>`;
}

mkdirSync(artifacts, { recursive: true });
const browser = await chromium.launch({ headless: true });
try {
  const observations = [];
  for (const testCase of cases) {
    const { name, width, height, dpr } = testCase;
    const page = await browser.newPage({ viewport: { width: width * 2 + 36, height: height + 60 }, deviceScaleFactor: dpr, hasTouch: true });
    const errors = [];
    page.on('pageerror', error => errors.push(error.message));
    try {
      await page.route(`${origin}/**`, async route => {
        const path = new URL(route.request().url()).pathname;
        if (path === '/') await route.fulfill({ contentType: 'text/html', body: comparisonBody(testCase) });
        else if (path === '/fixture') await route.fulfill({ contentType: 'text/html', body: fixture });
        else await route.abort();
      });
      await page.goto(origin);
      const layouts = {};
      const frames = new Map();
      for (const { id } of modes) {
        const iframe = page.locator(`iframe#${id}`);
        const handle = await iframe.elementHandle();
        const frame = await handle.contentFrame();
        frames.set(id, frame);
        await frame.waitForFunction(() => window.layoutFixture);
        const base = await frame.evaluate(() => window.layoutFixture.read());
        assert.deepEqual(base.viewport, [width, height]);
        close(base.dpr, dpr, 0.000001);
        const scale = id === 'fixed' ? Math.min(width / 960, height / 540) : 1;
        close(base.stage.width, id === 'fixed' ? 960 * scale : width);
        close(base.stage.height, id === 'fixed' ? 540 * scale : height);
        for (const control of Object.values(base.controls)) close(control.height, 48 * scale);
        assert.equal(base.clipped, false);
        assert.deepEqual(base.overlaps, []);
        checkRaster(base, base.dpr, 1);
        if (dpr !== 1) sameBounds(base, observations.find(item => item.name === '16x9').layouts[id].base);

        const reduced = await frame.evaluate(() => window.layoutFixture.setRasterScale(0.75));
        sameBounds(reduced, base);
        checkRaster(reduced, base.dpr, 0.75);
        assert.notDeepEqual(reduced.raster, base.raster);
        await frame.evaluate(() => window.layoutFixture.setRasterScale(1));

        for (const name of ['open', 'focus', 'confirm']) {
          const control = frame.locator(`#${name}`);
          await control.click();
          await control.tap();
        }
        const activated = await frame.evaluate(() => window.layoutFixture.read());
        assert.deepEqual(activated.actions, ['open', 'open', 'focus', 'focus', 'confirm', 'confirm']);
        assert.equal(activated.clipped, false);
        assert.deepEqual(activated.overlaps, []);
        const confirm = await frame.locator('#confirm').boundingBox();
        const centerY = confirm.y + confirm.height / 2;
        await page.mouse.click(confirm.x + 1, centerY);
        await page.touchscreen.tap(confirm.x + 1, centerY);
        const inside = await frame.evaluate(() => window.layoutFixture.read());
        assert.deepEqual(inside.actions, [...activated.actions, 'confirm', 'confirm']);
        await page.mouse.click(confirm.x - 1, centerY);
        const edgeMouse = await frame.evaluate(() => window.layoutFixture.read());
        assert.deepEqual(edgeMouse.actions, inside.actions);
        await page.touchscreen.tap(confirm.x - 1, centerY);
        const edgeTouch = await frame.evaluate(() => window.layoutFixture.read());
        const nearEdgeTouch = edgeTouch.actions.slice(inside.actions.length);
        assert.ok(nearEdgeTouch.length <= 1 && nearEdgeTouch.every(action => action === 'confirm'));
        const bounds = await iframe.boundingBox();
        await page.mouse.click(bounds.x + width / 2, bounds.y + height / 2);
        await page.touchscreen.tap(bounds.x + width / 2, bounds.y + height / 2);
        const outside = await frame.evaluate(() => window.layoutFixture.read());
        assert.deepEqual(outside.actions, edgeTouch.actions);
        await frame.evaluate(() => window.layoutFixture.resetActions());
        layouts[id] = { base, reducedRaster: reduced.raster, actions: outside.actions, nearEdgeTouch: nearEdgeTouch.length > 0 };
      }

      if (dpr === 1) await page.locator('main').screenshot({ path: join(artifacts, `${name}.png`) });
      const { fixed, responsive } = layouts;
      const liveDpr = name === '16x9' ? await observeLiveDpr(page, frames, layouts) : [];
      assert.deepEqual(errors, []);
      observations.push({ ...testCase, layouts, liveDpr });
      if (liveDpr.length) console.log(`DPR changed in place: ${JSON.stringify(liveDpr)}`);
      console.log(`${name} ${width}x${height} DPR ${dpr}: confirm ${fixed.base.controls.confirm.height}/${responsive.base.controls.confirm.height} CSS px, raster ${fixed.base.raster}/${responsive.base.raster}, pointer and touch verified`);
    } finally {
      await page.close();
    }
  }
  writeFileSync(join(artifacts, 'observations.json'), JSON.stringify(observations, null, 2) + '\n');
} finally {
  await browser.close();
}
