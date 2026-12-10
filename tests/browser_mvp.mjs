// Functional browser run of the generated MVP, with observable input and screenshot evidence.
// [TESTED: 2026-12-06 · capability controls and headed input at DPR 1, 1.25 and 2 · testcases/reports/2026-12-06_browser_capability.md]
import { createReadStream, existsSync, statSync } from 'node:fs';
import { createServer } from 'node:http';
import { extname, join, resolve } from 'node:path';
import { createRequire } from 'node:module';
import { createHash } from 'node:crypto';
import assert from 'node:assert/strict';
import { tools } from '../tools/toolchain.mjs';

const require = createRequire(import.meta.url);
const { chromium } = require(tools.playwright);
const root = resolve(import.meta.dirname, '..');
const material = process.argv[2] === '--material';
const squadView = process.argv[2] === '--squad';
const actorView = process.argv[2] === '--entrance' || squadView;
const cadence = process.argv[2] === '--cadence';
const hud = process.argv[2] === '--hud';
const nativeHud = process.argv[2] === '--native-hud';
const introTerrain = process.argv[2] === '--intro';
const terrainView = actorView || cadence || hud || nativeHud || introTerrain || process.argv[2] === '--terrain';
assert.ok(process.argv.length === 2 || ((material || terrainView) && process.argv.length === 3));
const dist = join(root, 'build', material ? 'web-material' : terrainView ? 'web-terrain' : 'web');
const mime = {
  '.html': 'text/html', '.css': 'text/css', '.js': 'text/javascript', '.wasm': 'application/wasm',
  '.json': 'application/json', '.png': 'image/png',
};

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
const rootUrl = `http://127.0.0.1:${port}/`;
const sceneUrl = terrainView ? `${rootUrl}?scene=entrance` : rootUrl;

let browser;
try {
  browser = await chromium.launch({
    channel: 'chromium',
    headless: process.env.KR_BROWSER_HEADED !== '1',
    args: ['--enable-unsafe-webgpu', '--ignore-gpu-blocklist'],
  });
  await checkGraphicsUnavailable(browser, 'missing-api', 'WebGPU API is unavailable');
  await checkGraphicsUnavailable(browser, 'missing-adapter', 'No WebGPU adapter is available');
  if (terrainView) {
    await checkEngineMainMenu(browser);
    await checkStartupConfigFailure(browser);
    await checkStartupConfigExec(browser);
  }
  if (introTerrain) {
    await checkIntroTerrains(browser);
    await checkDeveloperPanel(browser);
  } else if (material) {
    await checkMaterial(browser);
  } else if (cadence) {
    await checkRenderCadence(browser);
  } else if (hud) {
    await checkHud(browser);
  } else if (nativeHud) {
    await checkNativeHud(browser);
  } else if (terrainView) {
    await checkTerrain(browser);
  } else {
    const standard = await checkInput(browser, 1);
    // @guard browser-input-coordinate-space
    // THREAT: Backing pixel dimensions can distort CSS-relative input in HiDPI browsers.
    // PROVED-AGAINST: A DPR-scaled core viewport in the angled scene (C7 fails on the DPR 2 CSS dimensions).
    // GAP: Physical touch devices are outside the emulated contexts.
    // ON-REAL-PATH: npm run test:browser on the generated WASM page at DPR 1, 1.25 and 2.
    for (const dpr of [1.25, 2]) {
      assert.deepEqual(await checkInput(browser, dpr), standard, `C7: normalized core input must match at DPR 1 and ${dpr}`);
    }
    console.log('C7 pass: mouse and touch reached the same normalized CSS position at DPR 1, 1.25 and 2');
  }
} finally {
  if (browser) await browser.close();
  await new Promise((resolveClose) => server.close(resolveClose));
}

