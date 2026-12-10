import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { mkdirSync, mkdtempSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';

const root = resolve(import.meta.dirname, '..');
const revision = '37357c5bdd414737d0b6f7825fb3d09d4e32a42b';
const hash = bytes => createHash('sha256').update(bytes).digest('hex');
export function stageNativeProjection() {
  const base = join(root, 'build/port-native-projection');
  mkdirSync(base, { recursive: true });
  const runDir = mkdtempSync(join(base, 'run-'));
  const sources = {};
  function retain(path, patterns) {
    const bytes = execFileSync('git', ['--no-replace-objects', '-C', join(root, 'Silent-Storm-Reconstruction'), 'show', revision + ':' + path]);
    const text = bytes.toString('latin1').replaceAll('\r\n', '\n');
    const parts = patterns.map(pattern => {
      const hits = [...text.matchAll(pattern)];
      assert.equal(hits.length, 1, path + ' ' + pattern);
      return hits[0][0];
    });
    sources[path] = { sha256: hash(bytes), retained: parts.map(s => hash(Buffer.from(s, 'latin1'))) };
    return parts.join('\n');
  }
  const func = s => new RegExp('^' + s + '[^\\n]*\\n\\{[\\s\\S]*?^\\}', 'gm');
  const generated = [
    retain('Misc/Tools.h', [/^const double PI = [^\n]*$/gm, /^inline float ToRadian\( const float angle \)[^\n]*$/gm]),
    retain('Misc/Geom.h', [func('inline bool SHMatrix::HomogeneousInverse'), func('inline void CQuat::FromAngleAxis'),
      func('inline CQuat::CQuat\\( float fAngle, const CVec3'), func('inline void CQuat::DecompEulerMatrix'),
      func('inline const CQuat operator\\*\\( const CQuat'), func('inline void CQuat::GetYAxis'), func('inline void CQuat::GetXAxis')]),
    retain('Main/Transform.h', [func('inline void MultiplyF43')]),
    retain('Main/Transform.cpp', [func('void MakeMatrix\\( SHMatrix \\*pRes, float fpTangazh, float fpRiskanie'),
      func('void CTransformStack::SetCamera'), func('void CTransformStack::MakeProjective\\( float'),
      func('void CTransformStack::MakeProjective\\( const CVec2')]),
    retain('Main/Camera.cpp', [func('CVec3 CCamera::GetForwardDir'), func('CVec3 CCamera::GetStrafeDir'), func('CVec3 CCamera::GetCP'),
      func('SHMatrix CCamera::GetPos'), func('void CBaseCamera::GetTransform'), func('static float Accelerate'),
      /^static void ApplySoftDelta\([^\{]+\{[\s\S]*?^\}/gm, func('float CCamera::GetAccelerationFactor')]),
  ].join('\n');
  const output = Buffer.from(generated + '\n', 'latin1');
  writeFileSync(join(runDir, 'mission-projection-native.inl'), output);
  writeFileSync(join(runDir, 'sources.json'), JSON.stringify({ revision, sources, outputSha256: hash(output) }, null, 2) + '\n');
  return { runDir, staged: runDir };
}
