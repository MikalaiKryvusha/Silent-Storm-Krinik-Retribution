// Functional browser run of the generated MVP, with observable input and screenshot evidence.
// [TESTED: 2026-12-06 · headed WebGPU input and movement at DPR 1 and 2 · testcases/reports/2026-12-06_tactical_movement.md]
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
try {
  browser = await chromium.launch({
    headless: process.env.KR_BROWSER_HEADED !== '1',
    args: ['--enable-unsafe-webgpu', '--ignore-gpu-blocklist'],
  });
  const standard = await checkInput(browser, 1);
  const dense = await checkInput(browser, 2);
  // @guard browser-input-coordinate-space
  // THREAT: Backing pixel dimensions can distort CSS-relative input in HiDPI browsers.
  // PROVED-AGAINST: Unchanged 899821f product code, with C7 failing for both mouse and touch pixels.
  // GAP: Fractional DPR and physical touch devices are outside the emulated contexts.
  // ON-REAL-PATH: npm run test:browser on the generated WASM page at DPR 1 and 2.
  assert.deepEqual(dense, standard, 'C7: mouse and touch pixels must match at DPR 1 and DPR 2');
  console.log('C7 pass: mouse and touch render the same response at DPR 1 and 2');
} finally {
  if (browser) await browser.close();
  await new Promise((resolveClose) => server.close(resolveClose));
}