async function checkNativeHud(browser) {
  const page = await browser.newPage({ viewport: { width: 1024, height: 768 }, deviceScaleFactor: 1 });
  try {
    const errors = [];
    page.on('pageerror', error => errors.push(error.message));
    await page.goto(sceneUrl);
    await page.locator('#status[data-state=ready]').waitFor({ state: 'attached' });
    const panel = page.locator('#native-combat-panel');
    assert.equal(await panel.count(), 1, 'there is an original-data combat panel');
    await panel.waitFor({ state: 'visible' });
    const frame = panel.locator('[data-texture="1994"] img');
    await frame.evaluate(image => image.decode());
    assert.equal(await frame.evaluate(image => image.naturalWidth), 1024);
    assert.deepEqual(await panel.boundingBox(), { x: 0, y: 596, width: 1024, height: 172 });
    const header = page.locator('#native-mission-top');
    assert.equal(await header.count(), 1, 'there is an original-data mission strip');
    assert.deepEqual(await header.boundingBox(), { x: 0, y: 0, width: 1024, height: 32 });
    assert.equal(await header.locator('[data-texture="2020"] img').evaluate(image => image.naturalWidth), 1024);
    assert.ok(await header.getByRole('button', { name: 'Меню', exact: true }).isDisabled());
    assert.ok(await panel.getByRole('button', { name: 'Конец хода', exact: true }).isDisabled());
    assert.equal(await panel.locator('.native-hud-tab[data-slot="0"] img').count(), 1, 'the selected party tab uses the supplied texture');
    const pointer = await page.locator('#canvas').evaluate(canvas => getComputedStyle(canvas).cursor);
    assert.match(pointer, /\/native-ui\/textures\/5590\.png"\) 0 0, auto/);
    for (const [label, x] of [['Персонаж', 16], ['Инвентарь', 961]]) {
      const shortcut = panel.getByRole('button', { name: label, exact: true });
      assert.ok(await shortcut.isDisabled());
      assert.deepEqual(await shortcut.boundingBox(), { x, y: 534, width: 47, height: 47 });
    }
    const portrait = panel.locator('#native-hud-portrait');
    assert.equal(await portrait.count(), 1, 'the original portrait slot contains a render surface');
    await portrait.waitFor({ state: 'visible' });
    const rendered = await portrait.evaluate(canvas => new Promise(resolve => requestAnimationFrame(() => {
      requestAnimationFrame(() => {
        const context = new OffscreenCanvas(canvas.width, canvas.height).getContext('2d');
        context.drawImage(canvas, 0, 0);
        const rgba = context.getImageData(0, 0, canvas.width, canvas.height).data;
        let colored = 0;
        for (let i = 0; i < rgba.length; i += 4) {
          if (rgba[i + 3] && (rgba[i] || rgba[i + 1] || rgba[i + 2])) colored++;
        }
        resolve({ width: canvas.width, height: canvas.height, colored });
      });
    })));
    assert.deepEqual([rendered.width, rendered.height], [82, 106]);
    assert.ok(rendered.colored > 200, 'the portrait canvas displays the 3D character');
    assert.equal(await panel.locator('#native-hud-ap').textContent(), '53');
    assert.ok(await panel.getByRole('button', { name: 'Атака', exact: true }).isDisabled());
    const poses = panel.getByRole('button', { name: 'Стойка', exact: true });
    const standingIcon = await poses.getAttribute('data-texture');
    await poses.click();
    assert.equal(await panel.getByRole('button', { name: 'Встать', exact: true }).getAttribute('aria-pressed'), 'true');
    assert.ok(await panel.getByRole('button', { name: 'Лечь', exact: true }).isDisabled());
    await panel.getByRole('button', { name: 'Присесть', exact: true }).click();
    assert.equal(await panel.locator('#native-hud-ap').textContent(), '52');
    assert.equal(await page.locator('#change-stance').getAttribute('data-target-pose'), 'stand');
    assert.notEqual(await poses.getAttribute('data-texture'), standingIcon, 'the main menu shows the selected stance');
    await page.screenshot({ path: join(root, 'build', 'entrance-native-combat-panel.png') });
    await page.setViewportSize({ width: 1600, height: 900 });
    const wide = await panel.boundingBox();
    assert.ok(Math.abs(wide.width / wide.height - 1024 / 172) < 0.01, 'the original art keeps its aspect ratio');
    assert.ok(wide.x >= 0 && wide.x + wide.width <= 1600 && wide.y + wide.height <= 900.1);
    await page.setViewportSize({ width: 3840, height: 2160 });
    const uhd = await panel.boundingBox();
    assert.ok(Math.abs(uhd.width / uhd.height - 1024 / 172) < 0.01);
    assert.ok(uhd.x >= 0 && uhd.x + uhd.width <= 3840 && uhd.y + uhd.height <= 2160.1);
    await page.waitForFunction(() => document.getElementById('canvas').width === 3840);
    await page.screenshot({ path: join(root, 'build', 'entrance-native-combat-panel-4k.png') });
    assert.deepEqual(errors, []);
    console.log('Original combat panel: texture 1994, native bounds, stance 53 to 52 AP, wide aspect preserved.');
  } finally {
    await page.close();
  }
}

async function checkHud(browser) {
  for (const [width, height] of [[1920, 1080], [3840, 2160]]) {
    const page = await browser.newPage({ viewport: { width, height }, deviceScaleFactor: 1 });
    const errors = [];
    page.on('pageerror', error => errors.push(error.message));
    page.on('console', message => {
      if (message.text().includes('[KR] WebGPU error')) errors.push(message.text());
    });
    try {
      await page.route('**/native-ui/layout.json', route => route.fulfill({ status: 404 }));
      await page.goto(sceneUrl);
      await page.locator('#status[data-state=ready]').waitFor({ state: 'attached' });
      await page.keyboard.press('F2');
      const state = page.locator('#actor-state');
      const name = state.locator('#hud-actor-name');
      const ap = state.locator('#hud-actor-ap');
      const mode = state.locator('#hud-turn-mode');
      const stance = page.locator('#change-stance');
      const scale = page.locator('#hud-large-toggle');
      assert.equal(await ap.count(), 1, 'updating AP preserves the separate HUD fields');
      assert.equal(await name.textContent(), 'Фриц');
      assert.equal(await ap.textContent(), '53');
      assert.equal(await mode.textContent(), 'Ход игрока');
      assert.equal(await stance.textContent(), 'Присесть');
      for (const size of ['standard', 'large']) {
        assert.equal(await page.locator('#scene-controls').getAttribute('data-size'), size);
        const [actor, commands] = await Promise.all(['.hud-actor', '.hud-commands'].map(selector => page.locator(selector).boundingBox()));
        assert.ok(actor.x >= 0 && commands.x >= 0);
        assert.ok(actor.x + actor.width <= width && commands.x + commands.width <= width);
        assert.ok(actor.x + actor.width <= commands.x || actor.y + actor.height <= commands.y,
          'actor and commands remain separate when the developer panel wraps');
        await stance.scrollIntoViewIfNeeded();
        const reachable = await stance.boundingBox();
        assert.ok(reachable.y >= 0 && reachable.y + reachable.height <= height);
        const heightOfButton = (await stance.boundingBox()).height;
        const fontSize = await ap.evaluate(element => getComputedStyle(element).fontSize);
        assert.ok(heightOfButton >= (size === 'large' ? 60 : 44));
        assert.equal(fontSize, size === 'large' ? '39px' : '30px');
        console.log(`HUD ${width}x${height}, ${size}: AP ${fontSize}, command height ${heightOfButton}px.`);
        await page.screenshot({ path: join(root, 'build', `entrance-hud-${width}x${height}-${size}.png`) });
        if (size === 'standard') await scale.click();
      }
      await stance.click();
      assert.equal(await stance.textContent(), 'Встать');
      assert.equal(await stance.getAttribute('data-target-pose'), 'stand');
      assert.equal(await ap.textContent(), '52');
      assert.deepEqual(errors, []);
      await page.reload({ waitUntil: 'load' });
      await page.locator('#status[data-state=ready]').waitFor({ state: 'attached' });
      assert.equal(await scale.getAttribute('aria-pressed'), 'true', 'the HUD scale survives reload');
    } finally {
      await page.close();
    }
  }
}

async function checkRenderCadence(browser) {
  const samples = [];
  for (const fps of [30, 600]) {
    const page = await browser.newPage({ viewport: { width: 800, height: 600 }, deviceScaleFactor: 1 });
    const errors = [];
    page.on('pageerror', error => errors.push(error.message));
    page.on('console', message => {
      if (message.text().includes('[KR] WebGPU error')) errors.push(message.text());
    });
    try {
      await page.addInitScript(() => {
        let now = 0;
        let callbackId = 0;
        let callbacks = new Map();
        let submitted = 0;
        const displayFrame = window.requestAnimationFrame.bind(window);
        Object.defineProperty(performance, 'now', { value: () => now });
        window.requestAnimationFrame = callback => {
          callbacks.set(++callbackId, callback);
          return callbackId;
        };
        window.cancelAnimationFrame = id => callbacks.delete(id);
        const submit = GPUQueue.prototype.submit;
        GPUQueue.prototype.submit = function (commands) {
          submitted++;
          return submit.call(this, commands);
        };
        window.frameProbe = {
          get submitted() { return submitted; },
          step(time) {
            now = time;
            const pending = callbacks;
            callbacks = new Map();
            for (const callback of pending.values()) callback(now);
          },
          pixels(time) {
            return new Promise(resolve => displayFrame(() => {
              // Read the just-submitted texture during the real display frame.
              this.step(time);
              const canvas = document.querySelector('#canvas');
              const image = new OffscreenCanvas(canvas.width, canvas.height).getContext('2d');
              image.drawImage(canvas, 0, 0);
              const { data } = image.getImageData(0, 0, canvas.width, canvas.height);
              resolve(crypto.subtle.digest('SHA-256', data).then(hash => [...new Uint8Array(hash)]));
            }));
          },
        };
      });
      await page.goto(sceneUrl);
      await page.waitForFunction(() => document.getElementById('actor-state').dataset.ap === '53', null, { polling: 20 });
      assert.equal(await page.locator('#render-fps').count(), 1, 'a render FPS limit can be set on the running page');
      const sample = await page.evaluate(async target => {
        const input = document.getElementById('render-fps');
        const setLimit = value => {
          input.value = String(value);
          input.dispatchEvent(new Event('input'));
        };
        const command = document.getElementById('change-stance');
        const ap = document.getElementById('actor-state');
        setLimit(target);
        document.getElementById('focus-actor').click();
        const standing = await frameProbe.pixels(0);
        const before = frameProbe.submitted;
        command.click();
        const afterCommand = ap.dataset.ap;
        // Deliver 600 virtual display callbacks per second up to the first sample.
        for (let frame = 1; frame < 60; frame++) frameProbe.step(frame * 1000 / 600);
        const early = await frameProbe.pixels(100);
        const renders = frameProbe.submitted - before;
        const midway = await frameProbe.pixels(500);
        const crouched = await frameProbe.pixels(1300);
        setLimit(target === 30 ? 600 : 30);
        return { renders, standing, early, midway, crouched, afterCommand, afterLimit: ap.dataset.ap, pose: command.textContent };
      }, fps);
      assert.equal(sample.renders, fps / 10, 'submitted frames in the first 100 ms of the virtual display timeline');
      assert.equal(sample.afterCommand, '52', 'standing to crouching spends one AP before the next render');
      assert.equal(sample.afterLimit, sample.afterCommand, 'changing the FPS limit does not charge AP');
      assert.equal(sample.pose, 'Встать', 'changing the FPS limit preserves crouch');
      assert.notDeepEqual(sample.standing, sample.crouched, 'the pose change is visible');
      assert.notDeepEqual(sample.early, sample.midway, 'the pose advances between elapsed-time samples');
      assert.notDeepEqual(sample.midway, sample.crouched, 'the animation reaches a distinct final pose');
      assert.deepEqual(errors, []);
      console.log(`FPS target ${fps}: ${sample.renders} submissions in 100 ms of virtual display time, ${sample.afterCommand} AP.`);
      const { renders, ...game } = sample;
      samples.push(game);
    } finally {
      await page.close();
    }
  }
  assert.deepEqual(samples[0], samples[1], 'same elapsed time and commands produce identical pose and AP at either render target');
  console.log('Frame cadence: matching standing, intermediate, final pose and AP at 30 and 600 FPS targets.');

  const page = await browser.newPage({ viewport: { width: 800, height: 600 }, deviceScaleFactor: 1 });
  try {
    await page.addInitScript(() => {
      window.renderSubmissions = 0;
      const submit = GPUQueue.prototype.submit;
      GPUQueue.prototype.submit = function (commands) {
        window.renderSubmissions++;
        return submit.call(this, commands);
      };
    });
    await page.goto(sceneUrl);
    await page.locator('#status[data-state=ready]').waitFor({ state: 'attached' });
    await page.keyboard.press('F2');
    await page.locator('#render-settings summary').click();
    for (const target of ['30', '600', '']) {
      await page.getByLabel('Render limit').fill(target);
      const measured = await page.evaluate(() => new Promise(resolve => requestAnimationFrame(start => {
        const before = window.renderSubmissions;
        const sample = now => {
          if (now - start < 1000) {
            requestAnimationFrame(sample);
            return;
          }
          resolve((window.renderSubmissions - before) * 1000 / (now - start));
        };
        requestAnimationFrame(sample);
      })));
      assert.ok(measured > 0 && (target === '' || measured <= Number(target) + 1), 'real browser submits within the limit');
      assert.equal(await page.locator('#actor-state').getAttribute('data-ap'), '53');
      console.log(`Actual WebGPU submissions on this display, target ${target || 'auto'}: ${measured.toFixed(1)}/s.`);
    }
  } finally {
    await page.close();
  }
}

async function checkTerrain(browser) {
  const page = await browser.newPage({ viewport: { width: 800, height: 600 }, deviceScaleFactor: 1, hasTouch: true });
  if (actorView) {
    await page.addInitScript(() => {
      if (!globalThis.GPURenderPassEncoder) return;
      const prototype = GPURenderPassEncoder.prototype;
      const { setPipeline, drawIndexed, end } = prototype;
      const submit = GPUQueue.prototype.submit;
      const active = new WeakMap();
      const activeActor = new WeakMap();
      const draws = new WeakMap();
      const companions = new Set(['Rocco', 'Klaus']);
      const actorsInFrame = new Set();
      const scenery = globalThis.sceneryProbe = {
        hidden: false, instances: [], companionsHidden: false, companions: [],
      };
      const pending = [];
      prototype.setPipeline = function (pipeline) {
        active.set(this, pipeline.label === 'Static scenery');
        activeActor.set(this, companions.has(pipeline.label) ? pipeline.label : undefined);
        return setPipeline.call(this, pipeline);
      };
      prototype.drawIndexed = function (...args) {
        if (active.get(this)) {
          if (!draws.has(this)) draws.set(this, []);
          draws.get(this).push(args[1] ?? 1);
          if (scenery.hidden) return;
        }
        const actor = activeActor.get(this);
        if (actor) {
          actorsInFrame.add(actor);
          if (scenery.companionsHidden) return;
        }
        return drawIndexed.apply(this, args);
      };
      prototype.end = function () {
        pending.push(...(draws.get(this) ?? []));
        return end.call(this);
      };
      GPUQueue.prototype.submit = function (commands) {
        scenery.instances = pending.splice(0);
        scenery.companions = [...actorsInFrame].sort();
        actorsInFrame.clear();
        return submit.call(this, commands);
      };
    });
  }
  const errors = [];
  const missionReceipts = [];
  page.on('pageerror', error => errors.push(error.message));
  page.on('console', message => {
    if (message.text().includes('[KR] WebGPU error')) errors.push(message.text());
    if (message.text().startsWith('[KR] Entrance OnEnterZone:')) missionReceipts.push(message.text());
  });
  try {
    await page.goto(sceneUrl);
    await page.locator('#status[data-state=ready]').waitFor({ state: 'attached' });
    assert.match(await page.locator('#status').textContent(), /Entrance|height field/);
    assert.equal(await page.locator('#status').getAttribute('data-engine-startup'), 'mainmenu');
    console.log('Engine startup: the retained loader dispatched mainmenu from start.cfg.');
    if (actorView) {
      await page.locator('#native-combat-panel').waitFor({ state: 'visible' });
      await page.keyboard.press('F2');
      await page.locator('#native-hud-tools summary').click();
    }
    const overview = page.getByRole('button', { name: 'Обзор', exact: true });
    if (await overview.isVisible()) await overview.click();
    if (actorView) await page.keyboard.press('F2');
    const read = () => page.locator('#canvas').evaluate(canvas => new Promise(resolve => requestAnimationFrame(() => {
      requestAnimationFrame(async () => {
        const context = new OffscreenCanvas(canvas.width, canvas.height).getContext('2d');
        context.drawImage(canvas, 0, 0);
        const image = context.getImageData(0, 0, canvas.width, canvas.height).data;
        const colors = new Uint32Array(image.buffer);
        let visible = 0;
        for (const color of colors) if (color !== colors[0]) visible++;
        const hash = [...new Uint8Array(await crypto.subtle.digest('SHA-256', image))];
        resolve({ visible, hash });
      });
    })));
    const initial = await read();
    assert.ok(initial.visible > 15000, 'expected a visible terrain mesh');
    if (squadView) {
      assert.deepEqual(await page.evaluate(() => sceneryProbe.companions), ['Klaus', 'Rocco']);
      const roster = page.locator('#native-combat-panel .native-hud-name');
      assert.deepEqual(await roster.allTextContents(), ['Фриц', 'Рокко', 'Клаус']);
      for (const [slot, hp] of [137, 147, 104].entries()) {
        const health = page.locator(`#native-combat-panel [data-health-slot="${slot}"]`);
        assert.equal(await health.getAttribute('aria-valuenow'), String(hp));
        assert.equal(await health.getAttribute('aria-valuemax'), String(hp));
      }
      await page.evaluate(() => { sceneryProbe.companionsHidden = true; });
      assert.notDeepEqual((await read()).hash, initial.hash, 'the saved companions affect the rendered overview');
      await page.evaluate(() => { sceneryProbe.companionsHidden = false; });
      assert.deepEqual((await read()).hash, initial.hash, 'restoring the companions restores the same pixels');
      await page.screenshot({ path: join(root, 'build', 'entrance-saved-squad.png') });
    }
    await page.keyboard.press('Control+ArrowRight');
    const turned = await read();
    assert.notDeepEqual(turned.hash, initial.hash, 'orbit must change the displayed ground');
    await page.keyboard.press('Control+ArrowLeft');
    assert.deepEqual((await read()).hash, initial.hash, 'inverse orbit restores the same surface');
    if (actorView) {
      assert.deepEqual(missionReceipts, ['[KR] Entrance OnEnterZone: PlatformPlace=0 ETStoreState=0 object stage calls=2']);
      await clickDevControl(page, 'К бойцу');
      const standing = await read();
      const state = page.locator('#actor-state');
      const startAP = Number(await state.getAttribute('data-ap'));
      const cost = await state.getAttribute('data-mode') === 'turn' ? 1 : 0;
      assert.equal(startAP, 53, 'Entrance reference starts Fritz at 53 AP');
      assert.notDeepEqual(standing.hash, initial.hash);
      await page.screenshot({ path: join(root, 'build', 'entrance-fritz-standing.png') });
      await page.locator('#native-combat-panel').getByRole('button', { name: 'Стойка', exact: true }).click();
      await page.locator('#native-combat-panel').getByRole('button', { name: 'Присесть', exact: true }).click();
      assert.equal(Number(await state.getAttribute('data-ap')), startAP - cost);
      await page.keyboard.press('c');
      assert.equal(Number(await state.getAttribute('data-ap')), startAP - cost, 'repeat crouch is free');
      // The crouch clip has 35 intervals at 30 Hz.
      await page.waitForTimeout(1250);
      assert.notDeepEqual((await read()).hash, standing.hash, 'changing the pose must affect the canvas');
      await page.screenshot({ path: join(root, 'build', 'entrance-fritz-crouching.png') });
      await page.keyboard.press('x');
      assert.equal(Number(await state.getAttribute('data-ap')), startAP - 2 * cost);
      await page.waitForFunction(() => window.sskrDev.call('render.info').value?.clip === 661);
      await page.waitForFunction(() => window.sskrDev.call('render.info').value?.clip === 687);
      assert.deepEqual((await read()).hash, standing.hash, 'return to standing restores the skinned mesh');
      await clickDevControl(page, 'Показать карту');
      await clickDevControl(page, 'Камера миссии');
      const nativeView = await read();
      assert.notDeepEqual(nativeView.hash, initial.hash);
      assert.notDeepEqual(nativeView.hash, standing.hash);
      await page.screenshot({ path: join(root, 'build', 'entrance-native-perspective.png') });
      const instances = await page.evaluate(() => sceneryProbe.instances);
      // Fresh native captures can distribute trees differently across the same mesh variants.
      assert.equal(instances.length, 11, 'one static scenery batch per observed mesh');
      assert.equal(instances.reduce((total, count) => total + count, 0), 224, 'all saved scenery instances are drawn');
      await page.evaluate(() => { sceneryProbe.hidden = true; });
      assert.notDeepEqual((await read()).hash, nativeView.hash, 'static scenery changes the displayed scene');
      await page.evaluate(() => { sceneryProbe.hidden = false; });
      assert.deepEqual((await read()).hash, nativeView.hash, 'restoring scenery restores the same pixels');
      console.log('Static scenery: 224 instances in 11 batches, visible in the mission camera.');
      await clickDevControl(page, 'Обзор');
    }
    await page.mouse.move(400, 300);
    await page.mouse.wheel(120, 0);
    assert.deepEqual((await read()).hash, initial.hash, 'horizontal scroll preserves zoom');
    await page.mouse.wheel(0, -120);
    const closer = await read();
    assert.ok(closer.visible > initial.visible * 1.1, 'zoom must increase projected ground area');
    await page.screenshot({ path: join(root, 'build', 'entrance-height-field.png') });
    const cdp = await page.context().newCDPSession(page);
    const touch = (type, touchPoints) => cdp.send('Input.dispatchTouchEvent', { type, touchPoints });
    await touch('touchStart', [{ x: 300, y: 300, id: 1 }]);
    await touch('touchMove', [{ x: 340, y: 300, id: 1 }]);
    await touch('touchEnd', []);
    const dragged = await read();
    assert.notDeepEqual(dragged.hash, closer.hash, 'touch drag rotates the terrain');
    await touch('touchStart', [{ x: 350, y: 300, id: 1 }, { x: 450, y: 300, id: 2 }]);
    await touch('touchMove', [{ x: 325, y: 300, id: 1 }, { x: 475, y: 300, id: 2 }]);
    await touch('touchEnd', []);
    assert.ok((await read()).visible > dragged.visible * 1.15, 'pinch enlarges the visible terrain');
    assert.deepEqual(errors, []);
    console.log(`Terrain pixels: ${initial.visible} initial, ${turned.visible} after orbit, ${closer.visible} after zoom.`);
  } finally {
    await page.close();
  }
}

async function checkMaterial(browser) {
  const page = await browser.newPage({ viewport: { width: 258, height: 256 }, deviceScaleFactor: 1 });
  try {
    const errors = [];
    page.on('pageerror', error => errors.push(error.message));
    page.on('console', message => {
      if (message.text().includes('[KR] WebGPU error')) errors.push(message.text());
    });
    await page.goto(sceneUrl);
    await page.locator('#status[data-state=ready]').waitFor({ state: 'attached' });
    assert.match(await page.locator('#status').textContent(), /1971/);
    await page.evaluate(() => new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve))));
    // At 1:1 scale the material occupies the center 64 rows. Compare the displayed surface.
    const rgba = await page.locator('#canvas').evaluate(canvas => new Promise(resolve => requestAnimationFrame(() => {
      const context = new OffscreenCanvas(canvas.width, canvas.height).getContext('2d');
      context.drawImage(canvas, 0, 0);
      resolve([...context.getImageData(1, 96, 256, 64).data]);
    })));
    assert.equal(createHash('sha256').update(Buffer.from(rgba)).digest('hex'),
      '67d21fe0ef3308f2d71a38ebaf0adc93ac17b3c8f58aaae2292e596df9272c5c');
    assert.deepEqual(errors, []);
    const screenshot = await page.screenshot({ path: join(root, 'build', 'terrain-material-presented.png') });
    const composited = await page.evaluate(async png => {
      const bitmap = await createImageBitmap(await (await fetch('data:image/png;base64,' + png)).blob());
      const context = new OffscreenCanvas(bitmap.width, bitmap.height).getContext('2d');
      context.drawImage(bitmap, 0, 0);
      return [...context.getImageData(1, 96, 256, 64).data];
    }, screenshot.toString('base64'));
    assert.deepEqual(composited, rgba);
    console.log('Canvas displays all 16384 native diffuse texels at their source coordinates.');
  } finally {
    await page.close();
  }
}

