// Compare the staged forward matrix with Win32's original Transform.cpp and Transform.h.
import assert from 'node:assert/strict';
import { execFileSync, spawnSync } from 'node:child_process';
import { readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { stageNativeProjection } from './stage-native-projection.mjs';
import { tools, emscriptenEnv } from './toolchain.mjs';
import { runWasmProbe } from './wasm-probe.mjs';

const root = resolve(import.meta.dirname, '..');
const checkout = join(root, 'Silent-Storm-Reconstruction');
// The reference build uses the local complete source, so confirm its camera math matches the pin.
for (const name of ['Main/Transform.cpp','Main/Transform.h','Misc/Geom.h','Misc/Tools.h','Main/Camera.cpp']) {
  const blob = execFileSync('git',['--no-replace-objects','-C',checkout,'show','37357c5bdd414737d0b6f7825fb3d09d4e32a42b:'+name]);
  assert.equal(readFileSync(join(checkout,name),'latin1').replaceAll('\r\n','\n'),blob.toString('latin1').replaceAll('\r\n','\n'),name);
}
const {runDir, staged} = stageNativeProjection();
const native = join(runDir,'native'), wasm=join(runDir,'wasm');
const config=['-S',join(root,'port/scene-camera-projection'),'-DKR_PROJECTION_SOURCE:PATH='+staged.replaceAll('\\','/')];
function cmake(args,env=process.env) {execFileSync(tools.cmake,args,{stdio:'inherit',env});}
cmake([...config,'-B',native,'-G','Visual Studio 17 2022','-A','Win32','-DKR_NATIVE_CHECKOUT:PATH='+checkout.replaceAll('\\','/')]);
cmake(['--build',native,'--config','Release']);
cmake([...config,'-B',wasm,'-G','Ninja','-DCMAKE_BUILD_TYPE=Release','-DCMAKE_TOOLCHAIN_FILE='+tools.emToolchainFile,
  '-DCMAKE_MAKE_PROGRAM='+tools.ninja],emscriptenEnv());
cmake(['--build',wasm],emscriptenEnv());

const origin=[0,0,0,0,0,0,0,90,1,10,0,0,1,1,0,0,0];
const entrance=[32.5,3.125,4.57413769,25,-1.13446403,-1.13446403,0,35,0.100000001,100,0,0.0416666679,1,0.776041687,0,0,0];
const after=[15.756587,6.08000708,4.64504242,16.6340103,-0.454311967,1.20776772,0.00946425274,35,...entrance.slice(8)];
const inputs=[
  ['positive_y_forward',origin,400,200],
  ['entrance',entrance,1024,768],
  ['script',after,1024,768],
  ['roll_shake_shift',[7,-3,11,26,0.3,-1.2,0.7,66,2,75,0.2,0.1,0.75,0.9,-2,3,1],320,640],
];
const saves=process.argv.slice(2);
assert.ok(saves.length===0 || saves.length===2,'Usage: node tools/test-native-projection.mjs [before.sav after.sav]');
for (const [i,path] of saves.entries()) {
  const numbers=execFileSync('python',['-B',join(root,'tools/export-native-projection.py'),path],{encoding:'utf8'}).trim().split(/\s+/).map(Number);
  assert.equal(numbers.length,17);
  inputs.push(['saved_'+i,numbers,1024,768]);
}
const cases=inputs.map(([name,p,w,h])=>({name,args:[...p,w,h].map(String)}));
const outOfRange=[...origin];outOfRange[9]=outOfRange[8];
cases.push({name:'invalid_depth',args:[...outOfRange,1024,768].map(String),invalid:true});
function observe(result) {
  assert.equal(result.status,0,result.stderr);
  const m=result.stdout.trim().split(/\s+/).map(Number);
  assert.equal(m.length,16);
  assert.ok(m.every(Number.isFinite));
  return m;
}
const expected=new Map();
for(const c of cases) {
  const run=program=>spawnSync(join(native,'Release',program+'.exe'),c.args,{encoding:'utf8'});
  const actual=run('kr_camera_probe');
  if(c.invalid){assert.equal(actual.status,2);continue;}
  const oracle=observe(run('kr_projection_oracle'));
  assert.deepEqual(observe(actual),oracle,c.name);
  expected.set(c.name,oracle);
  console.log('Win32 '+c.name+': all 16 elements match original stack');
}
function ndc(m,p) {
  const transformed=[0,1,2,3].map(i=>m[i]*p[0]+m[4+i]*p[1]+m[8+i]*p[2]+m[12+i]);
  return transformed.slice(0,3).map(v=>v/transformed[3]);
}
function near(a,b) {assert.ok(Math.abs(a-b)<0.00002*Math.max(1,Math.abs(b)),a+' vs '+b);}
const direct=expected.get('positive_y_forward');
ndc(direct,[1,1,0.5]).forEach((v,i)=>near(v,[1,1,0][i]));
near(ndc(direct,[0,10,0])[2],1);
for(const [name,p] of inputs) {
  if (!p[3] || p.slice(14).some(x=>x!==0)) continue;
  const [x,y,z]=ndc(expected.get(name),p.slice(0,3));
  near(x,p[10]+p[12]-1);near(y,1-(p[11]+p[13]));
  assert.ok(z>=0 && z<=1);
}
for await(const {testCase:c,result} of runWasmProbe(wasm,'kr_camera_probe',cases)) {
  if(c.invalid){assert.equal(result.status,2);continue;}
  const m=observe(result), win=expected.get(c.name);
  m.forEach((v,i)=>near(v,win[i]));
  console.log('Chromium '+c.name+': max absolute matrix delta '+Math.max(...m.map((v,i)=>Math.abs(v-win[i]))));
}
