// Bake Fritz's neutral face with the pinned local Win32 LifeStudio runtime. Only
// derived mesh data enters the output directory used by the browser build.
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { existsSync, mkdirSync, readFileSync, renameSync, writeFileSync } from 'node:fs';
import { basename, dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { stageActorGeometry } from './stage-actor-geometry.mjs';
import { dataRevision, codeRevision, runtimeInputs, pinnedData, prepareNativeHeadHost } from './native-head-host.mjs';

const sha = bytes => createHash('sha256').update(bytes).digest('hex');
export function bakeNativeHead(output, prepared = stageActorGeometry()) {
  if (existsSync(output)) throw new Error('Provide a new output directory for the Fritz meshes.');
  const { host, scratch, run } = prepareNativeHeadHost(prepared, 'head-bake');
  const product = join(host, 'result');
  mkdirSync(product);
  const inputs = [
    ['Complete/Heads/20', '6cbd1bf6f6f6bbe69340a83ea54c1c828a87aa6e034983b5082ab1547a63c9aa'],
    ['Complete/tree.mma', 'f711562e7532667e94f2f0ae01672c574f969585b5658d760494d519a56c5e12'],
    ['Complete/Geometries/68218', 'f3d343a3b2e1073b7b6f0780241b74b2982255498903a71b7ad2c7e325d78a6f'],
    ['Complete/Geometries/133754', '3e7976b1bb2ac1417bf6df099aabb5f29453634c9850782022879701bc9f694b'],
    ...runtimeInputs,
  ];
  for (const [file, digest] of inputs.slice(0, 4))
    writeFileSync(join(scratch, basename(file)), pinnedData(file, digest));
  const outputs = ['face.geom', 'glasses-frame.geom', 'glasses-lenses.geom'];
  run([
    ...inputs.slice(0, 4).map(([file]) => join(scratch, basename(file))), ...outputs.map(file => join(product, file)),
  ]);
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
