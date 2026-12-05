// Stage the pinned read-only FileIO seam and run its Win32 CTest cases.
// [TESTED: 2026-12-06 · matching preparations and Win32 CTest · testcases/reports/2026-12-06_port_fileio.md]
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { mkdirSync, mkdtempSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { tools } from './toolchain.mjs';

const root = resolve(import.meta.dirname, '..');
const upstream = join(root, 'Silent-Storm-Reconstruction');
const probe = join(root, 'port', 'fileio-probe');
const origin = 'https://github.com/met-nikita/Silent-Storm-Reconstruction.git';
const revision = '37357c5bdd414737d0b6f7825fb3d09d4e32a42b';
const sourceNames = [
  'FileIO/BasicChunk1.cpp', 'FileIO/BasicChunk1.h', 'FileIO/Cruncher.cpp', 'FileIO/Cruncher.h',
  'FileIO/FilesPackage.cpp', 'FileIO/FilesPackage.h', 'FileIO/StdAfx.h', 'FileIO/Streams.cpp',
  'FileIO/Streams.h', 'Misc/Basic2.cpp', 'Misc/Basic2.h', 'Misc/BasicFactory.h', 'Misc/StdAfx.h',
];

function upstreamGit(...args) {
  return execFileSync('git', ['--no-replace-objects', '-C', upstream, ...args], { cwd: root });
}

function transform(name, original) {
  // Keep the original source bytes outside the named text changes, including non-UTF-8 comments.
  let text = original.toString('latin1');
  const rules = [];
  function apply(rule, replacements) {
    for (const [pattern, replacement] of replacements) {
      assert.equal([...text.matchAll(pattern)].length, 1, `${name}: expected one match for ${rule} (${pattern})`);
      text = text.replace(pattern, replacement);
    }
    rules.push(rule);
  }

  switch (name) {
    case 'FileIO/StdAfx.h':
    case 'Misc/StdAfx.h':
      // These preambles pull in desktop compiler/OS headers and unrelated engine subsystems.
      text = '#include "compat.h"\n';
      rules.push('use-standard-fileio-preamble');
      break;
    case 'FileIO/FilesPackage.cpp':
      // The Win32 packing/rescan path is outside this reader target.
      apply('omit-package-updater', [
        [/^\t.*FILETIME.*CFileTimeHash;\n/gm, ''],
        [/^\tbool Update\( CDataStream[^\n]*\n\tbool RescanDir\([^\n]*\n/gm, ''],
        [/^static bool IsNumber\([\s\S]*?(?=^class CCachedFilesPackage)/gm, ''],
        [/^bool UpdateFilesPackage\([\s\S]*?(?=^BASIC_REGISTER_CLASS)/gm, ''],
      ]);
      break;
    case 'FileIO/FilesPackage.h':
      apply('omit-package-updater', [[/^bool UpdateFilesPackage\([^\n]*\n/gm, '']]);
      break;
    case 'FileIO/BasicChunk1.h':
      apply('portable-header-paths', [
        [/\.\.\\Misc\\Basic2\.h/g, '../Misc/Basic2.h'],
        [/\.\.\\Misc\\BasicFactory\.h/g, '../Misc/BasicFactory.h'],
      ]);
      apply('dependent-iterator-types', [
        [/for \( (std::list<T1,T2>::iterator)/g, 'for ( typename $1'],
        [/for \( (std::unordered_map<T1,T2,T3,T4>::iterator)/g, 'for ( typename $1'],
      ]);
      break;
    case 'Misc/Basic2.h':
      apply('dependent-iterator-types', [[/for \( (TContainer::iterator)/g, 'for ( typename $1']]);
      apply('dependent-base-members', [
        [/(TPtrName& operator=\( T \*_ptr \) \{ )Set\(/g, '$1this->Set('],
        [/\{ SetObject\( a\.Get\(\) \);/g, '{ this->SetObject( a.Get() );'],
        ...['<', '>', '<=', '>='].map(operator => [
          new RegExp(`return Get\\(\\) ${operator} a\\.Get\\(\\);`, 'g'),
          `return this->Get() ${operator} a.Get();`,
        ]),
      ]);
      break;
    case 'Misc/Basic2.cpp':
      apply('reject-object-graph-teardown', [[
        /return IsBadReadPtr\( p, 8 \) != 0;[^\n]*/g,
        'std::abort(); // The standalone reader supports the package index, not saved object graphs.',
      ]]);
      break;
  }
  return { bytes: Buffer.from(text, 'latin1'), rules };
}

const sha256 = bytes => createHash('sha256').update(bytes).digest('hex');
function stage(dir) {
  const sources = sourceNames.map(name => {
    const original = upstreamGit('show', `${revision}:${name}`);
    const { bytes, rules } = transform(name, original);
    const destination = join(dir, name);
    mkdirSync(dirname(destination), { recursive: true });
    writeFileSync(destination, bytes);
    return { name, upstreamSha256: sha256(original), stagedSha256: sha256(readFileSync(destination)), rules };
  });
  const adapterNames = [
    'port/fileio-probe/CMakeLists.txt', 'port/fileio-probe/check.mjs', 'port/fileio-probe/compat.h',
    'port/fileio-probe/probe.cpp', 'tools/test-port-fileio.mjs',
  ];
  const adapters = adapterNames.map(name => ({ name, sha256: sha256(readFileSync(join(root, name))) }));
  return { origin, revision, sources, adapters };
}

const flags = process.argv.slice(2);
assert.ok(flags.length === 0 || (flags.length === 1 && flags[0] === '--stage-only'),
  'Usage: node tools/test-port-fileio.mjs [--stage-only]');
const buildRoot = join(root, 'build', 'port-fileio-probe');
mkdirSync(buildRoot, { recursive: true });
const runDir = mkdtempSync(join(buildRoot, 'run-'));
const staged = join(runDir, 'source');
const manifest = stage(staged);
assert.deepEqual(stage(join(runDir, 'source-repeat')), manifest);
const receipt = join(runDir, 'sources.json');
writeFileSync(receipt, JSON.stringify(manifest, null, 2) + '\n');
console.log(`Pinned ${revision}. Two preparations match: ${receipt}`);

if (flags.length === 0) {
  const native = join(runDir, 'native');
  const run = (file, args) => execFileSync(file, args, { cwd: root, stdio: 'inherit' });
  run(tools.cmake, ['-S', probe, '-B', native, '-G', 'Visual Studio 17 2022', '-A', 'Win32',
    `-DKR_FILEIO_SOURCE:PATH=${staged.replaceAll('\\', '/')}`,
    `-DKR_NODE:FILEPATH=${process.execPath.replaceAll('\\', '/')}`]);
  run(tools.cmake, ['--build', native, '--config', 'Release']);
  run(tools.ctest, ['--test-dir', native, '-C', 'Release', '--verbose', '--output-on-failure']);
}
