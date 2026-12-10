// Photograph the same offline map in both languages for the bilingual project README.
import assert from 'node:assert/strict';
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { tools } from './toolchain.mjs';

const root = resolve(import.meta.dirname, '..');
const map = join(root, 'reports', 'port-map');
const output = join(root, 'docs', 'port-map');
const translations = JSON.parse(readFileSync(join(map, 'readme-en.json'), 'utf8'));
const { chromium } = createRequire(import.meta.url)(tools.playwright);
const browser = await chromium.launch({ channel: 'chromium', headless: true });

async function localizeCapture(page) {
  await page.evaluate(dictionary => {
    const pairs = Object.entries(dictionary).sort((a, b) => b[0].length - a[0].length);
    const translate = text => {
      for (const [from, to] of pairs) text = text.replaceAll(from, to);
      return text.replace(/(\d)[\u00a0\u202f](?=\d{3}\b)/g, '$1,');
    };
    document.documentElement.lang = 'en';
    const main = document.querySelector('main');
    const walker = document.createTreeWalker(main, NodeFilter.SHOW_TEXT);
    while (walker.nextNode()) {
      if (!walker.currentNode.parentElement.closest('details')) {
        walker.currentNode.textContent = translate(walker.currentNode.textContent);
      }
    }
    const search = main.querySelector('input[type="search"]');
    search.placeholder = translate(search.placeholder);
    // Future cards with new owner-facing text must acquire a translation before publication.
    const visible = [main.innerText, search.placeholder,
      ...[...main.querySelectorAll('select')].map(select => select.selectedOptions[0].text)];
    for (const text of visible) {
      if (/[\u0400-\u04ff]/.test(text)) throw Error('Missing English translation: ' + text.split('\n').filter(line => /[\u0400-\u04ff]/.test(line)).join(' | '));
    }
  }, translations);
}

try {
  const shots = new Map();
  for (const language of ['ru', 'en']) {
    for (const view of ['gameplay', 'lua']) {
      const page = await browser.newPage({ viewport: { width: 1280, height: 1100 }, deviceScaleFactor: 1 });
      try {
        await page.goto(pathToFileURL(join(map, 'index.html')).href);
        await page.locator('#tiles button').first().waitFor();
        if (view === 'lua') {
          await page.getByRole('button', { name: /^Код Reconstruction/ }).click();
          await page.locator('#group').selectOption('Script');
          await page.locator('[data-key="r:Script/lparser.cpp"]').click();
        }
        await page.addStyleTag({ content: `
          main {padding: 20px 24px 12px}
          main > details {display:none}
          .layout {grid-template-columns: minmax(0, 3fr) minmax(275px, 1fr); gap:16px}
          .tiles.mechanics {grid-template-columns: repeat(6, minmax(0,1fr)); gap:6px}
          .mechanics .tile {padding:9px}
          aside {position:static;max-height:none}
        ` });
        const selected = view === 'lua' ? 'r:Script/lparser.cpp' : 'mechanic:camera';
        assert.equal(await page.locator('#tiles [aria-pressed="true"]').getAttribute('data-key'), selected);
        if (language === 'en') await localizeCapture(page);
        await page.mouse.move(0, 0);
        await page.evaluate(() => document.fonts.ready);
        const image = await page.locator('main').screenshot({ animations: 'disabled' });
        shots.set(`${view}-${language}.png`, image);
      } finally {
        await page.close();
      }
    }
  }
  mkdirSync(output, { recursive: true });
  for (const [name, bytes] of shots) {
    writeFileSync(join(output, name), bytes);
    console.log(`${name}: ${bytes.length} bytes`);
  }
} finally {
  await browser.close();
}
