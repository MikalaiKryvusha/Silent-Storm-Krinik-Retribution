// Functional browser run of the generated MVP, with observable input and screenshot evidence.
// [TESTED: 2026-12-05 · native and headed WebGPU input · testcases/reports/2026-12-05_browser_input.md]
import { createReadStream, existsSync, statSync } from 'node:fs';
import { createServer } from 'node:http';
import { extname, join, resolve } from 'node:path';
import { createRequire } from 'node:module';
import assert from 'node:assert/strict';
import { tools } from '../tools/toolchain.mjs';

const require = createRequire(import.meta.url);
const { chromium } = require(tools.playwright);
const root = resolve(import.meta.dirname, '..');
const dist = join(root, 'build', 'web');
const screenshot = join(root, 'testcases', 'reports', '2026-12-05_browser_input.png');
const mime = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm' };

for (const file of ['index.html', 'kr.js', 'kr.wasm']) {
  if (!existsSync(join(dist, file))) throw new Error(`missing web artifact: ${file}`);
}

const server = createServer((request, response) => {
  const pathname = new URL(request.url, 'http://localhost').pathname;
  const relative = pathname === '/' ? 'index.html' : decodeURIComponent(pathname.slice(1));
  const file = resolve(dist, relative);
  if (!file.startsWith(`${dist}${require('node:path').sep}`) || !existsSync(file) || !statSync(file).isFile()) {
    response.writeHead(404).end('not found');
    return;
  }
  response.writeHead(200, { 'Content-Type': mime[extname(file)] || 'application/octet-stream' });
  createReadStream(file).pipe(response);
});
await new Promise((resolveListen) => server.listen(0, '127.0.0.1', resolveListen));
const { port } = server.address();

