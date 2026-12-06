import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { mkdirSync, mkdtempSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';

const root = resolve(import.meta.dirname, '..');
const revision = '37357c5bdd414737d0b6f7825fb3d09d4e32a42b';
export function stageSavedScene() {
  const dir = join(root, 'build', 'port-saved-scene');
  mkdirSync(dir, { recursive: true });
  const staged = mkdtempSync(join(dir, 'run-'));
  const blob = execFileSync('git', ['--no-replace-objects', '-C', join(root, 'Silent-Storm-Reconstruction'), 'show',
    revision + ':FileIO/Cruncher.cpp']);
  const source = blob.toString('latin1').replaceAll('\r\n', '\n');
  const ranges = [
    ['saved-compression.inl', /^static int ReadMatchLength\([\s\S]*?^static unsigned int ReadMatchDistance\([\s\S]*?^\}\n/gm],
    ['saved-unpack-loop.inl', /(?<=data\.LockWrite\( dst, nLeft \);\n\n)\twhile \( nLeft > 0 \)[\s\S]*?^\t\}\n/gm],
  ];
  const retained = [];
  for (const [file, pattern] of ranges) {
    const matches = [...source.matchAll(pattern)];
    assert.equal(matches.length, 1, file);
    const original = matches[0][0];
    let text = original;
    if (file === 'saved-unpack-loop.inl') {
      const line = 'unsigned int dist = ReadMatchDistance( in );';
      assert.equal(text.split(line).length, 2);
      text = text.replace(line, line + '\n\t\t\trequire((dist & 0x3ffU) <= data.bytes.size());');
    }
    writeFileSync(join(staged, file), text, 'latin1');
    retained.push({ file, sha256: createHash('sha256').update(original, 'latin1').digest('hex') });
  }
  writeFileSync(join(staged, 'sources.json'), JSON.stringify({ revision, path: 'FileIO/Cruncher.cpp',
    sha256: createHash('sha256').update(blob).digest('hex'), retained,
    rules: ['bound input reads and match history in the retained unpack loop'] }, null, 2) + '\n');
  return staged;
}
