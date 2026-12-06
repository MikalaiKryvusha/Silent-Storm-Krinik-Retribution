// Stage matrix/quaternion operations used by GBind::Recalc directly from pinned source.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { mkdirSync, mkdtempSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';

const root = resolve(import.meta.dirname, '..');
const revision = '37357c5bdd414737d0b6f7825fb3d09d4e32a42b';
const sha = bytes => createHash('sha256').update(bytes).digest('hex');

export function stageActorPose() {
  const base = join(root, 'build', 'port-actor-pose');
  mkdirSync(base, { recursive: true });
  const runDir = mkdtempSync(join(base, 'run-'));
  const receipts = {};
  function extract(source, patterns) {
    const bytes = execFileSync('git', ['--no-replace-objects', '-C', join(root, 'Silent-Storm-Reconstruction'),
      'show', `${revision}:${source}`]);
    const retained = patterns.map(pattern => {
      const matches = [...bytes.toString('latin1').matchAll(pattern)];
      assert.equal(matches.length, 1, source + ' ' + pattern);
      return matches[0][0];
    });
    receipts[source] = { sha256: sha(bytes), retained: retained.map(s => sha(Buffer.from(s, 'latin1'))) };
    return retained.join('\n');
  }
  const definitions = [
    /^const float FP_QUAT_EPSILON = [^\n]+$/gm,
    /^inline void CQuat::Slerp\([^\n]*\n\{[\s\S]*?^\}/gm,
    /^inline void CQuat::DecompEulerMatrix\([^\n]*\n\{[\s\S]*?^\}/gm,
    /^inline void MakeMatrix\( SHMatrix \*pMatrix, const CVec3 &pos, const CQuat &rot \)\s*\n\{[\s\S]*?^\}/gm,
    /^inline void Multiply\( SHMatrix \*p, const SHMatrix &a, const SHMatrix &b \)\s*\n\{[\s\S]*?^\}/gm,
  ];
  const math = extract('Misc/Geom.h', definitions);
  const keys = extract('Main/GAnimation.cpp', [
    /^\tfloat val = fPart \* fLength;\n\tint nKey = \(int\)val;\n\tval = val - nKey;/gm,
    /^\tint nKey1 = nKey \* nGroupBones \+ j;[\s\S]*?^\t\}(?=\n\n\tSBonePose key1, key2;)/gm,
  ]);
  const bind = extract('Main/GBind.cpp', [
    /^\tfor \( int i = 0; i < nBinds; \+\+i \)\n\t\{\n\t\tif \( pose\[i\]\.nParent >= 0 \)[\s\S]*?^\t\}/gm,
  ]);
  const generated = `${math}
inline KeyPair sampleKeys(float fLength, float fPart, int nGroupBones, int j) {
    int nLength = (int)fLength;
${keys}
    return {nKey1, nKey2, val};
}
inline void bindPose(const std::vector<NativePose>& pose, const std::vector<SHMatrix>& invBindsWithScale,
                     std::vector<SHMatrix>& value, SHMatrix* head) {
    SHMatrix m;
    int nBinds = static_cast<int>(value.size());
    std::vector<SHMatrix> global(value.size());
${bind}
    if (head) *head = global[12];
}
`;
  const bytes = Buffer.from(generated, 'latin1');
  writeFileSync(join(runDir, 'actor-pose-native.inl'), bytes);
  writeFileSync(join(runDir, 'sources.json'), JSON.stringify({
    revision, sources: receipts, stagedSha256: sha(bytes),
    contracts: ['Main/GAnimFormat.h', 'Main/GAnimFormat.cpp', 'Main/GAnimBase.cpp',
      'Main/GAnimation.cpp', 'Main/GSkeleton.cpp', 'Main/GBind.cpp'],
  }, null, 2) + '\n');
  return { runDir, staged: runDir };
}