async function checkGraphicsUnavailable(browser, scenario, expected) {
  const page = await browser.newPage();
  const errors = [];
  try {
    page.on('pageerror', error => errors.push(error.message));
    await page.addInitScript(scenario => {
      const gpu = scenario === 'missing-api' ? undefined : { requestAdapter: () => Promise.resolve(null) };
      Object.defineProperty(navigator, 'gpu', { configurable: true, value: gpu });
    }, scenario);
    await page.goto(sceneUrl, { waitUntil: 'load' });
    const status = page.locator('#status');
    await page.locator('#status[data-state="error"]').waitFor({ state: 'attached', timeout: 5000 }).catch(async error => {
      throw new Error(`${scenario}: ${await status.textContent()}, page errors: ${errors.join(' | ')}`, { cause: error });
    });
    assert.equal(await status.textContent(), expected, scenario);
    assert.deepEqual(errors, [], scenario);
    console.log(`Graphics ${scenario} pass: ${expected}`);
  } finally {
    await page.close();
  }
}

async function checkEngineMainMenu(browser) {
  const page = await browser.newPage({ viewport: { width: 800, height: 600 } });
  try {
    await page.goto(rootUrl);
    const menu = page.getByRole('main', { name: 'Silent Storm main menu' });
    await menu.waitFor();
    assert.equal(await page.locator('#status[data-state=menu]').getAttribute('data-engine-startup'), 'mainmenu');
    assert.equal(await page.locator('#canvas').isVisible(), false);
    assert.deepEqual(await menu.getByRole('button').evaluateAll(buttons => buttons.map(button => button.dataset.command)),
      ['tutorial', 'campaign', 'customgame', 'loadgame', 'options', 'credits', 'quit']);
    assert.deepEqual(await menu.locator('img').evaluateAll(images => images.map(image => image.naturalWidth)), [256, 256]);
    await page.screenshot({ path: join(root, 'build', 'browser-engine-main-menu.png') });
    console.log('Engine main menu: the root displays the two original logo layers and seven source commands.');
    await menu.getByRole('button', { name: 'CAMPAIGN' }).click();
    const campaign = page.getByRole('main', { name: 'Campaign options' });
    await campaign.waitFor();
    assert.ok(await campaign.getByRole('button', { name: 'NEXT' }).isDisabled());
    await campaign.getByRole('button', { name: 'ALLIES' }).click();
    assert.equal(await campaign.getByRole('button', { name: 'ALLIES' }).getAttribute('aria-pressed'), 'true');
    assert.equal(await campaign.getByRole('button', { name: 'NORMAL' }).getAttribute('aria-pressed'), 'true');
    await campaign.getByRole('button', { name: 'IMPOSSIBLE' }).click();
    assert.equal(await campaign.getByRole('button', { name: 'IMPOSSIBLE' }).getAttribute('aria-pressed'), 'true');
    await campaign.getByRole('button', { name: 'NEXT' }).click();
    const heroes = page.getByRole('main', { name: 'Character selection' });
    await heroes.waitFor();
    assert.equal(await heroes.getAttribute('data-side'), '2');
    assert.equal(await heroes.getAttribute('data-difficulty'), '3');
    assert.equal(await heroes.locator('.engine-hero-preset').count(), 6);
    await heroes.locator('[data-command="n1male"]').click();
    assert.equal(await heroes.getAttribute('data-personage'), '178');
    assert.equal(await heroes.getAttribute('data-nationality'), '14');
    await page.screenshot({ path: join(root, 'build', 'browser-engine-hero-selection.png') });
    await heroes.getByRole('button', { name: 'NEXT' }).click();
    const appearance = page.getByRole('main', { name: 'Character appearance' });
    await appearance.waitFor();
    assert.equal(await appearance.getAttribute('data-personage'), '178');
    assert.equal(await appearance.getAttribute('data-global-map'), '4');
    assert.equal(await appearance.getAttribute('data-scenario'), '1');
    assert.equal(await appearance.getAttribute('data-zone'), '122');
    assert.equal(await appearance.getAttribute('data-mission'), '3646');
    assert.equal(await appearance.getAttribute('data-variant'), '6102');
    assert.equal(await appearance.getAttribute('data-script'), '94');
    await page.evaluate(() => {
      for (const variant of [6102, 6213]) {
        const path = `/campaign-intro/${variant}/mission.sav`;
        if (window.FS.analyzePath(path).exists) window.FS.unlink(path);
      }
    });
    await appearance.getByRole('button', { name: 'NEXT' }).click();
    const intro = appearance.locator('[data-intro-state]');
    await intro.waitFor();
    assert.equal(await intro.getAttribute('data-intro-state'), 'parsed', await intro.textContent());
    await page.evaluate(() => window.FS.writeFile('/campaign-intro/94.lua', 'function broken('));
    await appearance.getByRole('button', { name: 'NEXT' }).click();
    await appearance.locator('[data-intro-state="error"]').waitFor();
    await appearance.getByRole('button', { name: 'BACK' }).click();
    assert.equal(await heroes.getAttribute('data-personage'), '178');
    await heroes.getByRole('button', { name: 'BACK' }).click();
    assert.equal(await campaign.getByRole('button', { name: 'ALLIES' }).getAttribute('aria-pressed'), 'true');
    await campaign.getByRole('button', { name: 'BACK' }).click();
    await menu.getByRole('button', { name: 'CAMPAIGN' }).click();
    assert.equal(await campaign.getByRole('button', { name: 'ALLIES' }).getAttribute('aria-pressed'), 'false');
    assert.equal(await campaign.getByRole('button', { name: 'NORMAL' }).getAttribute('aria-pressed'), 'true');
    await campaign.getByRole('button', { name: 'AXIS' }).click();
    await campaign.getByRole('button', { name: 'NEXT' }).click();
    await heroes.locator('[data-command="n1male"]').click();
    await heroes.getByRole('button', { name: 'NEXT' }).click();
    assert.equal(await appearance.getAttribute('data-variant'), '6213');
    assert.equal(await appearance.getAttribute('data-script'), '95');
    await appearance.getByRole('button', { name: 'NEXT' }).click();
    await intro.waitFor();
    assert.equal(await intro.getAttribute('data-intro-state'), 'parsed', await intro.textContent());
    const zoneDb = '/campaign-intro/6213/scenario.txt';
    const zoneSource = await page.evaluate(path => window.FS.readFile(path, { encoding: 'utf8' }), zoneDb);
    for (const [replacement, message] of [
      ['', 'Start zone is absent from the scenario'],
      ['123 2 3646 0 0', 'Start zone has a different default mission'],
    ]) {
      const changed = zoneSource.replace(/^123 2 3689 0 0$/m, replacement);
      assert.notEqual(changed, zoneSource);
      await page.evaluate(([path, text]) => window.FS.writeFile(path, text), [zoneDb, changed]);
      await appearance.getByRole('button', { name: 'NEXT' }).click();
      await appearance.locator('[data-intro-state="error"]').waitFor();
      assert.equal(await intro.textContent(), message);
    }
    await page.evaluate(([path, text]) => window.FS.writeFile(path, text), [zoneDb, zoneSource]);
    await appearance.getByRole('button', { name: 'NEXT' }).click();
    await appearance.locator('[data-intro-state="parsed"]').waitFor();

    await appearance.getByRole('button', { name: 'BACK' }).click();
    await heroes.getByRole('button', { name: 'BACK' }).click();
    await page.evaluate(() => {
      const path = '/hero-presets.txt';
      const rows = window.FS.readFile(path, { encoding: 'utf8' }).trim().split(/\r?\n/);
      const axis = rows[0].split(/\s+/);
      // Remove the start-zone ID while keeping the chosen script and variant readable.
      axis[12] = '0';
      rows[0] = axis.join(' ');
      window.FS.writeFile(path, rows.join('\n'));
    });
    await campaign.getByRole('button', { name: 'NEXT' }).click();
    await heroes.locator('[data-command="n1male"]').click();
    await heroes.getByRole('button', { name: 'NEXT' }).click();
    await appearance.getByRole('button', { name: 'NEXT' }).click();
    assert.equal(await intro.getAttribute('data-intro-state'), 'error', 'A route without a start zone must not launch');
    assert.equal(await appearance.isVisible(), true);
    console.log('Engine campaign menu: original side and difficulty reach the hero screen, and a preset selects nation and personage.');
    console.log('Engine intro scripts: the game parser accepted Allied script 94 and Axis script 95, and rejected the invalid control.');
  } finally {
    await page.close();
  }
}

