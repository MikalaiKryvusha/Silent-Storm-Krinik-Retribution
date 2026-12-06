// Stage the pinned native vertex/weight layouts and fan triangulation beside existing FileIO.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { stageReconstruction } from './stage-reconstruction.mjs';

const root = resolve(import.meta.dirname, '..');
const revision = '37357c5bdd414737d0b6f7825fb3d09d4e32a42b';
const digest = value => createHash('sha256').update(value).digest('hex');
function generate(directory) {
  const retained = [];
  function definition(file, name, pattern) {
    const blob = execFileSync('git', ['--no-replace-objects', '-C', join(root, 'Silent-Storm-Reconstruction'),
      'show', revision + ':' + file]);
    const matches = [...blob.toString('latin1').replaceAll('\r\n', '\n').matchAll(pattern)];
    assert.equal(matches.length, 1, name);
    const text = matches[0][0];
    retained.push({ file, name, blobSha256: digest(blob), definitionSha256: digest(Buffer.from(text, 'latin1')) });
    return text;
  }
  const declarations = [
    definition('Main/GObjectInfo.h', 'SLoadVertex', /^struct SLoadVertex\n\{[\s\S]*?^\};/gm),
    definition('Main/GFileSkin.h', 'SLoadVertexWeight', /^struct SLoadVertexWeight\n\{[\s\S]*?^\};/gm),
    definition('Main/GGeometry.h', 'SVertexWeight', /^struct SVertexWeight\n\{[\s\S]*?^\};/gm),
    definition('Misc/Geom.h', 'STriangle', /^struct STriangle\n\{[\s\S]*?^\};/gm),
    definition('Main/GGeometry.h', 'SPolygonIndices', /^struct SPolygonIndices\n\{[\s\S]*?^\};/gm),
    'inline ' + definition('Main/GGeometry.cpp', 'GetTriangles', /^void SPolygonIndices::GetTriangles\([^\n]*\n\{[\s\S]*?^\}/gm),
    definition('Main/GFileSkin.h', 'ConvertWeights', /^inline void ConvertWeights\([\s\S]*?^\}/gm),
  ];
  const text = '#pragma once\n#include "FileIO/StdAfx.h"\n#include "FileIO/Streams.h"\n' +
    '#include "FileIO/BasicChunk1.h"\nnamespace kr_actor {\n' +
    'using WORD = std::uint16_t; using BYTE = std::uint8_t;\n' +
    'struct CVec3 { float x,y,z; }; struct CVec2 { float u,v; };\n' +
    declarations.join('\n') + '\n}\n';
  writeFileSync(join(directory, 'actor-native.h'), text, 'latin1');
  return { revision, retained, headerSha256: digest(Buffer.from(text, 'latin1')) };
}

export function stageActorGeometry() {
  const { runDir, staged } = stageReconstruction('fileio', [
    'port/fileio-probe/compat.h', 'port/geometry-record/native-geometry.h', 'port/actor-geometry/actor-geometry.h', 'port/actor-geometry/actor-geometry.cpp',
    'port/actor-geometry/probe.cpp', 'port/actor-geometry/CMakeLists.txt', 'tools/stage-actor-geometry.mjs',
    'tools/test-actor-geometry.mjs',
  ]);
  const receipt = generate(staged);
  assert.deepEqual(receipt, generate(join(runDir, 'source-repeat')));
  writeFileSync(join(runDir, 'actor-sources.json'), JSON.stringify(receipt, null, 2) + '\n');
  return { runDir, staged };
}
