// Stage fixed Reconstruction sources from Git blobs and record named changes.
// [TESTED: 2026-12-06 · matching preparations for FileIO and Lua · testcases/reports/2026-12-06_port_wasm.md]
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { mkdirSync, mkdtempSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';

const root = resolve(import.meta.dirname, '..');
const upstream = join(root, 'Silent-Storm-Reconstruction');
const origin = 'https://github.com/met-nikita/Silent-Storm-Reconstruction.git';
const revision = '37357c5bdd414737d0b6f7825fb3d09d4e32a42b';
const fileioSources = [
  'FileIO/BasicChunk1.cpp', 'FileIO/BasicChunk1.h', 'FileIO/Cruncher.cpp', 'FileIO/Cruncher.h',
  'FileIO/FilesPackage.cpp', 'FileIO/FilesPackage.h', 'FileIO/StdAfx.h', 'FileIO/Streams.cpp',
  'FileIO/Streams.h', 'Misc/Basic2.cpp', 'Misc/Basic2.h', 'Misc/BasicFactory.h', 'Misc/StdAfx.h',
];
const luaUnits = ['lapi', 'lcode', 'ldebug', 'ldo', 'lfunc', 'lgc', 'llex', 'lmem', 'lobject',
  'lparser', 'lsaver', 'lstate', 'lstring', 'ltable', 'ltm', 'lundump', 'lvm', 'lzio'];
const luaSources = [
  ...fileioSources.filter(name => !name.startsWith('FileIO/FilesPackage.')),
  'Script/StdAfx.h',
  ...luaUnits.flatMap(name => [`Script/${name}.cpp`, `Script/${name}.h`]),
  'Script/llimits.h', 'Script/lopcodes.h', 'Script/lua.h', 'Script/luadebug.h',
].sort();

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

  if (name.startsWith('Script/') && name.endsWith('.cpp')) {
    apply('portable-header-case', [[/^#include "stdafx\.h"/gim, '#include "StdAfx.h"']]);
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
    case 'Script/StdAfx.h':
      text = '#include "lua-compat.h"\n';
      rules.push('use-standard-lua-preamble');
      break;
    case 'Script/lvm.cpp':
      apply('stderr-for-lua-warning', [
        [/^#include "\.\.\/MiscDll\/LogStream\.h"\n/gm, ''],
        [/csSystem << CC_RED << "\[Script warning!\] Value was NIL when getting global with name "\s+<< s->GetStr\(\) << endl;/g,
          'std::fprintf(stderr, "Lua global is nil: %s\\n", s->GetStr().c_str());'],
      ]);
      break;
    case 'Script/lstate.cpp':
      apply('omit-lua-thread-save-registration', [[/^REGISTER_SAVELOAD_CLASS\( 0x70813170, CLuaThread \);\n/gm, '']]);
      break;
  }
  return { bytes: Buffer.from(text, 'latin1'), rules };
}

const sha256 = bytes => createHash('sha256').update(bytes).digest('hex');
function stage(dir, sourceNames, adapterNames) {
  const sources = sourceNames.map(name => {
    const original = upstreamGit('show', `${revision}:${name}`);
    const { bytes, rules } = transform(name, original);
    const destination = join(dir, name);
    mkdirSync(dirname(destination), { recursive: true });
    writeFileSync(destination, bytes);
    return { name, upstreamSha256: sha256(original), stagedSha256: sha256(readFileSync(destination)), rules };
  });
  const adapters = adapterNames.map(name => ({ name, sha256: sha256(readFileSync(join(root, name))) }));
  return { origin, revision, sources, adapters };
}

export function stageReconstruction(suite, adapters) {
  assert.ok(suite === 'fileio' || suite === 'lua', `Unknown staging suite: ${suite}`);
  const buildRoot = join(root, 'build', `port-${suite}-probe`);
  mkdirSync(buildRoot, { recursive: true });
  const runDir = mkdtempSync(join(buildRoot, 'run-'));
  const staged = join(runDir, 'source');
  const sourceNames = suite === 'fileio' ? fileioSources : luaSources;
  const adapterNames = [...adapters, 'port/wasm-probe.cmake', 'tools/stage-reconstruction.mjs', 'tools/wasm-probe.mjs'].sort();
  const manifest = stage(staged, sourceNames, adapterNames);
  assert.deepEqual(stage(join(runDir, 'source-repeat'), sourceNames, adapterNames), manifest);
  const receipt = join(runDir, 'sources.json');
  writeFileSync(receipt, JSON.stringify(manifest, null, 2) + '\n');
  console.log(`Pinned ${revision}. Two preparations match: ${receipt}`);
  return { runDir, staged };
}