async function checkInput(browser, deviceScaleFactor) {
  const context = await browser.newContext({ hasTouch: true, deviceScaleFactor, viewport: { width: 800, height: 600 } });
  const screenshot = join(root, 'build', `browser-input-dpr-${deviceScaleFactor}.png`);
  const consoleLines = [];
  try {
    console.log(`DPR ${deviceScaleFactor}`);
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
    async function checkViewport(width, height) {
      const backing = [width * deviceScaleFactor, height * deviceScaleFactor];
      await page.waitForFunction(([width, height]) => {
        const canvas = document.querySelector('#canvas');
        return canvas.width === width && canvas.height === height;
      }, backing);
      const dimensions = await canvas.evaluate(element => ({
        css: [element.clientWidth, element.clientHeight],
        backing: [element.width, element.height],
        dpr: window.devicePixelRatio,
      }));
      console.log('Canvas dimensions:', dimensions);
      assert.deepEqual(dimensions.css, [width, height]);
      assert.deepEqual(dimensions.backing, backing);
      // Headed Chromium can report the emulated DPR with a small floating-point error.
      assert.ok(Math.abs(dimensions.dpr - deviceScaleFactor) < 1e-6, `unexpected DPR ${dimensions.dpr}`);
    }
    await checkViewport(800, 600);
    // Sample the rendered canvas away from the HUD before and after the clear color changes.
    const sampleFrame = (x = 32, y) => canvas.evaluate((surface, [x, y]) => new Promise(resolve => {
      requestAnimationFrame(() => {
        const sample = new OffscreenCanvas(1, 1).getContext('2d');
        sample.drawImage(surface, x, y ?? surface.height - 32, 1, 1, 0, 0, 1, 1);
        resolve(Array.from(sample.getImageData(0, 0, 1, 1).data));
      });
    }), [x, y]);
    const firstFrame = await sampleFrame();
    const gridPixel = (x, y) => sampleFrame(x * deviceScaleFactor, y * deviceScaleFactor);
    const mouseCell = await gridPixel(212, 187);
    const adjacentCell = await gridPixel(287, 187);
    assert.notDeepEqual(mouseCell, adjacentCell, 'C8: the WebGPU frame must show distinct adjacent cells');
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
    await page.mouse.click(212, 187);
    const mouseHighlight = await gridPixel(212, 187);
    assert.notDeepEqual(mouseHighlight, mouseCell, 'C8: click must highlight the pressed cell');
    assert.deepEqual(await gridPixel(287, 187), adjacentCell, 'C8: click must preserve the neighboring cell');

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
    await checkViewport(390, 844);
    const beforeTap = Number((await input()).pointerCount);
    await page.touchscreen.tap(195, 422);
    const count = Number(await canvas.getAttribute('data-pointer-count'));
    assert.ok(count > beforeTap);
    await checkPinch(4, 0.75);
    const touchFrame = await sampleFrame();
    assert.deepEqual(touchFrame, pointerFrame, 'center touch after resize must match center mouse');
    console.log(`C5 pass: 800×600 to 390×844, tap advanced pointer count ${beforeTap} to ${count}`);
    const touchCell = await gridPixel(286, 477);
    await page.touchscreen.tap(286, 477);
    const touchHighlight = await gridPixel(286, 477);
    assert.notDeepEqual(touchHighlight, touchCell, 'C8: tap must highlight the pressed cell after resize');
    assert.deepEqual(touchHighlight, mouseHighlight, 'C8: mouse and touch must use the same highlight');
    await page.screenshot({ path: screenshot });
    await page.touchscreen.tap(20, 430);
    assert.deepEqual(await gridPixel(286, 477), touchCell, 'C8: tap outside must clear selection');
    console.log(`C8 pass: mouse ${mouseCell} → ${mouseHighlight}, touch ${touchCell} → ${touchHighlight}, outside tap cleared`);

    const expectAp = async (count) => {
      assert.match(await page.locator('#status').textContent(), new RegExp(`\\bAP ${count}\\b`),
        `C9: the HUD must show AP ${count}`);
    };
    await page.setViewportSize({ width: 800, height: 600 });
    await checkViewport(800, 600);
    await expectAp(3);
    // @guard touch-release-after-viewport-change
    // THREAT: A held CSS point is reprojected to a different cell if the viewport shrinks.
    // PROVED-AGAINST: Unfixed movement build, where C9 showed AP 2 after releasing the held touch.
    // GAP: The gesture is emulated in Chromium. Physical orientation changes need device coverage.
    // ON-REAL-PATH: Headed npm run test:browser at DPR 1 and 2.
    await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [{ x: 213, y: 404, id: 1 }] });
    await page.setViewportSize({ width: 390, height: 844 });
    await checkViewport(390, 844);
    await touch('touchEnd');
    await expectAp(3);
    await page.setViewportSize({ width: 800, height: 600 });
    await checkViewport(800, 600);
    const unitPixel = await gridPixel(362, 262);
    const firstDestination = await gridPixel(437, 262);
    const distantSameParity = await gridPixel(512, 337);
    assert.notDeepEqual(unitPixel, firstDestination, 'C9: the unit has a distinct marker');
    assert.notDeepEqual(firstDestination, distantSameParity, 'C9: a reachable cell is tinted');
    await page.mouse.click(437, 262);
    await expectAp(2);
    assert.deepEqual(await gridPixel(437, 262), unitPixel, 'C9: the unit moved to the clicked cell');
    assert.notDeepEqual(await gridPixel(362, 262), unitPixel, 'C9: the unit left its original cell');
    await page.mouse.click(587, 262);
    await expectAp(2);
    assert.deepEqual(await gridPixel(437, 262), unitPixel, 'C9: a distant click cannot move the unit');

    await page.setViewportSize({ width: 390, height: 844 });
    await checkViewport(390, 844);
    const firstContact = { x: 213, y: 440, id: 1 };
    const secondContact = { x: 300, y: 530, id: 2 };
    await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [firstContact] });
    await expectAp(2);
    await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [firstContact, secondContact] });
    await touch('touchEnd');
    await expectAp(2);
    assert.deepEqual(await gridPixel(213, 404), unitPixel, 'C9: adding a second contact cancels movement');

    await page.touchscreen.tap(213, 440);
    await expectAp(1);
    assert.deepEqual(await gridPixel(213, 440), unitPixel, 'C9: the unit moved to the first tapped cell');
    await page.touchscreen.tap(250, 440);
    await expectAp(0);
    assert.deepEqual(await gridPixel(250, 440), unitPixel, 'C9: the last action point allows a step');
    assert.deepEqual(await gridPixel(250, 477), await gridPixel(250, 331),
      'C9: an adjacent cell at zero AP uses the same base color as a distant cell of the same parity');
    await page.touchscreen.tap(250, 477);
    await expectAp(0);
    assert.deepEqual(await gridPixel(250, 440), unitPixel, 'C9: the unit remains in place at zero AP');
    await page.screenshot({ path: join(root, 'build', `browser-movement-dpr-${deviceScaleFactor}.png`) });
    console.log('C9 pass: AP 3 → 2 → 1 → 0. Distant press, staggered touch, and resize during touch preserved position');

    assert.deepEqual(consoleLines.filter(line => /^(?:error|pageerror):|\[KR\] WebGPU error/.test(line)), []);
    console.log('C1 pass: WebGPU ready, rendered frame changed, no browser or WebGPU errors');
    console.log(`screenshot: ${screenshot}`);
    return { mouse: pointerFrame, touch: touchFrame };
  } finally {
    console.log('console:\n' + consoleLines.join('\n'));
    await context.close();
  }
}
