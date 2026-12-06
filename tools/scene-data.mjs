import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { join } from 'node:path';

const checkout = join(import.meta.dirname, '..', 'upstream');
const revision = 'ae9231708a0c5e375c67e3bd4615c59fe113cb11';

// Read bytes from the pinned tree so Windows checkout filters cannot change a scene input.
export function readSceneAsset(path, expectedDigest) {
  const buffer = execFileSync('git', ['--no-replace-objects', '-C', checkout, 'show', `${revision}:Complete/${path}`],
    { maxBuffer: 32 * 1024 * 1024 });
  if (expectedDigest && createHash('sha256').update(buffer).digest('hex') !== expectedDigest) {
    throw new Error(`Unexpected bytes for ${path}`);
  }
  return buffer;
}

export const terrainTextures = {
  1716: '776dee48cfdc84834a589fde3b1d28468b5b8614e8c9bde5b6b34584f354a0e2',
  1913: '9fd171acbef0ae3ed45f81d6abaea9655c5cb67ee75f08026f4f20994078897a',
  1971: 'b5a9d8217732b64cb059724bb9e700e1960c8ac9cf9d3897bd52e200e2b70466',
};