async function checkIntroTerrains(browser) {
  for (const [label, variant, expectedScenery, group, preset, hero, expectedLaunch] of [
    ['ALLIES', 6102, 72, 123, 'n1male', 178, 'side=2 difficulty=3 hero=178 nationality=14 map=4 scenario=1 zone=122 mission=3646 script=94'],
    ['AXIS', 6213, 29, 125, 'n1male', 108, 'side=1 difficulty=1 hero=108 nationality=3 map=3 scenario=2 zone=123 mission=3689 script=95'],
    ['AXIS', 6213, 29, 125, 'n2female', 167, 'side=1 difficulty=1 hero=167 nationality=1 map=3 scenario=2 zone=123 mission=3689 script=95'],
  ]) {
    const page = await browser.newPage({ viewport: { width: 800, height: 600 } });
    try {
      const lookups = [];
      page.on('console', message => {
        if (message.text().startsWith('[KR] Intro world') || message.text().startsWith(`[KR] Intro Lua ${variant}:`)) {
          lookups.push(message.text());
        }
      });
      await page.addInitScript(columns => {
        window.addEventListener('kr-engine-sequence-ready', ({ detail: request }) => {
          window.foreignIntroEvent = Module._kr_post_intro_interface_event(request + 1);
        }, { once: true });
        const samples = [columns === 4 ? [55, 71] : [363, 470], [654, 962], [823, 185], [562, 667]];
        window.spotPixels = [];
        const writeTexture = GPUQueue.prototype.writeTexture;
        GPUQueue.prototype.writeTexture = function(destination, data, layout, size) {
          if (destination.texture.label === 'Campaign ground') {
            const bytes = ArrayBuffer.isView(data) ? new Uint8Array(data.buffer, data.byteOffset, data.byteLength) : new Uint8Array(data);
            const layer = destination.origin?.z ?? destination.origin?.[2] ?? 0;
            samples.forEach(([x, y], i) => {
              if ((x >> 8) + (y >> 8) * columns !== layer) return;
              const start = (layout.offset ?? 0) + (y & 255) * layout.bytesPerRow + 4 * (x & 255);
              window.spotPixels[i] = Array.from(bytes.subarray(start, start + 3));
            });
          }
          return writeTexture.call(this, destination, data, layout, size);
        };
        const writeBuffer = GPUQueue.prototype.writeBuffer;
        GPUQueue.prototype.writeBuffer = function(buffer, offset, data, ...rest) {
          if (buffer.label === 'Mission view projection') {
            const bytes = ArrayBuffer.isView(data) ? data.buffer : data;
            const base = (data.byteOffset || 0) + (rest[0] || 0) * (data.BYTES_PER_ELEMENT || 1);
            window.cameraMatrix = Array.from(new Float32Array(bytes, base, 16));
          }
          return writeBuffer.call(this, buffer, offset, data, ...rest);
        };
        const sceneryPasses = new WeakSet();
        let instances = 0;
        const renderPass = GPURenderPassEncoder.prototype;
        const setPipeline = renderPass.setPipeline;
        renderPass.setPipeline = function (pipeline) {
          if (pipeline.label === 'Static scenery') sceneryPasses.add(this);
          else sceneryPasses.delete(this);
          return setPipeline.call(this, pipeline);
        };
        const drawIndexed = renderPass.drawIndexed;
        renderPass.drawIndexed = function (indexCount, instanceCount, ...rest) {
          if (sceneryPasses.has(this)) instances += instanceCount;
          return drawIndexed.call(this, indexCount, instanceCount, ...rest);
        };
        const submit = GPUQueue.prototype.submit;
        GPUQueue.prototype.submit = function (commands) {
          window.introSceneryInstances = instances;
          instances = 0;
          return submit.call(this, commands);
        };
      }, variant === 6102 ? 4 : 7);
      await page.goto(rootUrl);
      await page.getByRole('main', { name: 'Silent Storm main menu' }).getByRole('button', { name: 'CAMPAIGN' }).click();
      const campaign = page.getByRole('main', { name: 'Campaign options' });
      await campaign.getByRole('button', { name: label }).click();
      const difficulty = campaign.getByRole('button', { name: label === 'ALLIES' ? 'IMPOSSIBLE' : 'NORMAL' });
      if (label === 'ALLIES') await difficulty.click();
      assert.equal(await difficulty.getAttribute('aria-pressed'), 'true');
      await campaign.getByRole('button', { name: 'NEXT' }).click();
      const heroes = page.getByRole('main', { name: 'Character selection' });
      await heroes.locator(`[data-command="${preset}"]`).click();
      await heroes.getByRole('button', { name: 'NEXT' }).click();
      // Exercise the bindings inside the actual campaign VM before the authored prelude.
      // A stale console-map party contains three mercenaries. The menu starts with one.
      if (preset === 'n2female') await page.evaluate(script => {
        const path = `/campaign-intro/${script}.lua`;
        const original = window.FS.readFile(path, { encoding: 'utf8' });
        const check = [
          'local initialParty = GetParty()',
          'if GroupGetSize(initialParty) ~= 1 or GetHero() == nil or GroupGetUnit(initialParty, 0) ~= GetHero()',
          '  or GroupGetUnit(initialParty, 1) ~= nil or GetUnit(" AxisMedicFemale ") ~= GetHero()',
          '  or GetUnit("Fritz") or GetUnit("Rocco") or GetUnit("Klaus") then invalid_campaign_party() end',
          'ScenarioAddGoal(6)',
          'ScenarioAddGoal(249)',
          'ScenarioAddGoal(999999)',
        ].join('\n');
        window.FS.writeFile(path, check + '\n' + original);
        const materials = '/campaign-intro/6213/spots/materials.txt';
        const manifest = window.FS.readFile(materials, { encoding: 'utf8' });
        if (!/^1935 3143$/m.test(manifest)) throw Error('Missing Axis road control');
        window.FS.writeFile(materials, manifest.replace(/^1935 3143$/m, '1935 0'));
      }, variant === 6102 ? 94 : 95);
      await page.getByRole('main', { name: 'Character appearance' }).getByRole('button', { name: 'NEXT' }).click();
      const state = page.locator(`#status[data-state=ready][data-intro-variant="${variant}"]`);
      await state.waitFor({ state: 'attached' });
      assert.match(await state.textContent(), /sequence pending/);
      const frame = page.locator('#engine-sequence-frame > div');
      assert.equal(await frame.count(), 2);
      const [top, bottom] = await frame.evaluateAll(bars => bars.map(bar => {
        const { y, height, width } = bar.getBoundingClientRect();
        return [y, height, width];
      }));
      const cssTolerance = 1 / 32; // Chromium quantizes the percentage heights in layout units.
      assert.ok(top[0] === 0 && Math.abs(top[1] - 25) < cssTolerance && top[2] === 800);
      assert.ok(Math.abs(bottom[0] - 465.625) < cssTolerance &&
        Math.abs(bottom[1] - 134.375) < cssTolerance && bottom[2] === 800);
      await page.locator('#status[data-intro-interface-event="1"]').waitFor({ state: 'attached' });
      assert.deepEqual(await page.evaluate(() => [window.foreignIntroEvent, Module._kr_post_intro_interface_event(1)]), [0, 0]);
      assert.match(await state.textContent(), /sequence pending/);
      assert.deepEqual(lookups, [
        `[KR] Intro world ${variant}: ${expectedLaunch}`,
        `[KR] Intro world ${variant}: group ${group} has 3 members, 3 named members resolved`,
        variant === 6213 ? '[KR] Intro world 6213: current map=3 scenario=2 difficulty=1 zone=123 passed=1 template=3689' :
          '[KR] Intro world 6102: current map=4 scenario=1 difficulty=3 zone=122 passed=1 template=3646',
        ...(preset === 'n2female' ? [
          '[KR] Intro world 6213: zone 123 goal 6 state=0 tasks=15:visible,16:visible,17:visible',
          '[KR] Intro world 6213: zone 123 goal 249 state=0 tasks=22:visible,351:hidden,24:visible,678:visible',
        ] : []),
        `[KR] Intro world ${variant}: local party size=1 hero=${hero} UnitHero=(${variant === 6213 ? 2 : 13},13)`,
        `[KR] Intro Lua ${variant}: authored prelude resolved 3 group members`,
        ...(variant === 6213 ? ['[KR] Intro Lua 6213: PlayerGetUnits(2) resolved 4 units'] : []),
        `[KR] Intro Lua ${variant}: queued Floor(3)`,
        variant === 6102 ? '[KR] Intro Lua 6102: applied floor 1 within 0..1' : '[KR] Intro Lua 6213: applied floor 3 within -1..3',
        `[KR] Intro Lua ${variant}: queued SetLeaveZoneMode(0, -1)`,
        `[KR] Intro Lua ${variant}: startup frozen, sequence request 1 pending, skip fade-out 1`,
      ]);
      await page.waitForFunction(() => window.introSceneryInstances > 0);
      const pixels = await page.evaluate(() => window.spotPixels);
      // Independent reads of the pinned BGRA MMP texels at these world coordinates.
      // An opaque native MMX blend over a non-zero base may add one channel level.
      const expected = variant === 6102 ? [[10,8,5],[43,33,14],[46,51,10],[27,39,9]] :
        [preset === 'n2female' ? [35,36,35] : [38,40,39],[50,51,51],[34,43,13],[28,30,8]];
      assert.equal(pixels.length, expected.length, 'actual diffuse array uploads');
      for (let i = 0; i < pixels.length; ++i) {
        assert.equal(pixels[i].length, 3, 'three uploaded RGB channels');
        const match = pixels[i].every((v, j) => Math.abs(v - expected[i][j]) <= 1);
        assert.ok(match, `variant ${variant}, texel ${i}: ${pixels[i]} expected ${expected[i]}`);
      }
      console.log(`Terrain spots ${variant} (${preset}): ${JSON.stringify(pixels)}`);
      assert.equal(await page.evaluate(() => window.introSceneryInstances), expectedScenery);
      const canvas = page.locator('#canvas');
      const terrainPixels = await canvas.evaluate(surface => new Promise(resolve => requestAnimationFrame(() => {
        requestAnimationFrame(() => {
          const target = new OffscreenCanvas(surface.width, surface.height).getContext('2d');
          target.drawImage(surface, 0, 0);
          const pixels = new Uint32Array(target.getImageData(0, 0, surface.width, surface.height).data.buffer);
          let terrain = 0;
          for (const pixel of pixels) if (pixel !== pixels[0]) terrain++;
          resolve(terrain);
        });
      })));
      assert.ok(terrainPixels > 1000, `${variant}: intro terrain has visible pixels`);
      if (preset === 'n1male') await page.screenshot({ path: join(root, 'build', `browser-intro-${variant}.png`) });
      if (variant === 6213 && preset === 'n1male') await checkCameraControls(page);
      console.log(`Engine intro ${variant}: ${terrainPixels} scene pixels and ${expectedScenery} scenery instances after the normal menu path.`);
    } finally {
      await page.close();
    }
  }
}

