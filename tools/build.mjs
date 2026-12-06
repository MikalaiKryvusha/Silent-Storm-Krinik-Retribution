// Native and web builds for the vertical slice; all machine paths come from toolchain.mjs.
// [TESTED: 2026-11-21 · native/web build commands · testcases/reports/2026-11-21_browser_mvp.md]
import { execFileSync, spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { copyFileSync, readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { stageReconstruction } from './stage-reconstruction.mjs';

const root = resolve(import.meta.dirname, '..');
const command = process.argv[2] || 'check';

function run(tool, args, options = {}) {
  const result = spawnSync(tool, args, { cwd: root, stdio: 'inherit', ...options });
  if (result.error) throw result.error;
  if (result.status !== 0) process.exit(result.status || 1);
}

function checkCoreBoundary() {
  const forbidden = /#\s*include\s*[<"](?:emscripten|webgpu|windows\.h|Win32|d3d)/i;
  for (const entry of readdirSync(join(root, 'core'), { withFileTypes: true })) {
    if (!entry.isFile() || !/\.(?:h|hpp|cpp)$/.test(entry.name)) continue;
    const file = join(root, 'core', entry.name);
    if (forbidden.test(readFileSync(file, 'utf8'))) {
      console.error(`core platform boundary violated: ${file}`);
      process.exit(1);
    }
  }
  console.log('core platform boundary: OK');
}

if (command === 'check') {
  checkCoreBoundary();
} else if (command === 'native') {
  checkCoreBoundary();
  run(tools.cmake, ['-S', '.', '-B', 'build/native', '-A', 'Win32']);
  run(tools.cmake, ['--build', 'build/native', '--config', 'Debug']);
  run(tools.ctest, ['--test-dir', 'build/native', '-C', 'Debug', '--output-on-failure']);
} else if (['web', 'web-material', 'web-terrain'].includes(command)) {
  checkCoreBoundary();
  const output = join(root, 'build', command);
  const options = [];
  if (command === 'web-terrain') {
    if (process.argv.length !== 4) throw new Error('Usage: npm run build:web:terrain -- <native game.sav>');
    const { runDir, staged } = stageReconstruction('terrainMesh', ['port/terrain-mesh/terrain-mesh.cpp',
      'platform/web/terrain_view.cpp', 'tools/export-native-terrain.py']);
    const grids = join(runDir, 'terrain');
    run('python', ['tools/export-native-terrain.py', resolve(process.argv[3]), grids]);
    const { cells, vertices, averageColor } = JSON.parse(readFileSync(join(grids, 'terrain.json'), 'utf8'));
    if (averageColor.dimensions.some((value, i) => value !== vertices[i])) {
      throw new Error('This viewer expects one native average color per height sample');
    }
    writeFileSync(join(grids, 'cells.txt'), cells.join(' ') + '\n');
    options.push(`-DKR_TERRAIN_MESH_SOURCE:PATH=${staged}`, `-DKR_TERRAIN_GRIDS:PATH=${grids}`);
  }
  if (command === 'web-material') {
    const { runDir, staged } = stageReconstruction('terrain', ['platform/web/terrain_material.cpp',
      'port/terrain-texture/terrain-texture.cpp', 'port/terrain-texture/terrain-storage.h']);
    const asset = join(runDir, '1971');
    const bytes = execFileSync('git', ['--no-replace-objects', '-C', join(root, 'upstream'), 'show',
      'ae9231708a0c5e375c67e3bd4615c59fe113cb11:Complete/Textures/1971']);
    if (createHash('sha256').update(bytes).digest('hex') !== 'b5a9d8217732b64cb059724bb9e700e1960c8ac9cf9d3897bd52e200e2b70466') {
      throw new Error('Unexpected bytes for native terrain texture 1971');
    }
    writeFileSync(asset, bytes);
    options.push(`-DKR_TERRAIN_SOURCE:PATH=${staged}`, `-DKR_TERRAIN_ASSET:FILEPATH=${asset}`);
  }
  run(tools.cmake, ['-S', '.', '-B', output, '-G', 'Ninja', `-DCMAKE_TOOLCHAIN_FILE=${tools.emToolchainFile}`, `-DCMAKE_MAKE_PROGRAM=${tools.ninja}`, '-DCMAKE_BUILD_TYPE=Release', ...options], { env: emscriptenEnv() });
  run(tools.cmake, ['--build', output], { env: emscriptenEnv() });
  copyFileSync(join(root, 'web', 'index.html'), join(output, 'index.html'));
} else {
  console.error('usage: node tools/build.mjs check|native|web|web-material|web-terrain <native game.sav>');
  process.exit(2);
}
