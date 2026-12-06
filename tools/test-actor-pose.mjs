import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { readFileSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { stageActorPose } from './stage-actor-pose.mjs';
import { emscriptenEnv, tools } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';

const root = resolve(import.meta.dirname, '..');
const flags = process.argv.slice(2);
assert.ok(flags.length === 0 || (flags[0] === '--complete' && flags.length === 2),
  'Usage: node tools/test-actor-pose.mjs [--complete path/to/Complete]');
const inputs = [
  ['Skeletons/8', 'af2367f919ddcd95c0fea5797bc9193cfdfe33f60eb08b6a23f908ee319b7fc0'],
  ['Binds/1793', 'fa5365125670f5fefeb7f2eacd6a1c0c70dc4d4a2f992bed3b86104292a03e86'],
  ['Animations/687', 'b972378e05670f3fb910303f7dbdc2607bf1901ebcf441de66271686f19858c9'],
  ['Animations/685', '963e7bef1782baffc89ab4dab48eeedb9c5e5527989541f735691843b6c9260d'],
];
const paths = [], files = {};
if (flags.length) {
  for (const [file, hash] of inputs) {
    const path = resolve(flags[1], file);
    const bytes = readFileSync(path);
    assert.equal(createHash('sha256').update(bytes).digest('hex'), hash, file);
    paths.push(path);
    files['/' + file.replace('/', '-')] = [...bytes];
  }
}
const { runDir, staged } = stageActorPose();
const source = join(root, 'port', 'actor-pose');
const common = ['-S', source, '-DKR_ACTOR_POSE_SOURCE:PATH=' + staged.replaceAll('\\', '/')];
const native = join(runDir, 'native'), wasm = join(runDir, 'wasm');
function cmake(args, env = process.env) {
  execFileSync(tools.cmake, args, { cwd: root, stdio: 'inherit', env });
}
cmake([...common, '-B', native, '-G', 'Visual Studio 17 2022', '-A', 'Win32']);
cmake(['--build', native, '--config', 'Release']);
const output = execFileSync(join(native, 'Release', 'kr_pose_probe.exe'), paths, { encoding: 'utf8' });
function parse(value) {
  const [message, ...matrices] = value.trim().split(/\r?\n/);
  assert.equal(message, 'two-bone SLERP, nonuniform inverse bind and fractional last key verified');
  assert.equal(matrices.length, paths.length ? 4 : 0);
  return matrices.map((line, index) => {
    const rows = JSON.parse(line);
    assert.equal(rows.length, index % 2 ? 1 : 46);
    for (const row of rows) assert.equal(row.length, 16);
    return rows;
  });
}
const reference = parse(output);
cmake([...common, '-B', wasm, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
  '-DCMAKE_TOOLCHAIN_FILE=' + tools.emToolchainFile, '-DCMAKE_MAKE_PROGRAM=' + tools.ninja], emscriptenEnv());
cmake(['--build', wasm], emscriptenEnv());
for await (const { result } of runWasmProbe(wasm, 'kr_pose_probe', [
  { name: 'actor palette', args: Object.keys(files), files },
])) {
  assert.equal(result.status, 0, result.stderr);
  const actual = parse(result.stdout);
  let worst = 0;
  for (let i = 0; i < reference.length; ++i) {
    for (let b = 0; b < reference[i].length; ++b) {
      for (let k = 0; k < 16; ++k) {
        worst = Math.max(worst, Math.abs(reference[i][b][k] - actual[i][b][k]));
      }
    }
  }
  assert.ok(worst < 0.00005, 'palette mismatch ' + worst);
  if (paths.length) {
    writeFileSync(join(runDir, 'palettes.json'), JSON.stringify([reference[0], reference[2]]));
    writeFileSync(join(runDir, 'head-attachments.json'), JSON.stringify([reference[1][0], reference[3][0]]));
  }
  console.log(`Win32 and Chromium verified; ${reference.length / 2} real clip palettes and head attachments; max component deviation ${worst}. ${runDir}`);
}
