import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { mkdirSync, mkdtempSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';

const root = resolve(import.meta.dirname, '..');
const revision = '37357c5bdd414737d0b6f7825fb3d09d4e32a42b';
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
export function stageStance() {
  const dir = join(root, 'build/port-stance');
  mkdirSync(dir, { recursive: true });
  const runDir = mkdtempSync(join(dir, 'run-'));
  const sources = {};
  function extract(name, patterns) {
    const bytes = execFileSync('git', ['--no-replace-objects', '-C', join(root, 'Silent-Storm-Reconstruction'),
      'show', `${revision}:Main/${name}`]);
    const snippets = patterns.map(pattern => {
      const matches = [...bytes.toString('latin1').matchAll(pattern)];
      assert.equal(matches.length, 1, name + ' ' + pattern);
      return matches[0][0];
    });
    sources[name] = { sha256: sha(bytes), retained: snippets.map(s => sha(Buffer.from(s, 'latin1'))) };
    return snippets.join('\n');
  }
  const actions = extract('RPGUnitInfo.h', [/^enum EAction\b[^\n]*\n\{[\s\S]*?^\};/gm]);
  const poses = extract('aiPosition.h', [/^enum EPose\b[^\n]*\n\{[\s\S]*?^\};/gm]);
  const cheats = extract('rpgCheatConstants.h', [/const int\s+CHEAT_[\s\S]*?;/g]);
  const perk = extract('rpgPerkConstants.h', [/const int N_PERK_CHEAP_CHANGE_POSE\s*=\s*\d+;/g]);
  const skill = extract('RPGUnit.h', [
    /^\s*const CDynamicSkill& operator -= \( int n \) \{[^\n]+/gm,
    /^\s*operator int \(\) const \{[^\n]+/gm,
  ]);
  const unitCheat = extract('RPGUnit.cpp', [/^bool CUnit::IsCheatEnabled\([^\n]*\n\{[\s\S]*?^\}/gm])
    .replace('CUnit::', 'RPGUnit::').replace('int nCheat )', 'int nCheat ) const');
  const rpg = extract('RPGUnitMission.cpp', [
    /^\treturn pAP \? pAP->nAP : 0;$/gm,
    /^void CUnitMission::SpendAP\([^\n]*\n\{[\s\S]*?^\}/gm,
    /^bool CUnitMission::CanSpendAP\([^\n]*\n\{[\s\S]*?^\}/gm,
    /^\t\tcase AC_POSE_CRAWL:\n\s*case AC_POSE_CROUCH:[\s\S]*?^\t\t\}/gm,
  ]);
  const stanceStart = rpg.indexOf('\t\tcase AC_POSE_CRAWL:');
  const spendStart = rpg.indexOf('void CUnitMission::SpendAP');
  const mode = extract('wDumbUnit.cpp', [
    /^bool CDumbUnitServer::CanSpendAP\([^\n]*\n\{[\s\S]*?^\}/gm,
    /^void CDumbUnitServer::SpendAP\([^\n]*\n\{[\s\S]*?^\}/gm,
  ]);
  const methods = `${unitCheat}\n${rpg.slice(spendStart, stanceStart)}
int CUnitMission::GetActionAP(NAI::EPose curPose, EAction action) const {
    switch(action) {
${rpg.slice(stanceStart)}
    default: return 0;
    }
}
${mode}
`;
  for (const [name, content] of Object.entries({
    declarations: ['namespace NAI {', poses, '}', actions, cheats, perk].join('\n'), skill, methods,
    record: rpg.slice(0, spendStart),
  })) writeFileSync(join(runDir, `stance-native-${name}.inl`), Buffer.from(content, 'latin1'));
  writeFileSync(join(runDir, 'sources.json'), JSON.stringify({ revision, sources }, null, 2) + '\n');
  return { runDir, staged: runDir };
}
