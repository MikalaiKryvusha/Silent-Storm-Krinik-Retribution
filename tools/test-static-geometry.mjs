// Validate every model-local attribute and fan triangle for the two witnessed scenery materials.
import assert from 'node:assert/strict';
import {execFileSync,spawnSync} from 'node:child_process';
import {createHash} from 'node:crypto';
import {writeFileSync} from 'node:fs';
import {join,resolve} from 'node:path';
import {stageActorGeometry} from './stage-actor-geometry.mjs';
import {tools,emscriptenEnv} from './toolchain.mjs';
import {runWasmProbe} from './wasm-probe.mjs';

const root=resolve(import.meta.dirname,'..');
const pin='ae9231708a0c5e375c67e3bd4615c59fe113cb11';
const blob=id=>execFileSync('git',['--no-replace-objects','-C',join(root,'upstream'),'show',pin+':Complete/Geometries/'+id]);
const cases=[
  [333,459,1011,'b425dd9e5a456a35f725b87bd853ff0001ea61301c0c23a79fd70b4dde851131'],
  [335,128,243,'e61af98afbcf387d8e552d6f7ee948e53d110ca01b9841116c9496552dbcd499'],
  [1232,354,789,'e531e3fa5edecd1676c5e9efdc1f3355c9d11dc49f37a43f4ca9a56ee33de3a9'],
  [1431,930,1995,'8fbe738ea06c4c83d52a11adbe7baa6b49158a2d558c61f7a752ca7038d4f32b'],
  [1924,34,156,'455637e71af27bf1b62d5141016a92dc0897429463d9d728722434b9ee550372'],
  [1925,31,138,'4991d92971f83df084dfdeef3288edfd6f2a665c0526ad40f031316cb4ac6c16'],
  [1926,33,150,'05cc59e9314c7589ea55c1002af38f9c505fd26703676c37348e4e77b6a84940'],
  [1927,35,150,'bad887285a7ee6c30c99b94396b5350b54d8f2ee3a645f1806dc2e46086f5f0d'],
  [1928,33,138,'5234ea6a1646379b154703874a28c9282d90ebcee1f042fbd7c206ff02a6f748'],
  [1929,33,138,'8c6eaf6e624b084c02bf1d78a60385bff274aa4054e4b2c2b2b6373e6963d190'],
  [1930,33,138,'fabe41bfb13b52fe25badf2921b08554210e1ebd4a9f9c8c4e4cd736d1ad2648'],
].map(([id,vertices,indices,sha])=>({name:String(id),vertices,indices,sha,bytes:blob(id)}));
cases.push({name:'truncated',bytes:cases[0].bytes.subarray(0,-1)},{name:'skinned',bytes:blob(1793)});
const {runDir,staged}=stageActorGeometry();
const config=['-S',join(root,'port/static-geometry'),'-DKR_ACTOR_SOURCE:PATH='+staged.replaceAll('\\','/')];
const native=join(runDir,'static-native'),wasm=join(runDir,'static-wasm');
function run(args,env=process.env) {execFileSync(tools.cmake,args,{env,stdio:'inherit'});}
run([...config,'-B',native,'-G','Visual Studio 17 2022','-A','Win32']);
run(['--build',native,'--config','Release']);
run([...config,'-B',wasm,'-G','Ninja','-DCMAKE_BUILD_TYPE=Release','-DCMAKE_TOOLCHAIN_FILE='+tools.emToolchainFile,
  '-DCMAKE_MAKE_PROGRAM='+tools.ninja],emscriptenEnv());
run(['--build',wasm],emscriptenEnv());
function verify(test,result,platform) {
  assert.equal(result.status,test.sha?0:3,test.name+': '+result.stderr);
  assert.equal(result.stderr.trim(),'');
  if(test.sha) {
    const [counts,hex,...extra]=result.stdout.trim().split(/\r?\n/);
    assert.deepEqual(extra,[]);assert.equal(counts,test.vertices+' '+test.indices);
    assert.match(hex,/^[0-9a-f]+$/);
    assert.equal(hex.length,2*(32*test.vertices+2*test.indices));
    assert.equal(createHash('sha256').update(Buffer.from(hex,'hex')).digest('hex'),test.sha);
  } else assert.equal(result.stdout.trim(),'');
  console.log(platform+' '+test.name+': '+(test.sha??'rejected'));
}
for(const c of cases) {
  const file=join(runDir,c.name+'.geom');
  writeFileSync(file,c.bytes);
  const r=spawnSync(join(native,'Release/kr_static_probe.exe'),[file],{encoding:'utf8'});
  if(r.error) throw r.error;
  verify(c,r,'Win32');
}
const browser=cases.map(c=>({name:c.name,args:['/part'],files:{'/part':[...c.bytes]}}));
for await(const {testCase,result} of runWasmProbe(wasm,'kr_static_probe',browser))
  verify(cases.find(c=>c.name===testCase.name),result,'Chromium');
