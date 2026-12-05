// Drive one FileIO case as a native process under CTest.
// [TESTED: 2026-12-06 · native CTest and shared Chromium expectations · testcases/reports/2026-12-06_port_wasm.md]
import { spawnSync } from 'node:child_process';
import { mkdtempSync, rmSync, rmdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { fileioFixture, verifyFileio } from './cases.mjs';

const [exe, testCase] = process.argv.slice(2);
const fixture = fileioFixture(testCase);
const directory = mkdtempSync(join(process.cwd(), 'kr-fileio-'));
const path = join(directory, 'probe.res');
try {
  if (fixture) writeFileSync(path, fixture);
  const result = spawnSync(exe, [path], { encoding: 'utf8', timeout: 30_000 });
  if (result.error) throw result.error;
  console.log(verifyFileio(testCase, result));
} finally {
  if (fixture) rmSync(path, { force: true });
  rmdirSync(directory);
}
