// Build the same pinned Win32 LifeStudio converter for player or companion assets.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { mkdirSync, writeFileSync } from 'node:fs';
import { basename, dirname, join, resolve } from 'node:path';
import { tools } from './toolchain.mjs';

const root=resolve(import.meta.dirname,'..');
export const dataRevision='ae9231708a0c5e375c67e3bd4615c59fe113cb11';
export const codeRevision='37357c5bdd414737d0b6f7825fb3d09d4e32a42b';
export const runtimeInputs = [
  ['bin/LifeStudioHeadAPI.dll','dccc7818feeac7be2f6caf875b12e7a83282b2007b78a109c43ee5ed1ad2f555'],
  ['bin/IMorphFile.dll','d208cf8768e32538f8339fb4da48633e5d38d9ee525f336071ba854908510435'],
  ['bin/TriangLib.dll','b850bc5c474d60cfccdd670fc2e86ab94667a3f9756b72765841a570d8da512e'],
];
function blob(repo, rev, path) {
  return execFileSync('git',['--no-replace-objects','-C',join(root,repo),'show',rev+':'+path],{maxBuffer:16*1024*1024});
}
export function pinnedData(path,expected) {
  const bytes=blob('upstream',dataRevision,path);
  if(expected) assert.equal(createHash('sha256').update(bytes).digest('hex'),expected,path);
  return bytes;
}
export function prepareNativeHeadHost(prepared,name) {
  const host=join(prepared.runDir,name), scratch=join(host,'assets'), ls=join(host,'lifestudio');
  mkdirSync(scratch,{recursive:true});
  for(const [path,digest] of runtimeInputs) writeFileSync(join(scratch,basename(path)),pinnedData(path,digest));
  for(const file of ['include/LifeStudioHeadAPI.h','include/LifeStudioHeadAPIInit.h','include/LifeStudioHeadAPIMMTS.h',
    'src/lsglue.cpp','def/LifeStudioHeadAPI.def']) {
    mkdirSync(join(ls,dirname(file)),{recursive:true});
    writeFileSync(join(ls,file),blob('Silent-Storm-Reconstruction',codeRevision,'third_party/lifestudio/'+file));
  }
  const build=join(host,'build');
  execFileSync(tools.cmake,['-S',join(root,'port/native-head'),'-B',build,'-G','Visual Studio 17 2022',
    '-A','Win32','-DKR_ACTOR_SOURCE:PATH='+prepared.staged.replaceAll('\\','/'),
    '-DKR_LS_SOURCE:PATH='+ls.replaceAll('\\','/')],{stdio:'inherit'});
  execFileSync(tools.cmake,['--build',build,'--config','Release'],{stdio:'inherit'});
  return {host,scratch,run(args){execFileSync(join(build,'Release','kr_bake_head.exe'),args,
    {cwd:scratch,env:{...process.env,PATH:scratch+';'+process.env.PATH},stdio:'inherit'});}};
}
