// Check the standalone FileIO executable against the authored PkgBuilder fixture.
// [TESTED: 2026-12-06 · four Win32 cases and an unrelated-executable control · testcases/reports/2026-12-06_port_fileio.md]
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { mkdtempSync, rmSync, rmdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';

const [exe, testCase] = process.argv.slice(2);
const fixture = Buffer.from(
  '218993951c0000004b52494e494b2d504f52542d50524f42452d563104080100' +
  '0000014801200108430000000210080000001400000002200108430000000210' +
  '350afbdf0985dd0100000200', 'hex');
const sha256 = bytes => createHash('sha256').update(bytes).digest('hex');
assert.equal(sha256(fixture), 'e5361fcdd1040e61468158379bbe5edf5465e9940ae32ee6eec58b2576ea1425');

const directory = mkdtempSync(join(process.cwd(), 'kr-fileio-'));
const path = join(directory, 'probe.res');
const hasFile = testCase !== 'fileio_missing';
try {
  if (testCase === 'fileio_bad_signature') fixture[0] ^= 1;
  if (testCase === 'fileio_payload_control') fixture[8] ^= 1;
  if (hasFile) writeFileSync(path, fixture);
  const result = spawnSync(exe, [path], { encoding: 'utf8', timeout: 30_000 });
  if (result.error) throw result.error;
  const error = result.stderr.toString().trim();
  switch (testCase) {
    case 'fileio_record':
    case 'fileio_payload_control': {
      assert.equal(result.status, 0, error);
      assert.equal(error, '');
      const record = /^id=67 bytes=20 data=([0-9a-f]{40})$/.exec(result.stdout.trim());
      assert.ok(record, result.stdout);
      const expected = testCase === 'fileio_record'
        ? 'bb6a02afe8caddb5fdd61be04b094c28ebd066644cca66accf98d440b55fab45'
        : sha256(Buffer.from('JRINIK-PORT-PROBE-V1'));
      const digest = sha256(Buffer.from(record[1], 'hex'));
      assert.equal(digest, expected);
      console.log(`id=67 bytes=20 sha256=${digest}`);
      break;
    }
    case 'fileio_missing':
      assert.equal(result.status, 2);
      assert.equal(error, 'package missing');
      assert.equal(result.stdout, '');
      console.log(`exit=${result.status} ${error}`);
      break;
    case 'fileio_bad_signature':
      assert.equal(result.status, 3);
      assert.equal(error, 'invalid package');
      assert.equal(result.stdout, '');
      console.log(`exit=${result.status} ${error}`);
      break;
    default:
      assert.fail(`Unknown fixture case: ${testCase}`);
  }
} finally {
  if (hasFile) rmSync(path, { force: true });
  rmdirSync(directory);
}