async function checkCameraControls(page) {
  const canvas = page.locator('#canvas');
  const frame = async () => {
    await page.evaluate(() => new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve))));
    return canvas.screenshot();
  };
  await page.mouse.move(400, 290);
  const initial = await frame();
  await page.mouse.move(400, 250);
  assert.deepEqual(await frame(), initial, 'hover preserves the camera');
  for (const button of ['right', 'left']) {
    await page.mouse.down({ button });
    await page.mouse.move(400, 210);
    await page.mouse.up({ button });
    assert.ok(!(await frame()).equals(initial), `vertical ${button} drag must change the rendered view`);
    await page.mouse.down({ button });
    await page.mouse.move(400, 250);
    await page.mouse.up({ button });
    assert.ok((await frame()).equals(initial), `reverse ${button} drag restores the camera`);
  }
  console.log('Axis camera: right and left vertical drags tilt the rendered scene and reverse cleanly.');
  const matrix = () => page.evaluate(() => new Promise(resolve =>
    requestAnimationFrame(() => requestAnimationFrame(() => resolve(window.cameraMatrix)))));
  const original = await matrix();
  assert.equal(original.length, 16);
  const near = (a, b) => a.every((v, i) => Math.abs(v - b[i]) < 0.0001);
  let middlePan;
  for (const button of ['middle', 'right']) {
    if (button === 'right') await page.keyboard.down('Control');
    await page.mouse.down({ button });
    await page.mouse.move(350, 285);
    await page.mouse.up({ button });
    const panned = await matrix();
    assert.deepEqual(panned.slice(0, 12), original.slice(0, 12), 'pan keeps the camera orientation and scale');
    assert.ok(!near(panned, original) && !(await frame()).equals(initial), 'pan moves the visible world');
    if (button === 'middle') middlePan = panned;
    else assert.ok(near(middlePan, panned), 'Ctrl+right drag and middle drag translate equally');
    await page.mouse.down({ button });
    await page.mouse.move(400, 250);
    await page.mouse.up({ button });
    if (button === 'right') await page.keyboard.up('Control');
    assert.ok(near(await matrix(), original), 'reverse drag restores the anchor');
  }
  await page.keyboard.press('ArrowUp');
  const forward = await matrix();
  assert.ok(!near(forward, original));
  assert.deepEqual(forward.slice(0, 12), original.slice(0, 12));
  await page.keyboard.press('ArrowDown');
  assert.ok(near(await matrix(), original), 'opposite arrow keys restore the anchor');
  await page.keyboard.down('ArrowUp');
  await page.waitForTimeout(200);
  await page.keyboard.up('ArrowUp');
  const held = await matrix();
  assert.ok(!near(held, forward), 'holding a key moves beyond a single tap');
  assert.ok(near(await matrix(), held), 'movement stops on release');
  await page.keyboard.press('Control+ArrowLeft');
  assert.ok(!near((await matrix()).slice(0, 12), held.slice(0, 12)), 'Ctrl+left rotates');
  await page.keyboard.press('Control+ArrowRight');
  assert.ok(near(await matrix(), held));
  await page.keyboard.press('PageUp');
  const closer = await matrix();
  assert.ok(!near(closer, held), 'Page Up zooms');
  await page.mouse.wheel(0, 120);
  assert.ok(!near(await matrix(), closer), 'mouse wheel zooms');
  const beforeEdge = await matrix();
  await page.mouse.move(799, 300);
  await page.waitForFunction(before => window.cameraMatrix.some((v, i) => Math.abs(v - before[i]) > 0.001), beforeEdge);
  await page.mouse.move(400, 300);
  const afterEdge = await matrix();
  assert.deepEqual(afterEdge.slice(0, 12), beforeEdge.slice(0, 12));
  assert.ok(near(await matrix(), afterEdge), 'edge scroll stops away from the border');
  console.log('Axis camera: middle and Ctrl+right pan, arrow tap/hold, Ctrl+arrow rotation, Page Up, wheel and edge scrolling passed.');
}

