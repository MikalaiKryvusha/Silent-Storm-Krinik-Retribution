// Share the authored archive cases and result assertions between Win32 and Chromium.
// [TESTED: 2026-12-06 · four Win32 and Chromium archive cases · testcases/reports/2026-12-06_port_wasm.md]
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';

const archive = Buffer.from(
  '218993951c0000004b52494e494b2d504f52542d50524f42452d563104080100' +
  '0000014801200108430000000210080000001400000002200108430000000210' +
  '350afbdf0985dd0100000200', 'hex');
const sha256 = bytes => createHash('sha256').update(bytes).digest('hex');
assert.equal(sha256(archive), 'e5361fcdd1040e61468158379bbe5edf5465e9940ae32ee6eec58b2576ea1425');

const expectations = {
  fileio_record: { digest: 'bb6a02afe8caddb5fdd61be04b094c28ebd066644cca66accf98d440b55fab45' },
  fileio_missing: { status: 2, diagnostic: 'package missing' },
  fileio_bad_signature: { status: 3, diagnostic: 'invalid package' },
  fileio_payload_control: { digest: sha256(Buffer.from('JRINIK-PORT-PROBE-V1')) },
};

export const fileioCases = Object.keys(expectations);

export function fileioFixture(name) {
  assert.ok(Object.hasOwn(expectations, name), `Unknown FileIO case: ${name}`);
  if (name === 'fileio_missing') return undefined;
  const fixture = Buffer.from(archive);
  if (name === 'fileio_bad_signature') fixture[0] ^= 1;
  if (name === 'fileio_payload_control') fixture[8] ^= 1;
  return fixture;
}

export function verifyFileio(name, { status, stdout, stderr }) {
  assert.ok(Object.hasOwn(expectations, name), `Unknown FileIO case: ${name}`);
  const expected = expectations[name];
  const error = stderr.trim();
  assert.equal(status, expected.status ?? 0, error);
  assert.equal(error, expected.diagnostic ?? '');
  if (expected.diagnostic) {
    assert.equal(stdout, '');
    return `exit=${status} ${error}`;
  }

  const record = /^id=67 bytes=20 data=([0-9a-f]{40})$/.exec(stdout.trim());
  assert.ok(record, stdout);
  const digest = sha256(Buffer.from(record[1], 'hex'));
  assert.equal(digest, expected.digest);
  return `id=67 bytes=20 sha256=${digest}`;
}
