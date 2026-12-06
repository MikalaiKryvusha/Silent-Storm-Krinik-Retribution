// Bake Fritz's neutral face with the pinned local Win32 LifeStudio runtime. Only
// derived mesh data enters the output directory used by the browser build.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { existsSync, mkdirSync, readFileSync, renameSync, writeFileSync } from 'node:fs';
import { basename, dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { stageActorGeometry } from './stage-actor-geometry.mjs';
import { tools } from './toolchain.mjs';

const root = resolve(import.meta.dirname, '..');
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
function blob(repo, rev, path) {
  return execFileSync('git', ['--no-replace-objects', '-C', join(root, repo), 'show', rev + ':' + path]);
}

export function bakeNativeHead(output, prepared = stageActorGeometry()) {
  if (existsSync(output)) throw new Error('Provide a new output directory for the Fritz meshes.');
  const { runDir, staged } = prepared;
  const host = join(runDir, 'head-bake');
  const scratch = join(host, 'assets');
  const product = join(host, 'result');
  mkdirSync(scratch, { recursive: true });
  mkdirSync(product);
  const dataRevision = 'ae9231708a0c5e375c67e3bd4615c59fe113cb11';
  const codeRevision = '37357c5bdd414737d0b6f7825fb3d09d4e32a42b';
  const inputs = [
    ['Complete/Heads/20', '6cbd1bf6f6f6bbe69340a83ea54c1c828a87aa6e034983b5082ab1547a63c9aa'],
    ['Complete/tree.mma', 'f711562e7532667e94f2f0ae01672c574f969585b5658d760494d519a56c5e12'],
    ['Complete/Geometries/68218', 'f3d343a3b2e1073b7b6f0780241b74b2982255498903a71b7ad2c7e325d78a6f'],
    ['Complete/Geometries/133754', '3e7976b1bb2ac1417bf6df099aabb5f29453634c9850782022879701bc9f694b'],
    ['bin/LifeStudioHeadAPI.dll', 'dccc7818feeac7be2f6caf875b12e7a83282b2007b78a109c43ee5ed1ad2f555'],
    ['bin/IMorphFile.dll', 'd208cf8768e32538f8339fb4da48633e5d38d9ee525f336071ba854908510435'],
    ['bin/TriangLib.dll', 'b850bc5c474d60cfccdd670fc2e86ab94667a3f9756b72765841a570d8da512e'],
  ];
  for (const [file, digest] of inputs) {
    const bytes = blob('upstream', dataRevision, file);
    assert.equal(sha(bytes), digest, file);
    writeFileSync(join(scratch, basename(file)), bytes);
  }
  const ls = join(host, 'lifestudio');
  for (const file of ['include/LifeStudioHeadAPI.h', 'include/LifeStudioHeadAPIInit.h', 'include/LifeStudioHeadAPIMMTS.h',
    'src/lsglue.cpp', 'def/LifeStudioHeadAPI.def']) {
    mkdirSync(join(ls, dirname(file)), { recursive: true });
    writeFileSync(join(ls, file), blob('Silent-Storm-Reconstruction', codeRevision, 'third_party/lifestudio/' + file));
  }
  const build = join(host, 'build');
  execFileSync(tools.cmake, ['-S', join(root, 'port/native-head'), '-B', build, '-G', 'Visual Studio 17 2022',
    '-A', 'Win32', '-DKR_ACTOR_SOURCE:PATH=' + staged.replaceAll('\\', '/'),
    '-DKR_LS_SOURCE:PATH=' + ls.replaceAll('\\', '/')], { stdio: 'inherit' });
  execFileSync(tools.cmake, ['--build', build, '--config', 'Release'], { stdio: 'inherit' });
  const outputs = ['face.geom', 'glasses-frame.geom', 'glasses-lenses.geom'];
  execFileSync(join(build, 'Release/kr_bake_head.exe'), [
    ...inputs.slice(0, 4).map(([file]) => join(scratch, basename(file))), ...outputs.map(file => join(product, file)),
  ], { cwd: scratch, env: { ...process.env, PATH: scratch + ';' + process.env.PATH }, stdio: 'inherit' });
  const receipt = { dataRevision, codeRevision, inputs: Object.fromEntries(inputs),
    outputs: Object.fromEntries(outputs.map(file => [file, sha(readFileSync(join(product, file)))])) };
  writeFileSync(join(host, 'receipt.json'), JSON.stringify(receipt, null, 2) + '\n');
  mkdirSync(dirname(output), { recursive: true });
  renameSync(product, output);
  console.log('Fritz neutral head: ' + join(host, 'receipt.json'));
  return receipt;
}

if (resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  assert.equal(process.argv.length, 3, 'Usage: node tools/bake-native-head.mjs <new-output-directory>');
  bakeNativeHead(resolve(process.argv[2]));
}
