// Native and web builds for the vertical slice; all machine paths come from toolchain.mjs.
// [TESTED: 2026-11-21 · native/web build commands · testcases/reports/2026-11-21_browser_mvp.md]
import { execFileSync, spawnSync } from 'node:child_process';
import { copyFileSync, cpSync, existsSync, mkdirSync, readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { stageReconstruction } from './stage-reconstruction.mjs';


const root = resolve(import.meta.dirname, '..');
const captureEntrance = process.argv[2] === 'web-entrance';
const command = captureEntrance ? 'web-terrain' : process.argv[2] || 'check';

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
  const save = process.argv[3] ? resolve(process.argv[3]) : undefined;
  if (command === 'web-terrain' && !save && !captureEntrance) {
    throw new Error('Usage: npm run build:web:terrain -- <native game.sav>');
  }
  let sourceSave = save;
  if (captureEntrance && !sourceSave) {
    const checkout = join(root, 'Silent-Storm-Reconstruction');
    const native = join(checkout, 'build');
    if (!existsSync(join(native, 'CMakeCache.txt'))) {
      run(tools.cmake, ['-S', checkout, '-B', native, '-G', 'Visual Studio 17 2022', '-A', 'Win32']);
    }
    run(tools.cmake, ['--build', native, '--target', 'Game', '--config', 'RelWithDebInfo']);
    const capture = spawnSync('powershell', ['-NoProfile', '-File', 'tools/native-reference-scene.ps1',
      '-Scene', 'Entrance', '-TurnBased', '-StaticProps', '-RequireActorPose'], { cwd: root, encoding: 'utf8' });
    if (capture.stdout) process.stdout.write(capture.stdout);
    if (capture.stderr) process.stderr.write(capture.stderr);
    if (capture.error) throw capture.error;
    if (capture.status !== 0) throw new Error('The native Entrance capture failed');
    const directory = /^Run directory (.+)\r?$/m.exec(capture.stdout)?.[1]?.trim();
    if (!directory) throw new Error('The native Entrance capture did not report its run directory');
    const receipt = readFileSync(join(directory, 'entrance-slot.json'), 'utf8').replace(/^\uFEFF/, '');
    sourceSave = join(directory, JSON.parse(receipt).file);
  }
  const scenePreparation = command === 'web' ? null : await import('./prepare-web-scene.mjs');
  const { options, nativeUi } = command === 'web' ? { options: [] } : scenePreparation.prepareWebScene(command, sourceSave,
    { requireActor: captureEntrance });
  let mainMenu = '';
  if (command === 'web-terrain') {
    const config = join(root, 'upstream/Complete/start.cfg');
    if (!existsSync(config)) throw new Error(`Missing engine startup config: ${config}`);
    const { runDir, staged } = stageReconstruction('startup', [
      'port/startup-config/CMakeLists.txt', 'port/startup-config/startup-config.cpp',
      'port/startup-config/startup-config.h', 'port/startup-config/console-compat.h', 'port/startup-config/dev-commands.h',
      'port/startup-config/campaign-selection.h', 'port/startup-config/hero-selection.h', 'port/fileio-probe/compat.h',
    ]);
    options.push(`-DKR_STARTUP_SOURCE:PATH=${staged}`, `-DKR_STARTUP_CONFIG:FILEPATH=${config}`);
    mainMenu = join(runDir, 'main-menu');
    run('python', ['-B', 'tools/prepare-main-menu.py', join(root, 'upstream/Complete'),
      join(staged, 'Main/iMainMenu.cpp'), mainMenu,
      '--side-source', join(staged, 'Main/iSideMenu-original.cpp'),
      '--hero-source', join(staged, 'Main/iHeroMenu-original.cpp'),
      '--face-source', join(staged, 'Main/iFaceGen.cpp')]);
    for (const [variant, source] of [[6102, process.env.KR_INTRO_ALLIES_SAVE], [6213, process.env.KR_INTRO_AXIS_SAVE]]) {
      if (!source) continue;
      const terrain = join(mainMenu, 'intro', String(variant));
      mkdirSync(terrain, { recursive: true });
      copyFileSync(resolve(source), join(terrain, 'mission.sav'));
      const camera = execFileSync('python', ['-B', 'tools/export-native-projection.py', resolve(source), '--with-controls'],
        { cwd: root, encoding: 'utf8' });
      writeFileSync(join(terrain, 'camera.txt'), camera);
      scenePreparation.stageScenery(resolve(source), join(terrain, 'scenery'), variant);
      run('python', ['-B', 'tools/stage-intro-spots.py', resolve(source), join(terrain, 'spots')]);
    }
    options.push('-DKR_HERO_PRESETS:FILEPATH=' + join(mainMenu, 'hero-presets.txt'));
    options.push('-DKR_CAMPAIGN_INTRO:PATH=' + join(mainMenu, 'intro'));
  }
  run(tools.cmake, ['-S', '.', '-B', output, '-G', 'Ninja', `-DCMAKE_TOOLCHAIN_FILE=${tools.emToolchainFile}`, `-DCMAKE_MAKE_PROGRAM=${tools.ninja}`, '-DCMAKE_BUILD_TYPE=Release', ...options], { env: emscriptenEnv() });
  run(tools.cmake, ['--build', output], { env: emscriptenEnv() });
  for (const file of ['index.html', 'entrance-hud.css', 'native-hud.js', 'engine-main-menu.js', 'engine-main-menu.css',
    'mission-camera-input.js', 'dev-console.js', 'dev-console.css', 'fullscreen.js']) {
    copyFileSync(join(root, 'web', file), join(output, file));
  }
  if (nativeUi) cpSync(nativeUi, join(output, 'native-ui'), { recursive: true });
  if (mainMenu) cpSync(mainMenu, join(output, 'main-menu'), { recursive: true });
} else {
  console.error('usage: node tools/build.mjs check|native|web|web-material|web-terrain <native game.sav>');
  process.exit(2);
}
