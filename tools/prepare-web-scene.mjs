// Local Entrance build inputs. The published source tree contains no baked game data.
import { execFileSync, spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { copyFileSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { stageReconstruction } from './stage-reconstruction.mjs';
import { readSceneAsset, terrainTextures } from './scene-data.mjs';
import { stageActorGeometry } from './stage-actor-geometry.mjs';
import { prepareNativeSquad } from './prepare-native-squad.mjs';
import { bakeNativeHead } from './bake-native-head.mjs';
import { stageActorPose } from './stage-actor-pose.mjs';
import { stageStance } from './stage-stance.mjs';
import { stageTerrainHoles } from './stage-terrain-holes.mjs';
import { stageNativeProjection } from './stage-native-projection.mjs';
import { stageSceneScript } from './stage-scene-script.mjs';
import { stageSavedScene } from './stage-saved-scene.mjs';

const root = resolve(import.meta.dirname, '..');
const partyNames = { Fritz: 'Фриц', Rocco: 'Рокко', Klaus: 'Клаус' };

export function stageScenery(save, dir, variant = 3845) {
  const manifest = join(dir, 'props.json');
  execFileSync('python', ['-B', 'tools/export-native-props.py', save, manifest, '--variant', String(variant),
    '--instances', join(dir, 'instances.bin'), ...(variant === 3845 ? [] : ['--all-floors'])],
    { cwd: root, stdio: 'inherit' });
  const { materials, draws } = JSON.parse(readFileSync(manifest, 'utf8'));
  const files = new Set(draws.map(({ geometry, slot }) => `Geometries/${geometry + 65536 * slot}`));
  for (const { texture } of Object.values(materials)) files.add(`Textures/${texture}`);
  for (const file of files) {
    const output = join(dir, file);
    mkdirSync(dirname(output), { recursive: true });
    writeFileSync(output, readSceneAsset(file));
  }
  return [...files];
}

export function prepareWebScene(command, save, { requireActor = false } = {}) {
  const options = [];
  let nativeUi = '';
  if (command !== 'web') {
    const { runDir, staged } = stageReconstruction('terrain', ['platform/web/terrain_material.cpp',
      'port/terrain-texture/terrain-texture.cpp', 'port/terrain-texture/terrain-storage.h']);
    const ids = command === 'web-material' ? [1971] : Object.keys(terrainTextures);
    for (const id of ids) writeFileSync(join(runDir, String(id)), readSceneAsset('Textures/' + id, terrainTextures[id]));
    options.push(`-DKR_TERRAIN_SOURCE:PATH=${staged}`, `-DKR_TERRAIN_ASSETS:PATH=${runDir}`);
  }
  if (command === 'web-terrain') {
    const holesStage = stageTerrainHoles();
    const { runDir, meshStaged: staged } = holesStage;
    const layout = stageReconstruction('terrainLayout', ['port/terrain-layout/terrain-layout.cpp',
      'port/terrain-layout/layout-native.h', 'port/terrain-layout/terrain-spots.h',
      'port/terrain-layout/terrain-spots.cpp', 'port/terrain-layout/spot-native.h']);
    const grids = join(runDir, 'terrain');
    execFileSync('python', ['tools/export-native-terrain.py', save, grids], { cwd: root, stdio: 'inherit' });
    copyFileSync(save, join(grids, 'mission.sav'));
    options.push(`-DKR_SCENE_SAVE_SOURCE:PATH=${stageSavedScene()}`);
    const projection = spawnSync('python', ['-B', 'tools/export-native-projection.py', save, '--with-controls'],
      { cwd: root, encoding: 'utf8' });
    if (projection.error) throw projection.error;
    if (projection.status !== 0) throw new Error(projection.stderr);
    writeFileSync(join(grids, 'camera.txt'), projection.stdout);
    const { vertices, averageColor, tiles } = JSON.parse(readFileSync(join(grids, 'terrain.json'), 'utf8'));
    if (averageColor.dimensions.some((value, i) => value !== vertices[i])) {
      throw new Error('This viewer expects one native average color per height sample');
    }
    const entrance = tiles.sha256 === '3422212c8d77c6cfb9a01f5930464997ee6e15eaad6fb8ad3715909a0f8439a1';
    if (requireActor && !entrance) throw new Error('The saved terrain is not Entrance');
    let actorAssets = '';
    let squadFiles = [];
    let sceneScript = '';
    let sceneryAssets = '';
    let sceneryFiles = [];
    if (entrance) {
      sceneryAssets = join(runDir, 'scenery');
      sceneryFiles = stageScenery(save, sceneryAssets);
      const prepared = stageActorGeometry();
      options.push(`-DKR_ACTOR_SOURCE:PATH=${prepared.staged}`);
      sceneScript = join(runDir, 'script');
      execFileSync('python', ['-B', 'tools/export-scene-script.py', save, sceneScript], { cwd: root, stdio: 'inherit' });
      const script = JSON.parse(readFileSync(join(sceneScript, 'script.json'), 'utf8'));
      const code = readFileSync(join(sceneScript, 'entrance.lua'));
      if (createHash('sha256').update(code).digest('hex') !== '47d4e7e151f4be18a5518d4e6f61d93de67e05bc7ecdfaad5e1b1c5192c49877') {
        throw new Error('Unexpected Entrance startup script');
      }
      writeFileSync(join(sceneScript, 'objects.txt'), script.objects.map(o =>
        [o.name, o.classId, o.stage, o.maxStage, o.hp, o.maxHp].join(' ')).join('\n') + '\n');
      const vm = stageSceneScript();
      options.push(`-DKR_SCENE_SCRIPT_SOURCE:PATH=${vm.staged}`, `-DKR_LUA_SOURCE:PATH=${vm.luaStaged}`);
      const observed = spawnSync('python', ['-B', 'tools/export-native-actor.py', save,
        '--complete', join(root, 'upstream/Complete')], { cwd: root, encoding: 'utf8' });
      if (observed.error) throw observed.error;
      if (observed.status === 0) {
        const actor = JSON.parse(observed.stdout);
        actorAssets = join(runDir, 'actor');
        for (const [folder, ids] of Object.entries({ Geometries: [1793, 67329, 132865, 198401], Binds: [1793],
          Skeletons: [8], Animations: [687, 685, 661], Textures: [1882, 6761, 1884, 1885, 2176, 2198, 2197] })) {
          for (const id of ids) {
            const path = folder + '/' + id;
            const dest = join(actorAssets, path);
            mkdirSync(dirname(dest), { recursive: true });
            writeFileSync(dest, readSceneAsset(path));
          }
        }
        writeFileSync(join(actorAssets, 'placement.txt'), [...actor.position, actor.yawRadians, actor.clip, actor.progress].join(' ') + '\n');
        const s = actor.stance;
        writeFileSync(join(actorAssets, 'stance.txt'), [s.pose, s.currentAP, s.maxAP, +s.frozenToMax, +s.realTime,
          s.cheatFlags, +s.hasCheapPose, s.cheapPoseParameter, +s.baseCostPresent, s.baseCostAP].join(' ') + '\n');
        bakeNativeHead(join(actorAssets, 'Fritz'), prepared);
        const members = [{ ...actor, slot: 0 }];
        try {
          const squad = prepareNativeSquad(save, actorAssets, prepared);
          squadFiles = squad.files;
          members.push(...squad.members);
        } catch (error) {
          console.warn('Companion assets unavailable:', error.message);
        }
        options.push(`-DKR_ACTOR_POSE_SOURCE:PATH=${stageActorPose().staged}`, `-DKR_STANCE_SOURCE:PATH=${stageStance().staged}`);
        nativeUi = join(runDir, 'native-ui');
        const roster = members.map(({ name, slot, health, maxHealth }) => ({ name: partyNames[name] ?? name, slot, health, maxHealth }));
        execFileSync('python', ['-B', 'tools/prepare-mission-ui.py', join(root, 'upstream/Complete'), nativeUi,
          '--roster', JSON.stringify(roster)],
          { cwd: root, stdio: 'inherit' });
      } else if (requireActor) {
        throw new Error(`Cannot build playable Entrance: ${observed.stderr.trim()}`);
      } else {
        console.warn('Terrain-only build:', observed.stderr.trim());
      }
    }
    options.push(`-DKR_SCENERY_ASSETS:PATH=${sceneryAssets}`, `-DKR_SCENERY_FILES:STRING=${sceneryFiles.join(';')}`);
    options.push(`-DKR_ACTOR_ASSETS:PATH=${actorAssets}`);
    options.push(`-DKR_SQUAD_FILES:STRING=${squadFiles.join(';')}`);
    options.push(`-DKR_ENTRANCE_SCRIPT:PATH=${sceneScript}`);
    options.push(`-DKR_TERRAIN_MESH_SOURCE:PATH=${staged}`, `-DKR_TERRAIN_GRIDS:PATH=${grids}`,
      `-DKR_TERRAIN_LAYOUT_SOURCE:PATH=${layout.staged}`, `-DKR_TERRAIN_HOLES_SOURCE:PATH=${holesStage.staged}`,
      `-DKR_PROJECTION_SOURCE:PATH=${stageNativeProjection().staged}`);
  }
  return { options, nativeUi };
}