async function clickDevControl(page, name) {
  await page.keyboard.press('F2');
  await page.locator('#dev-console').getByRole('button', { name, exact:true }).click();
  await page.keyboard.press('F2');
}

async function checkDeveloperPanel(browser) {
  const page = await browser.newPage({ viewport: { width: 1024, height: 768 } });
  try {
    await page.goto(rootUrl + '?scene=entrance&dev=1');
    await page.locator('#status[data-state=ready]').waitFor({ state: 'attached' });
    assert.ok(await page.locator('#dev-console').isHidden());
    for (const id of ['status','render-settings','native-hud-tools','fullscreen-toggle']) {
      assert.equal(await page.locator('#dev-console #' + id).count(),1);
      assert.ok(await page.locator('#' + id).isHidden());
    }
    assert.equal(await page.locator('#dev-toggle').count(),0);
    await page.keyboard.press('F2');
    const panel = page.getByRole('region', { name: 'Пульт разработчика' });
    await panel.waitFor();
    const input = panel.getByRole('combobox', { name: 'Команда движка' });
    await input.pressSequentially('unit.stance crouch');
    assert.equal(await page.locator('#actor-state').getAttribute('data-ap'), '53', 'typing a console command must not trigger gameplay shortcuts');
    await input.press('Enter');
    assert.equal(await page.locator('#actor-state').getAttribute('data-ap'), '52');
    assert.match(await panel.locator('pre').textContent(), /"stance": "crouch"/);
    await panel.getByRole('button', { name: 'К центру' }).click();
    assert.match(await panel.locator('pre').textContent(), /"projection": "perspective"/);
    await page.keyboard.press('Escape');
    assert.ok(await panel.isHidden());
    assert.ok(await page.locator('#native-combat-panel').isVisible());
    console.log('Developer panel: F2, direct stance call, real AP readback and camera framing passed.');
  } finally { await page.close(); }
}

