// Stage Reconstruction's polygon Boolean operations and the terrain top tessellator.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { stageReconstruction } from './stage-reconstruction.mjs';

const root = resolve(import.meta.dirname, '..');
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
export function stageTerrainHoles() {
  const mesh = stageReconstruction('terrainMesh', ['port/terrain-mesh/terrain-native.h', 'port/terrain-mesh/terrain-mesh.h']);
  const { origin, revision } = JSON.parse(readFileSync(join(mesh.runDir, 'sources.json'), 'utf8'));
  const staged = join(mesh.runDir, 'holes-source');
  function prepare(destination) {
    const sources = [];
    for (const name of ['Main/PolyUtils.cpp', 'Main/PolyUtils.h', 'Misc/Ring.h', 'Main/wTerrain.cpp', 'Main/GGeometry.cpp']) {
      const original = execFileSync('git', ['--no-replace-objects', '-C', join(root, 'Silent-Storm-Reconstruction'),
        'show', revision + ':' + name]);
      const source = original.toString('latin1');
      const ranges = [];
      function keep(label, pattern) {
        const hits = [...source.matchAll(pattern)];
        assert.equal(hits.length, 1, name + ': ' + label);
        const snippet = hits[0][0];
        const firstLine = source.slice(0, hits[0].index).split('\n').length;
        ranges.push({ label, firstLine, lastLine: firstLine + snippet.split('\n').length - 2,
          sha256: sha(Buffer.from(snippet, 'latin1')) });
        return snippet;
      }
      let output = source;
      if (name === 'Main/PolyUtils.cpp') {
        const body = keep('integer-grid polygon clipper', /^enum EOper\n\{[\s\S]*?^void ClipPolygon\([^\n]*\n\{[\s\S]*?^\}\n/gm);
        output = '#include "holes-native.h"\nnamespace kr_holes {\n' + body + '}\n';
      }
      if (name === 'Main/wTerrain.cpp') {
        const height = keep('terrain bilinear height', /^float GetHeight\([^\n]*\n\{[\s\S]*?^\}\n/gm);
        const inside = keep('point in candidate triangle', /^typedef CVec2 TTriangle\[3\];\n[\s\S]*?^static bool IsPointInTriangle\([^\n]*\n\{[\s\S]*?^\}\n/gm);
        const tess = keep('ear clipping', /^int TessellatePoly\([^\n]*\n\{[\s\S]*?^\}\n/gm);
        const cells = keep('intersect cells with visible loops', /^\tTPolygonsList polygonsList;\n\tfor \( int nTempY = 0; nTempY < nPartYSize[\s\S]*?(?=^\tint nIndex = 0;\n\tfor \( TPolygonsList::const_iterator iTempPoly = clippedPolygonsList)/gm);
        const triangles = keep('tessellate and weld clipped polygons', /^\tint nIndex = 0;\n\tfor \( TPolygonsList::const_iterator iTempPoly = clippedPolygonsList[\s\S]*?^\tMergePoints\( pValue \);\n/gm);
        output = '#include "holes-native.h"\nnamespace kr_holes {\n' + height + inside + tess +
          'bool makeTop(const CTRect<int>& sRegion, const STerrainInfo& sInfo, const TPolygonsList& loops, CTerrainPart* pValue) {\n' +
          'const int nPartXSize=sRegion.Width(), nPartYSize=sRegion.Height();\n' +
          'struct { const CTRect<int>& sRegion; } sGroup{sRegion};\nstruct { const TPolygonsList& polygonsList; int nHeight; } sHole{loops,0};\n' +
          cells + 'if (!indicesFit(clippedPolygonsList)) return false;\n' + triangles + 'return true;\n}\n}\n';
      }
      if (name === 'Main/GGeometry.cpp') {
        const weld = keep('position weld and index remap', /^void FilterTrinagles\([^\n]*\n\{[\s\S]*?^void MergePositions\([^\n]*\n\{[\s\S]*?^\}\n/gm);
        output = '#include "holes-native.h"\nnamespace kr_holes {\n' + weld + '}\n';
      }
      const target = join(destination, name);
      mkdirSync(dirname(target), { recursive: true });
      writeFileSync(target, Buffer.from(output, 'latin1'));
      sources.push({ name, upstreamSha256: sha(original), stagedSha256: sha(readFileSync(target)), ranges });
    }
    const adapters = ['CMakeLists.txt', 'terrain-holes.h', 'terrain-holes.cpp', 'holes-native.h', 'probe.cpp']
      .map(file => 'port/terrain-holes/' + file).concat(['tools/stage-terrain-holes.mjs', 'tools/test-terrain-holes.mjs',
        'tools/export-native-holes.py', 'tools/export-native-terrain.py', 'tools/native_save.py']);
    return { origin, revision, sources,
      adapters: adapters.map(name => ({ name, sha256: sha(readFileSync(join(root, name))) })) };
  }
  const receipt = prepare(staged);
  assert.deepEqual(prepare(join(mesh.runDir, 'holes-repeat')), receipt);
  writeFileSync(join(mesh.runDir, 'holes-sources.json'), JSON.stringify(receipt, null, 2) + '\n');
  return { runDir: mesh.runDir, staged, meshStaged: mesh.staged };
}
