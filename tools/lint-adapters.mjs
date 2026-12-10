// Check the verified C++ adapter sources with the installed LLVM and Emscripten tools.
// [TESTED: 2026-12-06 · successful lint and distinct failure controls · testcases/reports/2026-12-06_cpp_adapter_lint.md]
import { execFileSync, spawnSync } from 'node:child_process';
import { readdirSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { stageReconstruction } from './stage-reconstruction.mjs';
import { emscriptenEnv, tools } from './toolchain.mjs';

const root = resolve(import.meta.dirname, '..');
const adapters = [
  { directory: 'platform/web', standard: 'c++20', includes: ['core', 'port/terrain-texture', 'port/terrain-mesh',
    'port/terrain-layout', 'port/terrain-holes', 'port/actor-pose', 'port/actor-geometry', 'port/stance',
    'port/scene-script', 'port/scene-camera-projection', 'port/saved-scene', 'port/scene-squad', 'port/geometry-record',
    'port/static-geometry'] },
  { directory: 'port/fileio-probe', standard: 'c++14', suite: 'fileio', exceptions: true },
  { directory: 'port/lua-probe', standard: 'c++14', suite: 'lua', includes: ['port/fileio-probe'], exceptions: true },
  { directory: 'port/terrain-texture', standard: 'c++14', suite: 'terrain', includes: ['port/fileio-probe'], exceptions: true },
  { directory: 'port/ngfx-probe', standard: 'c++20', includes: ['platform/web'], exceptions: true },
].map(adapter => ({
  ...adapter,
  sources: readdirSync(join(root, adapter.directory)).filter(name => /\.(?:cpp|h)$/.test(name)).sort()
    .map(name => `${adapter.directory}/${name}`),
}));

function run(tool, args) {
  const result = spawnSync(tool, args, { cwd: root, stdio: 'inherit' });
  if (result.error) throw result.error;
  if (result.status !== 0) process.exit(result.status || 1);
}

const sources = adapters.flatMap(adapter => adapter.sources);
run(tools.clangFormat, ['--dry-run', '--Werror', '--ferror-limit=3', ...sources]);
console.log(`clang-format: ${sources.length} adapter files checked`);

// em++ prints shell-quoted arguments. Unquote each argument without invoking a shell.
const emxx = join(dirname(tools.emcc), 'em++.exe');
const printed = execFileSync(emxx, ['--cflags', '--use-port=emdawnwebgpu'], { cwd: root, env: emscriptenEnv(), encoding: 'utf8' });
const flags = [...printed.matchAll(/(?:[^\s'"]+|'[^']*'|"[^"]*")+/g)]
  .map(([word]) => word.replace(/'([^']*)'|"([^"]*)"/g, (_, single, double) => single ?? double));
// Code generation options belong to Emscripten's LLVM, not Clang's syntax analysis.
const frontend = flags.filter((flag, index) => flag !== '-mllvm' && flags[index - 1] !== '-mllvm');

for (const adapter of adapters) {
  const headers = (adapter.includes ?? []).map(path => join(root, path));
  if (adapter.suite) headers.push(stageReconstruction(adapter.suite, adapter.sources).staged);

  const translationUnits = adapter.sources.filter(path => path.endsWith('.cpp'));
  const args = adapter.exceptions ? [...frontend.filter(flag => flag !== '-fignore-exceptions'), '-fexceptions'] : frontend;
  console.log(`clang-tidy: ${adapter.directory}`);
  run(tools.clangTidy, [...translationUnits, '--', `-std=${adapter.standard}`, ...args,
    ...headers.flatMap(path => ['-I', path])]);
}
console.log(`clang-tidy: ${sources.filter(path => path.endsWith('.cpp')).length} translation units checked`);
