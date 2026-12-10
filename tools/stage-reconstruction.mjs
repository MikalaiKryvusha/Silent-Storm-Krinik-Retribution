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
const sourceSuites = {
  fileio: fileioSources,
  startup: ['FileIO/BasicChunk1.h', 'FileIO/StdAfx.h', 'FileIO/Streams.cpp', 'FileIO/Streams.h',
    'Misc/Basic2.cpp', 'Misc/Basic2.h', 'Misc/BasicFactory.h', 'Misc/StdAfx.h',
    'Misc/StrProc.cpp', 'Misc/StrProc.h', 'MiscDll/Commands.cpp', 'MiscDll/Commands.h',
    'Main/iMainMenu.cpp', 'Main/iSideMenu.cpp', 'Main/iHeroMenu.cpp', 'Main/iFaceGen.cpp'],
  lua: luaSources,
  ngfx: ['Main/GfxUtils.cpp', 'Main/GfxUtils.h'],
  terrain: ['FileIO/StdAfx.h', 'FileIO/Streams.cpp', 'FileIO/Streams.h', 'Main/GPixelFormat.h',
    'Main/mmpFormat.h', 'Main/SWTexture.cpp', 'Misc/2Darray.h', 'Misc/Basic2.h'],
  terrainMesh: ['Main/Grid.h', 'Main/GTerrain.cpp', 'Main/wTerrain.cpp', 'Misc/Geom.h'],
  terrainLayout: ['Main/GTerrainTexture.cpp', 'Main/SWRectLayout.h', 'Main/Render.h', 'Main/2DSceneSW.cpp',
    'Misc/Geom.h', 'Misc/RandomGen.cpp', 'Misc/RetailSort.h'],
};
const ngfxAdaptations = [
  { adapter: 'port/ngfx-probe/ngfx-contract.h', behavior: 'Authored bindings for solid and sampled offscreen registers' },
  { adapter: 'port/ngfx-probe/probe.cpp', behavior: 'Project integer quad edges, normalize texture coordinates and bind BGRA for EmdawnWebGPU' },
  { adapter: 'tools/wasm-probe.mjs', behavior: 'Wait for validation and mapped readback before publishing the asynchronous result' },
];

function upstreamGit(...args) {
  return execFileSync('git', ['--no-replace-objects', '-C', upstream, ...args], { cwd: root });
}