let browser;
const consoleLines = [];
try {
  browser = await chromium.launch({
    headless: process.env.KR_BROWSER_HEADED !== '1',
    args: ['--enable-unsafe-webgpu', '--ignore-gpu-blocklist'],
  });
  const context = await browser.newContext({ viewport: { width: 800, height: 600 }, hasTouch: true });
  const page = await context.newPage();
  page.on('console', (message) => consoleLines.push(`${message.type()}: ${message.text()}`));
  page.on('pageerror', (error) => consoleLines.push(`pageerror: ${error.message}`));
  await page.goto(`http://127.0.0.1:${port}/`, { waitUntil: 'load' });
  await page.waitForFunction(() => document.querySelector('#status')?.dataset.state !== 'loading', null, { timeout: 60000 });
  const initialState = await page.locator('#status').getAttribute('data-state');
  const statusText = await page.locator('#status').textContent();
  console.log(`initial WebGPU state: ${initialState} — ${statusText}`);
  if (initialState !== 'ready') throw new Error(`WebGPU not ready: ${statusText}`);

  const canvas = page.locator('#canvas');
  const input = () => canvas.evaluate((element) => ({ ...element.dataset }));
  const initial = await input();
  assert.equal(initial.wheelCount, '0');
  assert.equal(initial.pinchCount, '0');
  assert.equal(initial.pinchFactor, '1');
  assert.equal(initial.pointerCount, '0');
  console.log('K1 pass: no wheel, pinch or pointer input; factor 1');
  await page.waitForFunction(() => {
    const canvas = document.querySelector('#canvas');
    return canvas.width === 800 && canvas.height === 600;
  });
  // Sample the rendered canvas away from the HUD before and after the clear color changes.
  const sampleFrame = () => canvas.evaluate(surface => new Promise(resolve => {
    requestAnimationFrame(() => {
      const sample = new OffscreenCanvas(1, 1).getContext('2d');
      sample.drawImage(surface, 350, 400, 1, 1, 0, 0, 1, 1);
      resolve(Array.from(sample.getImageData(0, 0, 1, 1).data));
    });
  }));
  const firstFrame = await sampleFrame();
  await page.mouse.move(400, 300);
  await canvas.dispatchEvent('wheel', { deltaY: 120, deltaMode: 0 });
  const wheel = await input();
  assert.equal(wheel.wheelCount, '1');
  assert.equal(wheel.wheelDeltaY, '120');
  assert.equal(wheel.wheelDeltaMode, '0');
  console.log('C2 pass: wheel count 1, deltaY 120, mode 0');
  // Chromium can scale native wheel input on Windows. Compare with the delivered DOM event.
  await canvas.evaluate(element => element.addEventListener('wheel', event => {
    window.deliveredWheel = { deltaY: event.deltaY, mode: event.deltaMode };
  }, { once: true }));
  await page.mouse.wheel(0, -120);
  await page.waitForFunction(() => window.deliveredWheel);
  const delivered = await page.evaluate(() => window.deliveredWheel);
  const nativeWheel = await input();
  assert.equal(nativeWheel.wheelCount, '2');
  assert.equal(Number(nativeWheel.wheelDeltaY), delivered.deltaY);
  assert.equal(Number(nativeWheel.wheelDeltaMode), delivered.mode);
  assert.ok(delivered.deltaY < 0);
  console.log(`Platform wheel: deltaY ${delivered.deltaY}, mode ${delivered.mode}`);
  await page.mouse.click(400, 300);
  await page.waitForFunction(() => Number(document.querySelector('#canvas')?.dataset.pointerCount) > 0);
  const pointerFrame = await sampleFrame();
  assert.ok(pointerFrame[0] > firstFrame[0] && pointerFrame[1] > firstFrame[1],
    `expected pointer to increase red and green: ${firstFrame} to ${pointerFrame}`);
  console.log(`Rendered pixel RGBA: ${firstFrame} to ${pointerFrame}`);

  const cdp = await context.newCDPSession(page);
  const touch = (type, distance) => cdp.send('Input.dispatchTouchEvent', {
    type,
    touchPoints: distance === undefined ? [] : [
      { x: 150, y: 150, id: 1 },
      { x: 150 + distance, y: 150, id: 2 },
    ],
  });
  async function checkPinch(count, factor) {
    const actual = await input();
    assert.equal(Number(actual.pinchCount), count);
    assert.ok(Math.abs(Number(actual.pinchFactor) - factor) <= 0.02,
      `expected pinch ${factor}, received ${actual.pinchFactor}`);
  }
  await touch('touchStart', 100);
  await touch('touchMove', 140);
  await checkPinch(1, 1.4);
  console.log('C3 pass: 100 to 140 px');
  await touch('touchEnd');
  await touch('touchStart', 100);
  await checkPinch(1, 1.4);
  await touch('touchMove', 70);
  await checkPinch(2, 0.7);
  console.log('C4 pass: 100 to 70 px');
  await touch('touchCancel');
  await touch('touchStart', 60);
  await checkPinch(2, 0.7);
  await touch('touchMove', 120);
  await checkPinch(3, 2);
  await touch('touchMove', 90);
  await checkPinch(4, 0.75);
  await touch('touchEnd');
  console.log('C6 pass: end, cancel, restart and consecutive moves');

  await page.setViewportSize({ width: 390, height: 844 });
  await page.waitForFunction(() => {
    const canvas = document.querySelector('#canvas');
    return canvas.width === 390 && canvas.height === 844;
  });
  const beforeTap = Number((await input()).pointerCount);
  await page.touchscreen.tap(195, 422);
  const count = Number(await canvas.getAttribute('data-pointer-count'));
  assert.ok(count > beforeTap);
  await checkPinch(4, 0.75);
  console.log(`C5 pass: 800×600 to 390×844, tap advanced pointer count ${beforeTap} to ${count}`);
  await page.screenshot({ path: screenshot });
  assert.deepEqual(consoleLines.filter(line => /^(?:error|pageerror):|\[KR\] WebGPU error/.test(line)), []);
  console.log('C1 pass: WebGPU ready, rendered frame changed, no browser or WebGPU errors');
  console.log(`screenshot: ${screenshot}`);
} finally {
  console.log('console:\n' + consoleLines.join('\n'));
  if (browser) await browser.close();
  await new Promise((resolveClose) => server.close(resolveClose));
}
