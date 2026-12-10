// Open the delivered standalone file and exercise the same squares and links as the owner.
import assert from 'node:assert/strict';
import { existsSync, readFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { gunzipSync } from 'node:zlib';
import { tools } from '../tools/toolchain.mjs';

const root = resolve(import.meta.dirname, '..');
const path = resolve(root, 'reports/port-map/index.html');
const url = pathToFileURL(path).href;
const html = readFileSync(path, 'utf8');
const encoded = html.match(/<script id="payload"[^>]+>([^<]+)/)[1];
const data = JSON.parse(gunzipSync(Buffer.from(encoded, 'base64')));
const keys = new Set(data.rows.map(row => row[0]));
assert.equal(keys.size, data.rows.length);
for (const [key, , , title, description, , related] of data.rows) {
  assert.ok(title.trim() && description.trim(), key);
  for (const id of related) assert.ok(keys.has(id), id);
}
for (const [key, [status, reports]] of Object.entries(data.facts)) {
  assert.ok(keys.has(key) && [0, 1, 2].includes(status), key);
  for (const index of reports) assert.ok(existsSync(resolve(root, data.proofs[index][2])), key);
}

const { chromium } = createRequire(import.meta.url)(tools.playwright);
const browser = await chromium.launch({ channel: 'chromium', headless: process.env.KR_BROWSER_HEADED !== '1' });
try {
  const page = await browser.newPage({ viewport: { width: 1440, height: 900 } });
  const errors = [];
  page.on('pageerror', error => errors.push(error.message));
  await page.goto(url);
  await page.locator('#tiles button').first().waitFor();
  const tabs = page.locator('#tabs button');
  for (let index = 0; index < data.scopes.length; index++) {
    await tabs.nth(index).click();
    const tile = page.locator('#tiles button').last();
    const key = await tile.getAttribute('data-key');
    await tile.click();
    assert.equal(decodeURIComponent(new URL(page.url()).hash.slice(1)), key);
    if (await page.locator('#next').isEnabled()) {
      await page.locator('#next').click();
      assert.notEqual(await page.locator('#tiles button').first().getAttribute('data-key'), key);
      await page.locator('#prev').click();
    }
  }
  await page.locator('#search').fill('Main/Camera.cpp');
  await page.locator('[data-key="r:Main/Camera.cpp"]').click();
  assert.ok(await page.locator('#card a[href*="camera_controls.md"]').isVisible());
  await page.goto(url + '#' + encodeURIComponent('db:TemplVariants/6213'));
  await page.locator('#card a[href*="Scripts%2F95"]').click();
  await page.waitForFunction(() => document.querySelector('#card h2').textContent.includes('Scripts 95'));
  await tabs.nth(1).click();
  for (const [state, color] of ['r', 'y', 'g'].entries()) {
    await page.locator('#state').selectOption(String(state));
    const tile = page.locator('#tiles button').first();
    if (data.rows.some(row => row[1] === 1 && (data.facts[row[0]]?.[0] ?? 0) === state)) {
      assert.equal(await tile.getAttribute('class'), 'tile ' + color);
      await tile.click();
    } else assert.equal(await tile.count(), 0);
  }
  await page.setViewportSize({ width: 390, height: 844 });
  await tabs.first().click();
  await page.locator('#tiles button').nth(3).click();
  assert.equal(await page.evaluate(() => document.documentElement.scrollWidth > innerWidth), false);
  await page.locator('#search').fill('NO_MATCH_xyz9741');
  await page.waitForFunction(() => document.querySelector('#tiles').children.length === 0);
  assert.deepEqual(errors, []);
  console.log(`Pass: ${keys.size} described cards, ${data.scopes.length} sections, color filters, source reports, related cards, search, pagination and mobile layout.`);
} finally {
  await browser.close();
}
