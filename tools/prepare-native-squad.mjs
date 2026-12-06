// Prepare companion meshes/textures from the pinned save and Git object database.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { pinnedData, prepareNativeHeadHost } from './native-head-host.mjs';
import { stageActorGeometry } from './stage-actor-geometry.mjs';

const root=resolve(import.meta.dirname,'..');
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
export function prepareNativeSquad(save, actorAssets, prepared=stageActorGeometry()) {
  const data=JSON.parse(execFileSync('python',['-B',join(root,'tools/export-native-squad.py'),resolve(save),
    '--complete',join(root,'upstream/Complete')],{encoding:'utf8'}));
  const files=new Map();
  const publish=(path,bytes)=>{
    const dest=join(actorAssets,path);
    if(existsSync(dest)) assert.equal(sha(readFileSync(dest)),sha(bytes),path);
    else { mkdirSync(dirname(dest),{recursive:true}); writeFileSync(dest,bytes); }
    files.set(path,sha(bytes));
  };
  const headHost=data.actors.length?prepareNativeHeadHost(prepared,'squad-heads'):null;
  const tree=headHost?join(headHost.scratch,'tree.mma'):null;
  if(tree) writeFileSync(tree,pinnedData('Complete/tree.mma','f711562e7532667e94f2f0ae01672c574f969585b5658d760494d519a56c5e12'));
  const lines=[String(data.actors.length)];
  for(const a of data.actors) {
    const head=join(headHost.scratch,'head-'+a.head);
    writeFileSync(head,pinnedData('Complete/Heads/'+a.head));
    const face=join(headHost.scratch,'face-'+a.head+'.geom');
    headHost.run(['face',head,tree,face]);
    publish(a.name+'/face.geom',readFileSync(face));
    for (const id of a.rigidInputs) {
      const input=join(headHost.scratch,'model-'+id);
      writeFileSync(input,pinnedData('Complete/Geometries/'+id));
      const out=input+'.geom';
      headHost.run(['rigid',input,out]);
      publish(a.name+'/attachment-'+id+'.geom',readFileSync(out));
    }
    const paths=new Set(['Skeletons/'+a.skeleton,'Binds/'+a.geometry,'Animations/'+a.clip]);
    for (const part of a.parts) {
      paths.add('Textures/'+part.diffuse);
      if (!part.rigid) paths.add(part.path.slice(1));
    }
    for (const path of paths) publish(path,pinnedData('Complete/'+path));
    lines.push([a.name,a.persona,a.slot,+a.selected,a.skeleton,a.geometry,a.clip,a.progress,...a.position,a.yawRadians,a.parts.length].join(' '));
    for (const part of a.parts) lines.push([part.path,part.diffuse,+part.rigid].join(' '));
  }
  for(const actor of data.omitted) console.warn('Companion '+actor.name+': '+actor.reason);
  publish('squad.txt',Buffer.from(lines.join('\n')+'\n'));
  writeFileSync(join(prepared.runDir,'squad-receipt.json'),JSON.stringify({...data,files:Object.fromEntries(files)},null,2)+'\n');
  return {files:[...files.keys()],members:data.actors,omitted:data.omitted};
}