async function changeStartupConfig(page, replacement) {
  await page.addInitScript((files) => {
    let module;
    Object.defineProperty(window, 'Module', {
      configurable: true,
      get: () => module,
      set(value) {
        if (value?.canvas && value !== module) {
          value.onRuntimeInitialized = () => {
            if (!files) {
              window.FS.unlink('/start.cfg');
              return;
            }
            for (const [path, content] of Object.entries(files)) window.FS.writeFile(path, content);
          };
        }
        module = value;
      },
    });
  }, replacement);
}

async function checkStartupConfigFailure(browser) {
  const page = await browser.newPage();
  try {
    await changeStartupConfig(page, null);
    await page.goto(rootUrl);
    const status = page.locator('#status[data-state=error]');
    await status.waitFor({ state: 'attached' });
    assert.equal(await status.textContent(), 'Engine startup did not request the main menu');
    assert.equal(await status.getAttribute('data-engine-startup'), null);
    console.log('Engine startup: a missing start.cfg stopped the normal entry.');
  } finally {
    await page.close();
  }
}

async function checkStartupConfigExec(browser) {
  const page = await browser.newPage();
  try {
    await changeStartupConfig(page, {
      '/start.cfg': 'exec /nested-start.cfg\n',
      '/nested-start.cfg': '// Native command registry\nsetvar startup_probe = 52\nmainmenu\n',
    });
    const scripts = [];
    page.on('console', message => {
      if (message.text().startsWith('Executing /')) scripts.push(message.text());
    });
    await page.goto(sceneUrl);
    const status = page.locator('#status[data-state=ready]');
    await status.waitFor({ state: 'attached' });
    assert.equal(await status.getAttribute('data-engine-startup'), 'mainmenu');
    assert.deepEqual(scripts, ['Executing /start.cfg', 'Executing /nested-start.cfg']);
    console.log('Engine startup: the original exec handler dispatched the included mainmenu command.');
  } finally {
    await page.close();
  }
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
    await page.goto(sceneUrl, { waitUntil: 'load' });
    await page.waitForFunction(() => document.querySelector('#status')?.dataset.state !== 'loading', null, { timeout: 60000 });
    const initialState = await page.locator('#status').getAttribute('data-state');
    const statusText = await page.locator('#status').textContent();
    console.log(`initial WebGPU state: ${initialState} — ${statusText}`);
    if (initialState !== 'ready') throw new Error(`WebGPU not ready: ${statusText}`);

    const canvas = page.locator('#canvas');
    const input = () => canvas.evaluate((element) => ({ ...element.dataset }));
    const corePoint = async (x, y, width, height) => {
      const state = await input();
      const actual = [state.pointerX, state.pointerY, state.inputWidth, state.inputHeight].map(Number);
      assert.deepEqual(actual, [x, y, width, height], 'C7: C++ viewport and pointer coordinates use CSS pixels');
      return [actual[0] / width, actual[1] / height];
    };
    const initial = await input();
    assert.equal(initial.wheelCount, '0');
    assert.equal(initial.pinchCount, '0');
    assert.equal(initial.pinchFactor, '1');
    assert.equal(initial.pointerCount, '0');
    console.log('K1 pass: no wheel, pinch or pointer input; factor 1');
    async function checkViewport(width, height, expectedDpr = deviceScaleFactor) {
      // Fractional headed DPR can land just below a half-pixel rounding boundary.
      const currentDpr = await page.evaluate(() => window.devicePixelRatio);
      assert.ok(Math.abs(currentDpr - expectedDpr) < 1e-6, `unexpected DPR ${currentDpr}`);
      const backing = [width, height].map(size => Math.round(size * currentDpr));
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
    }
    await checkViewport(800, 600);
    // Sample the rendered canvas and keep its backing-pixel scale out of the input actions.
    const sampleFrame = (x = 32, y) => canvas.evaluate((surface, [x, y]) => new Promise(resolve => {
      requestAnimationFrame(() => {
        const sample = new OffscreenCanvas(1, 1).getContext('2d');
        sample.drawImage(surface, x, y ?? surface.height - 32, 1, 1, 0, 0, 1, 1);
        resolve(Array.from(sample.getImageData(0, 0, 1, 1).data));
      });
    }), [x, y]);
    const firstFrame = await sampleFrame();
    const gridPixel = async (x, y) => {
      const point = await canvas.evaluate((surface, [x, y]) => [
        Math.round(x * surface.width / surface.clientWidth),
        Math.round(y * surface.height / surface.clientHeight),
      ], [x, y]);
      return sampleFrame(...point);
    };
    const landscape = { select: [443, 386], neighbor: [486, 407], start: [400, 279], step: [443, 300], distant: [571, 364] };
    const portrait = { select: [216, 464], moving: [216, 422], step: [195, 432], last: [216, 443], empty: [195, 453], far: [279, 412] };
    const mouseCell = await gridPixel(...landscape.select);
    const adjacentCell = await gridPixel(...landscape.neighbor);
    assert.notDeepEqual(mouseCell, firstFrame, 'C8: the angled floor must be visible against the clear area');
    assert.deepEqual(mouseCell, adjacentCell, 'C8: unselected neighboring ground shares the base surface color');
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
    await page.mouse.click(400, 450);
    await page.waitForFunction(() => Number(document.querySelector('#canvas')?.dataset.pointerCount) > 0);
    const mousePosition = await corePoint(400, 450, 800, 600);
    assert.deepEqual(await sampleFrame(), firstFrame, 'moving the pointer preserves the scene background');
    await page.mouse.click(...landscape.select);
    const mouseHighlight = await gridPixel(...landscape.select);
    assert.notDeepEqual(mouseHighlight, mouseCell, 'C8: click must highlight the pressed cell');
    assert.deepEqual(await gridPixel(...landscape.neighbor), adjacentCell, 'C8: click must preserve the neighboring cell');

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
    await page.touchscreen.tap(195, 633);
    const count = Number(await canvas.getAttribute('data-pointer-count'));
    assert.ok(count > beforeTap);
    await checkPinch(4, 0.75);
    const touchPosition = await corePoint(195, 633, 390, 844);
    assert.deepEqual(touchPosition, mousePosition, 'touch after resize must match normalized mouse position');
    console.log(`C5 pass: 800×600 to 390×844, tap advanced pointer count ${beforeTap} to ${count}`);
    assert.deepEqual(await gridPixel(60, 365), firstFrame, 'C8: the blank corner is outside the angled floor');
    const unselectedBoard = await canvas.screenshot();
    const touchCell = await gridPixel(...portrait.select);
    await page.touchscreen.tap(...portrait.select);
    const touchHighlight = await gridPixel(...portrait.select);
    assert.notDeepEqual(touchHighlight, touchCell, 'C8: tap must highlight the pressed cell after resize');
    assert.deepEqual(touchHighlight, mouseHighlight, 'C8: mouse and touch must use the same highlight');
    await page.screenshot({ path: screenshot });
    // This point lies in the board's screen bounding box and outside its angled footprint.
    await page.touchscreen.tap(60, 365);
    assert.deepEqual(await gridPixel(...portrait.select), touchCell, 'C8: a blank corner must clear selection');
    assert.ok((await canvas.screenshot()).equals(unselectedBoard),
      'C8: a blank corner must leave the entire floor unselected');
    console.log(`C8 pass: mouse ${mouseCell} → ${mouseHighlight}, touch ${touchCell} → ${touchHighlight}, outside tap cleared`);

    const expectAp = async (count) => {
      assert.match(await page.locator('#status').textContent(), new RegExp(`\\bAP ${count}\\b`),
        `C9: the HUD must show AP ${count}`);
    };
    await page.setViewportSize({ width: 800, height: 600 });
    await checkViewport(800, 600);
    await expectAp(3);
    await page.screenshot({ path: join(root, 'build', `browser-scene-dpr-${deviceScaleFactor}.png`) });
    // @guard touch-release-after-viewport-change
    // THREAT: A held CSS point is reprojected to a different cell if the viewport shrinks.
    // PROVED-AGAINST: Unfixed movement build, where C9 showed AP 2 after releasing the held touch.
    // GAP: The gesture is emulated in Chromium. Physical orientation changes need device coverage.
    // ON-REAL-PATH: Headed npm run test:browser at DPR 1 and 2.
    await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [{ x: 216, y: 422, id: 1 }] });
    await page.setViewportSize({ width: 390, height: 844 });
    await checkViewport(390, 844);
    await touch('touchEnd');
    await expectAp(3);
    await page.setViewportSize({ width: 800, height: 600 });
    await checkViewport(800, 600);
    const unitPixel = await gridPixel(...landscape.start);
    const firstDestination = await gridPixel(...landscape.step);
    const distantCell = await gridPixel(...landscape.distant);
    assert.notDeepEqual(unitPixel, firstDestination, 'C9: the unit has a distinct marker');
    assert.notDeepEqual(firstDestination, distantCell, 'C9: a reachable cell is tinted');
    await page.mouse.click(396, 257);
    await expectAp(3);
    assert.deepEqual(await gridPixel(...landscape.start), unitPixel, 'C9: pressing the visible unit cannot move it');
    await page.mouse.click(...landscape.step);
    await expectAp(2);
    assert.deepEqual(await gridPixel(...landscape.step), unitPixel, 'C9: the unit moved to the clicked cell');
    assert.notDeepEqual(await gridPixel(...landscape.start), unitPixel, 'C9: the unit left its original cell');
    await page.mouse.click(...landscape.distant);
    await expectAp(2);
    assert.deepEqual(await gridPixel(...landscape.step), unitPixel, 'C9: a distant click cannot move the unit');

    await page.setViewportSize({ width: 390, height: 844 });
    await checkViewport(390, 844);
    const [touchX, touchY] = portrait.step;
    const firstContact = { x: touchX, y: touchY, id: 1 };
    const secondContact = { x: 300, y: 530, id: 2 };
    await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [firstContact] });
    await expectAp(2);
    await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [firstContact, secondContact] });
    await touch('touchEnd');
    await expectAp(2);
    assert.deepEqual(await gridPixel(...portrait.moving), unitPixel, 'C9: adding a second contact cancels movement');

    await page.touchscreen.tap(...portrait.step);
    await expectAp(1);
    assert.deepEqual(await gridPixel(...portrait.step), unitPixel, 'C9: the unit moved to the first tapped cell');
    await page.touchscreen.tap(...portrait.last);
    await expectAp(0);
    assert.deepEqual(await gridPixel(...portrait.last), unitPixel, 'C9: the last action point allows a step');
    assert.deepEqual(await gridPixel(...portrait.empty), await gridPixel(...portrait.far),
      'C9: an adjacent cell at zero AP uses the same base color as a distant cell');
    await page.touchscreen.tap(...portrait.empty);
    await expectAp(0);
    assert.deepEqual(await gridPixel(...portrait.last), unitPixel, 'C9: the unit remains in place at zero AP');
    await page.screenshot({ path: join(root, 'build', `browser-movement-dpr-${deviceScaleFactor}.png`) });
    console.log('C9 pass: AP 3 → 2 → 1 → 0. Distant press, staggered touch, and resize during touch preserved position');

    await page.setViewportSize({ width: 800, height: 600 });
    await page.reload({ waitUntil: 'load' });
    await page.waitForFunction(() => document.querySelector('#status')?.dataset.state === 'ready');
    await checkViewport(800, 600);
    await expectAp(3);
    const freshUnit = await gridPixel(...landscape.start);
    const intermediate = await gridPixel(...landscape.step);
    assert.notDeepEqual(await gridPixel(357, 300), intermediate, 'C10: blocked terrain is visible');
    await page.mouse.click(357, 300);
    await expectAp(3);
    await page.mouse.click(314, 321);
    await expectAp(3);
    assert.deepEqual(await gridPixel(...landscape.start), freshUnit, 'C10: blocked and over-budget presses preserve position');
    await page.touchscreen.tap(400, 321);
    await expectAp(1);
    assert.deepEqual(await gridPixel(400, 321), freshUnit, 'C10: a two-step route reaches the pressed cell');
    assert.notDeepEqual(await gridPixel(...landscape.step), intermediate, 'C10: the intermediate path cell shows a route trace');
    await page.screenshot({ path: join(root, 'build', `browser-path-dpr-${deviceScaleFactor}.png`) });
    console.log('C10 pass: blocked and over-budget destinations preserved AP 3. Two-step route left AP 1');

    // Keep temporary CDP overrides after the ordinary DPR-1 cases.
    if (deviceScaleFactor === 1) {
      await page.reload({ waitUntil: 'load' });
      await page.waitForFunction(() => document.querySelector('#status')?.dataset.state === 'ready');
      await checkViewport(800, 600);
      await page.evaluate(() => new Promise(resolve => {
        document.getElementById('render-fps').value = '0.1';
        requestAnimationFrame(() => requestAnimationFrame(resolve));
      }));
      await page.setViewportSize({ width: 390, height: 844 });
      await page.mouse.move(195, 633);
      await corePoint(195, 633, 390, 844);
      await page.mouse.click(...portrait.moving);
      await expectAp(2);
      assert.equal(await canvas.evaluate(element => element.height), 600, 'the input ran before the resized canvas was drawn');
      await page.locator('#render-fps').evaluate(element => { element.value = ''; });
      await checkViewport(390, 844);
      assert.deepEqual(await gridPixel(...portrait.moving), freshUnit, 'the rendered unit shows the already committed move');
      console.log('Render-independent input pass: resize and movement completed while the render was capped at 0.1 FPS.');
      await page.setViewportSize({ width: 800, height: 600 });

      for (const dpr of [1.25, 1]) {
        await cdp.send('Emulation.setDeviceMetricsOverride', { width: 800, height: 600, deviceScaleFactor: dpr, mobile: false });
        await page.waitForFunction(expected => Math.abs(window.devicePixelRatio - expected) < 1e-6, dpr);
        await checkViewport(800, 600, dpr);
        await page.mouse.move(400, 300);
        await corePoint(400, 300, 800, 600);
      }
      console.log('Live DPR pass: backing resized at fixed 800×600 CSS viewport');
    }
    assert.deepEqual(consoleLines.filter(line => /^(?:error|pageerror):|\[KR\] WebGPU error/.test(line)), []);
    console.log('C1 pass: WebGPU ready, scene rendered, no browser or WebGPU errors');
    console.log(`screenshot: ${screenshot}`);
    return { mouse: mousePosition, touch: touchPosition };
  } finally {
    console.log('console:\n' + consoleLines.join('\n'));
    await context.close();
  }
}