function transform(name, original) {
  // Keep the original source bytes outside the named text changes, including non-UTF-8 comments.
  let text = original.toString('latin1');
  const rules = [];
  const retained = [];
  function apply(rule, replacements) {
    for (const [pattern, replacement] of replacements) {
      assert.equal([...text.matchAll(pattern)].length, 1, `${name}: expected one match for ${rule} (${pattern})`);
      text = text.replace(pattern, replacement);
    }
    rules.push(rule);
  }
  function retain(definition, pattern) {
    const matches = [...text.matchAll(pattern)];
    assert.equal(matches.length, 1, `${name}: expected one definition of ${definition}`);
    const [snippet] = matches[0];
    const firstLine = text.slice(0, matches[0].index).split('\n').length;
    const lastLine = firstLine + snippet.split('\n').length - 2;
    retained.push({ definition, firstLine, lastLine, sha256: sha256(Buffer.from(snippet, 'latin1')) });
    return snippet;
  }

  if (name.startsWith('Script/') && name.endsWith('.cpp')) {
    apply('portable-header-case', [[/^#include "stdafx\.h"/gim, '#include "StdAfx.h"']]);
  }

  switch (name) {
    case 'Main/iSideMenu.cpp': {
      const choices = retain('CSideMenuUI::ProcessMessage selection', /^\t{4}if \( sEvent\.szID == "axis" \)[^\n]*\n(?:^\t{4}else if [^\n]*\n){4}/gm);
      const difficulty = retain('CSideMenuInterface::ProcessEvent difficulty records', /^\t\tswitch \( pSideMenuUI->GetDifficulty\(\) \)\n\t\t\{\n(?:\t\tcase [^\n]*\n){3}\t\t\}\n/gm);
      text = '#include "campaign-selection.h"\n\n' +
        'bool kr::startup::CampaignSelection::select(const std::string& command) {\n' +
        '  const struct { const std::string& szID; } sEvent{command};\n' +
        choices + '  return false;\n}\n\n' +
        'int kr::startup::CampaignSelection::difficultyRecord() const {\n  int record = 0;\n' +
        difficulty.replace('pSideMenuUI->GetDifficulty()', 'eDifficulty')
          .replaceAll('NUI::CSideMenuUI::', '').replace(/pDBDifficulty = NDb::GetDBDifficulty\( (\d+) \)/g, 'record = $1') +
        '  return record;\n}\n';
      break;
    }
    case 'Main/iHeroMenu.cpp': {
      const presets = retain('CHeroMenuUI::ProcessMessage preset selection', /^\t{3}if \( sEvent\.szID == "n1male" \)\n[\s\S]*?^\t{3}else if \( sEvent\.szID == "n3female" \)\n[\s\S]*?^\t{3}\}\n/gm);
      text = '#include "hero-selection.h"\n\n' +
        'void kr::startup::HeroSelection::select(const std::string& command, const HeroPresets* pSide) {\n' +
        '  const struct { const std::string& szID; } sEvent{command};\n' + presets + '}\n';
      break;
    }
    case 'MiscDll/Commands.cpp': {
      retain('NGlobal::LoadConfig', /^void LoadConfig\( const string &szFileName \)\n\{[\s\S]*?^\}\n/gm);
      retain('NGlobal::ProcessCommand', /^void ProcessCommand\( const wstring &wsCommandStr \)\n\{[\s\S]*?^\}\n/gm);
      apply('portable-console-preamble', [
        [/#include "StdAfx\.h"\n/g, '#include "console-compat.h"\n'],
        [/#include "LogStream\.h"\n/g, ''],
        [/\.\.\\Misc\\StrProc\.h/g, '../Misc/StrProc.h'],
        [/\.\.\\FileIO\\BasicChunk1\.h/g, '../FileIO/BasicChunk1.h'],
        [/_wtof\( szVal\.c_str\(\) \)/g, 'std::wcstof( szVal.c_str(), nullptr )'],
      ]);
      apply('portable-config-log-and-read-failure', [
        [/csSystem << "Executing " << szFileName << endl;/g,
          'std::printf("Executing %s\\n", szFileName.c_str());'],
        [/(catch\(\.\.\.\)\n\t\{\n\t\t)csSystem << "Can't open " << szFileName << endl;/g,
          '$1std::fprintf(stderr, "Can\'t open %s\\n", szFileName.c_str());\n\t\treturn;'],
      ]);
      break;
    }
    case 'Misc/StrProc.cpp': {
      const init = retain('NStr::InitStringProcessor', /^void NStr::InitStringProcessor\(\)\n\{[\s\S]*?^\}\n/gm);
      const open = retain('NStr::IsOpenBracket', /^bool NStr::IsOpenBracket\( const char cSymbol \)\n\{[\s\S]*?^\}\n/gm);
      const close = retain('NStr::GetCloseBracket', /^const char NStr::GetCloseBracket\( const char cOpenBracket \)\n\{[\s\S]*?^\}\n/gm);
      const split = retain('NStr::SplitString', /^void NStr::SplitString\( const std::string &szString, std::vector<std::string> &szVector, const char cSeparator \)\n\{[\s\S]*?^\}\n/gm);
      const trim = retain('NStr::TrimRight', /^void NStr::TrimRight\( std::string &szString, const char \*pszTrim \)\n\{[\s\S]*?^\}\n/gm);
      const format = retain('NStr::Format', /^const char\* __cdecl NStr::Format\( const char \*pszFormat, \.\.\. \)\n\{[\s\S]*?^\}\n/gm);
      text = `#include "console-compat.h"\n#include "StrProc.h"\n` +
        `namespace NStr {\nstatic std::unordered_map<char, char> brackets;\nvoid InitStringProcessor();\n}\n` +
        `${init}\nnamespace {\nstruct InitBrackets { InitBrackets() { NStr::InitStringProcessor(); } };\n` +
        `const InitBrackets initBrackets;\n}\n${open}${close}${split}${trim}${format}`;
      break;
    }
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
    case 'Main/GfxUtils.h': {
      const limit = retain('NGfx::N_MAX_RECTANGLES', /^const int N_MAX_RECTANGLES = 16000;\n/gm);
      text = `#pragma once\nnamespace NGfx {\n${limit}}\n`;
      rules.push('retain-quad-index-limit');
      break;
    }
    case 'Main/GPixelFormat.h': {
      const format = retain('NGfx::EPixelFormat', /^enum EPixelFormat\n\{[\s\S]*?^\};\n/gm);
      const pixel = retain('NGfx::SPixel8888', /^struct SPixel8888\n\{[\s\S]*?^\};\n/gm);
      text = `#pragma once\nnamespace NGfx {\n${format}${pixel}}\n`;
      rules.push('retain-texture-format-and-bgra-pixel');
      break;
    }
    case 'Misc/2Darray.h': {
      const array = retain('CBoundCheck and CArray2D', /^template < class T > *\nstruct CBoundCheck[\s\S]*?^class CArray2D\n\{[\s\S]*?^\};\n/gm);
      text = `#pragma once\n${array}`;
      rules.push('retain-two-dimensional-image-storage');
      break;
    }
    case 'Main/SWTexture.cpp': {
      const loader = retain('NGScene::LoadTextureData', /^template <class TPixel>\nvoid LoadTextureData\([^\n]*\n\{[\s\S]*?^\}\n/gm);
      text = `#include "terrain-storage.h"\nnamespace KrTerrainStage {\n${loader}template void LoadTextureData<NGfx::SPixel8888>(CSWTextureData*, int, int, int, CDataStream*);\n}\n`;
      rules.push('retain-mmp-mip-row-reader');
      break;
    }
    case 'Misc/Geom.h': {
      const rect = retain('CTRect', /^template <class TYPE>\nclass CTRect\n\{[\s\S]*?^\};\n/gm);
      const triangle = retain('STriangle', /^struct STriangle\n\{[\s\S]*?^\};\n/gm);
      text = `#pragma once\n#include <cstdint>\nnamespace kr_mesh {\nusing WORD = std::uint16_t;\ntemplate<class T> struct CTPoint;\n${rect}${triangle}}\n`;
      rules.push('retain-terrain-rectangle-and-triangle');
      break;
    }
    case 'Main/wTerrain.cpp': {
      const step = retain('NTerrain::N_TERRA_STEP', /^const int\n\tN_TERRA_STEP = 8;\n/gm);
      const loops = retain('NTerrain::CPartBuilder::Recalc no-hole vertex and index loops',
        /(?<=\tif \( sHole\.polygonsList\.empty\(\) \)\n\t\{\n)\t\tfor \( int nTempY = 0; nTempY <= nPartYSize; nTempY\+\+ \)[\s\S]*?^\t\treturn;\n/gm);
      text = `#include "terrain-native.h"\nnamespace kr_mesh {\n${step}static_assert(N_TERRA_STEP == kr::terrainGroupCells, "terrain group size mismatch");\nvoid buildPart(const CTRect<int>& sRegion, const HeightInfo& sInfo, Part* pValue) {\nconst int nPartXSize = sRegion.Width();\nconst int nPartYSize = sRegion.Height();\n${loops}}\n}\n`;
      rules.push('retain-no-hole-heightfield-geometry');
      break;
    }
    case 'Main/GTerrain.cpp': {
      const pos = retain('NGScene::SetupMapVertex position',
        /^\tpvVertex->pos\.x = vPoint\.x \* FP_GRID_STEP;\n\tpvVertex->pos\.y[^\n]*\n\tpvVertex->pos\.z[^\n]*\n/gm);
      const uv = retain('NGScene::SetupMapVertex texture coordinates',
        /^\tpvVertex->tex\.u = [^\n]*\n\tpvVertex->tex\.v = [^\n]*\n/gm);
      text = `#include "terrain-native.h"\n#include "Main/Grid.h"\nnamespace kr_mesh {\nvoid projectVertex(Projected* pvVertex, const CVec3& vPoint, const CTRect<int>& nrRegion) {\n${pos}${uv}}\n}\n`;
      rules.push('retain-terrain-position-and-uv-projection');
      break;
    }
    case 'Misc/RandomGen.cpp': {
      const get = retain('SRand::Get', /^int SRand::Get\( int nMax \)\n\{[\s\S]*?^\}\n/gm);
      text = `#include "layout-native.h"\nnamespace kr_layout {\n${get}}\n`;
      rules.push('retain-seeded-terrain-random');
      break;
    }
    case 'Main/SWRectLayout.h': {
      const types = retain('CSWRectLayout::ERectOrient and STextureCoord', /^\tenum ERectOrient\n\t\{[\s\S]*?^\tstruct STextureCoord\n\t\{[\s\S]*?^\t\};\n/gm);
      const orient = retain('ApplyRectOrient pair', /^template<class T>\ninline void ApplyRectOrient\([\s\S]*?^\}\n/gm);
      text = `#pragma once\n#include "Misc/Geom.h"\n#include <cassert>\n#include <vector>\nnamespace kr_layout {\nusing kr_mesh::CTRect;\nclass CSWRectLayout { public:\n${types}struct Rect { short x,y; STextureCoord diffuse,mask; };\nstd::vector<Rect> rects;\nvoid AddRect(short x, short y, const STextureCoord& t) { rects.push_back({x,y,t,t}); }\nvoid AddRect(short x, short y, const STextureCoord& t, const STextureCoord& m) { rects.push_back({x,y,t,m}); }\n};\n#define ASSERT(x) assert(x)\n${orient}#undef ASSERT\n}\n`;
      rules.push('retain-software-rectangle-uv-orientation');
      break;
    }
    case 'Main/Render.h': {
      const mapping = retain('STextureMapping', /^struct STextureMapping\n\{[\s\S]*?^\};\n/gm);
      const gradient = retain('spot triangle gradients', /^struct SGradientMatrix\n[\s\S]*?^inline void PrepareGradientMatrix\([^\n]*\n\{[\s\S]*?^\}\n/gm);
      const raster = retain('fixed-point triangle edge walk', /^struct SFloatZIterator\n[\s\S]*?(?=^\tfloat ClipDistance\()/gm);
      const submit = retain('RasterNoClip', /^\tvoid RasterNoClip\([^\n]*\n\t\{[\s\S]*?^\t\}\n/gm);
      text = `#pragma once\n#include "spot-native.h"\nnamespace kr_layout {\nstruct CVec4 { float x,y,z,w; };\n${mapping}${gradient}${raster}public:\n${submit}};\n}\n`;
      rules.push('retain-software-texel-center-mapping');
      break;
    }
    case 'Main/2DSceneSW.cpp': {
      const quad = retain('CSWSpot::DrawSpot geometry', /^\t\tfloat fCos = cos\( fAngle \), fSin = sin\( fAngle \);\n[\s\S]*?^\t\tvGeom\[3\] = ptCenter \+ ptRight;\n/gm);
      text = `#include "spot-native.h"\nnamespace kr_layout {\nvoid spotQuad(CVec3 (&vGeom)[4], CVec2 ptPos, CVec2 ptSize, float fAngle) {\n${quad}}\n}\n`;
      rules.push('retain-native-terrain-spot-quad');
      break;
    }
    case 'Main/GTerrainTexture.cpp': {
      const priority = retain('STerrainTileSort', /^struct STerrainTileSort\n\{[\s\S]*?^\};\n/gm);
      const sizes = retain('terrain texture and mask dimensions', /^const int N_TILE_SIZE = 64;\n[\s\S]*?^const int N_MASKS_PER_TILE = [^\n]*\n/gm);
      const rng = retain('CTerrainTexture::CalcNewTexture random rows', /^\tSRand sRandom\( sSeed \);\n[\s\S]*?^\tvector<CSWRectLayout::ERectOrient> vRandomTextureOrients[^\n]*\n/gm);
      const tilePlan = retain('CTerrainTexture::CalcNewTexture diffuse and masked rectangle selection',
        /^\t\tNDb::CTerrainTile \*pTile = \*iTempTile;\n[\s\S]*?(?=^\t\tif \( !rLayout\.rects\.empty\(\) \))/gm);
      text = `#include "layout-native.h"\n#include "Misc/RetailSort.h"\nnamespace kr_layout {\n${sizes}${priority}\nvoid planGroup(std::vector<NDb::CTerrainTile*>& tilesList, const TypeMap* ptiInfo, const CTRect<int>& nrRegion, std::uint32_t sSeed, std::vector<Layer>& result) {\nNRetail::Sort(tilesList.begin(), tilesList.end(), STerrainTileSort());\nbool tileMap[8][8]{};\n${rng}for (auto iTempTile = tilesList.begin(); iTempTile != tilesList.end(); ++iTempTile) {\n${tilePlan}if (!rLayout.rects.empty() || !rLayoutMasked.rects.empty()) result.push_back({pTile->texture, pTile->mask, std::move(rLayout.rects), std::move(rLayoutMasked.rects)});\n}\n}\n}\n`;
      rules.push('retain-native-diffuse-and-mask-planner');
      break;
    }
    case 'Main/GfxUtils.cpp': {
      // These definitions are copied byte for byte from the pinned blob into the probe namespace.
      const definitions = [
        retain('NGfx::universalRectsBuffer and RefreshUniversalRectTrisBuffer',
          /^static vector<STriangle> universalRectsBuffer;\n[\s\S]*?^static void RefreshUniversalRectTrisBuffer\(\)\n\{[\s\S]*?^\}\n/gm),
        retain('NGfx::MakeQuadTriList', /^void MakeQuadTriList\([^\n]*\n\{[\s\S]*?^\}\n/gm),
        retain('NGfx::CopyTexture', /^void CopyTexture\([^\n]*\n[^\n]*\n\{[\s\S]*?^\}\n/gm),
        retain('NGfx::CopyRegister', /^void CopyRegister\([^\n]*\n\{[\s\S]*?^\}\n/gm),
        retain('NGfx::ModulateRegister', /^void ModulateRegister\([^\n]*\n\{[\s\S]*?^\}\n/gm),
      ];
      text = `#include "ngfx-contract.h"\n#include "Main/GfxUtils.h"\nnamespace NGfx {\n${definitions.join('\n')}}\n`;
      rules.push('retain-quad-index-helper-and-register-operations');
      break;
    }
  }
  return { bytes: Buffer.from(text, 'latin1'), rules, retained };
}

const sha256 = bytes => createHash('sha256').update(bytes).digest('hex');
function stage(dir, suite, adapterNames) {
  const sourceNames = sourceSuites[suite];
  const sources = sourceNames.map(name => {
    const original = upstreamGit('show', `${revision}:${name}`);
    const { bytes, rules, retained } = transform(name, original);
    const destination = join(dir, name);
    mkdirSync(dirname(destination), { recursive: true });
    writeFileSync(destination, bytes);
    const source = { name, upstreamSha256: sha256(original), stagedSha256: sha256(readFileSync(destination)), rules };
    if (retained.length) source.retained = retained;
    if (name === 'Main/iSideMenu.cpp' || name === 'Main/iHeroMenu.cpp') {
      source.originalCopy = name.replace('.cpp', '-original.cpp');
      writeFileSync(join(dir, source.originalCopy), original);
    }
    return source;
  });
  const adapters = adapterNames.map(name => ({ name, sha256: sha256(readFileSync(join(root, name))) }));
  const receipt = { origin, revision, sources, adapters };
  if (suite === 'ngfx') receipt.adaptations = ngfxAdaptations;
  return receipt;
}

export function stageReconstruction(suite, adapters) {
  assert.ok(Object.hasOwn(sourceSuites, suite), `Unknown staging suite: ${suite}`);
  const buildRoot = join(root, 'build', `port-${suite}-probe`);
  mkdirSync(buildRoot, { recursive: true });
  const runDir = mkdtempSync(join(buildRoot, 'run-'));
  const staged = join(runDir, 'source');
  const adapterNames = [...adapters, 'port/wasm-probe.cmake', 'tools/stage-reconstruction.mjs', 'tools/wasm-probe.mjs'].sort();
  const manifest = stage(staged, suite, adapterNames);
  assert.deepEqual(stage(join(runDir, 'source-repeat'), suite, adapterNames), manifest);
  const receipt = join(runDir, 'sources.json');
  writeFileSync(receipt, JSON.stringify(manifest, null, 2) + '\n');
  console.log(`Pinned ${revision}. Two preparations match: ${receipt}`);
  return { runDir, staged };
}
