import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
import {mkdirSync, readFileSync, writeFileSync} from 'node:fs';
import {join, resolve} from 'node:path';
import {stageReconstruction} from './stage-reconstruction.mjs';

const root = resolve(import.meta.dirname, '..');
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
export function stageSceneScript() {
  const lua = stageReconstruction(
      'lua', ['port/lua-probe/CMakeLists.txt', 'port/lua-probe/lua-compat.h', 'port/fileio-probe/compat.h']);
  const {revision, origin} = JSON.parse(readFileSync(join(lua.runDir, 'sources.json')));
  const staged = join(lua.runDir, 'scene-script-source');
  function prepare(dir) {
    mkdirSync(dir, {recursive: true});
    const sources = [];
    function original(path, pattern) {
      const bytes = execFileSync('git', [
        '--no-replace-objects', '-C', join(root, 'Silent-Storm-Reconstruction'), 'show', revision + ':' + path
      ]);
      const text = bytes.toString('latin1'), matches = [...text.matchAll(pattern)];
      assert.equal(matches.length, 1, path);
      const snippet = matches[0][0];
      sources.push({
        path,
        upstreamSha256: sha(bytes),
        line: text.slice(0, matches[0].index).split('\n').length,
        retainedSha256: sha(Buffer.from(snippet, 'latin1'))
      });
      return snippet;
    }
    const globals = original(
        'Main/rpgGlobal.h',
        /^\tvoid SetGlobalVar\([^\n]*\n\tstring GetGlobalVar\([^\n]*\n\t\{[\s\S]*?^\t\}\n/gm);
    const rpg = original('Main/RPGObject.cpp', /^void CObject::SetDestroyStage\([^\n]*\n\{[\s\S]*?^\}\n/gm);
    writeFileSync(join(dir, 'global-vars.inc'), globals, 'latin1');
    writeFileSync(join(dir, 'rpg-stage.inc'), rpg, 'latin1');
    const zones = [
      original('Main/scFlowChartItems.cpp', /^int CScenarioZone::GetDefaultTemplateID\(\)\n\{[\s\S]*?^\}\n/gm),
      original('Main/scFlowChart.cpp', /^CScenarioZone \*CScenarioFlowChartBase::GetZoneByDBZone\([^\n]*\n\{[\s\S]*?^\}\n/gm),
      original('Main/scScenarioTracker.cpp', /^CScenarioZone\* CScenarioTracker::GetZoneByDBZone\([^\n]*\n\{[\s\S]*?^\}\n/gm),
    ];
    writeFileSync(join(dir, 'intro-zone-native.inc'), zones.join('\n'), 'latin1');
    const goal = original('Main/scFlowChartItems.cpp', /^CScenarioGoal::CScenarioGoal\([^\n]*\n\{[\s\S]*?^\}\n/gm);
    const task = original('Main/scFlowChartItems.h', /^\tCScenarioTask\( NDb::CScenarioTask [^\n]*\n/gm);
    const states = original('Main/scFlowChartItems.h', /^enum ETaskState\n\{[\s\S]*?^\};\n/gm);
    const tags = original('DBFormat/DataScenario.h', /^enum ETaskTag\n\{[\s\S]*?^\};\n/gm);
    const importTag = original('DBFormat/DataScenario.cpp', /^\tif \( szTag == "Find item" \)[\s\S]*?^\telse\n\t\teTag = TT_FIND_ITEM;\n/gm);
    writeFileSync(join(dir, 'intro-goal-native.inc'), goal, 'latin1');
    writeFileSync(join(dir, 'intro-task-native.inc'), task, 'latin1');
    writeFileSync(join(dir, 'intro-goal-states.inc'), states, 'latin1');
    writeFileSync(join(dir, 'intro-task-tags.inc'), tags, 'latin1');
    writeFileSync(join(dir, 'intro-import-tag.inc'), importTag, 'latin1');
    const adapters = [
      'port/scene-script/CMakeLists.txt', 'port/scene-script/scene-script.h',
      'port/scene-script/scene-script.cpp', 'port/scene-script/intro-campaign.cpp', 'port/scene-script/intro-campaign.h',
      'port/scene-script/probe.cpp', 'tools/export-scene-script.py',
      'tools/test-scene-script.mjs', 'tools/stage-scene-script.mjs', 'tools/native_save.py'
    ];
    return {
      origin,
      revision,
      sources,
      adapters: adapters.map(name => ({name, sha256: sha(readFileSync(join(root, name)))}))
    };
  }
  const receipt = prepare(staged);
  assert.deepEqual(prepare(join(lua.runDir, 'scene-script-repeat')), receipt);
  writeFileSync(join(lua.runDir, 'scene-script-sources.json'), JSON.stringify(receipt, null, 2) + '\n');
  return {runDir: lua.runDir, staged, luaStaged: lua.staged};
}
