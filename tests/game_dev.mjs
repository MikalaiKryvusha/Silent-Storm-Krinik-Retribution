import assert from 'node:assert/strict';
import { spawn, execFileSync } from 'node:child_process';
import { once } from 'node:events';
import { readFileSync } from 'node:fs';
import { createInterface } from 'node:readline';
import { resolve } from 'node:path';

// Keep smoke tests independent of the visible session that the owner and agent are inspecting.
process.env.KR_DEV_SESSION = 'smoke-' + process.pid;
process.env.KR_DEV_VIEWPORT = '1280x720';
process.env.KR_DEV_HEADLESS = process.env.KR_BROWSER_HEADED === '1' ? '0' : '1';
const { startGame, request } = await import('../tools/game-dev.mjs');
const cli = resolve(import.meta.dirname, '../tools/game-dev.mjs');
const call = async line => {
  const result = await request({op:'call', line});
  assert.ok(result.ok, JSON.stringify(result));return result.value;
};
let mcp;
try {
  const status = await startGame('axis');
  assert.ok(status.ok);
  assert.equal(status.value.state.zone,123);
  const again = JSON.parse(execFileSync(process.execPath,[cli,'status'],{encoding:'utf8'}));
  assert.equal(again.value.url,status.value.url);
  const catalog = await call('help');
  assert.ok(catalog.some(c=>c.name==='camera.preset'));
  const preset = (await call('camera.presets')).find(c=>c.id===3596);
  assert.deepEqual(await call('camera.preset 3596'),preset.camera);
  assert.equal((await request({op:'call',line:'camera.set 0 0 0 -3 0 0'})).ok,false);
  assert.equal((await request({op:'call',line:'camera.move 0 0 nan 1 1'})).ok,false);
  assert.equal((await request({op:'call',line:'camera.frame MISSING'})).ok,false);
  assert.deepEqual(await call('camera.get'),preset.camera);
  const targets=await call('scene.targets');
  assert.deepEqual((await call('camera.frame waypoint.CAR')).anchor,targets['waypoint.CAR']);
  const first=await request({op:'shot',name:'inspection-a'});assert.ok(first.ok);
  await call('camera.move 1 0 0.6 -0.15 -0.5');
  const second=await request({op:'shot',name:'inspection-b'});assert.ok(second.ok);
  assert.notDeepEqual(readFileSync(first.value.path),readFileSync(second.value.path));
  assert.ok(second.value.state.frame>first.value.state.frame);
  const pinned=await call('camera.set 16 6 10 8 -0.5 0');
  const held=await request({op:'shot',name:'inspection-pinned'});
  assert.ok(held.value.cameraStable);
  assert.deepEqual(held.value.camera,pinned,'explicitly set pose stays fixed during frame capture');

  mcp=spawn(process.execPath,[cli,'mcp'],{stdio:['pipe','pipe','inherit'],windowsHide:true});
  const lines=createInterface({input:mcp.stdout,crlfDelay:Infinity});
  const reader=lines[Symbol.asyncIterator]();
  let id=0;
  async function rpc(method,params) {
    const requestId=++id;
    mcp.stdin.write(JSON.stringify({jsonrpc:'2.0',id:requestId,method,params})+'\n');
    let timer;
    try {
      const {value}=await Promise.race([reader.next(),new Promise((_,reject)=>{timer=setTimeout(()=>reject(Error(method+' timed out')),30000);})]);
      const response=JSON.parse(value);
      assert.equal(response.id,requestId);
      return response;
    } finally {clearTimeout(timer);}
  }
  const hello=await rpc('initialize',{protocolVersion:'2025-11-25',capabilities:{},clientInfo:{name:'sskr-smoke',version:'1'}});
  assert.deepEqual(hello.result.capabilities,{tools:{}});
  mcp.stdin.write('{"jsonrpc":"2.0","method":"notifications/initialized"}\n');
  const list=await rpc('tools/list',{});
  assert.equal(list.result.tools.length,6);
  const invoke=async(name,args)=>(await rpc('tools/call',{name,arguments:args})).result;
  for (const mode of ['on','off']) {
    const full=await invoke('sskr_fullscreen',{mode});
    assert.equal(full.isError,false,full.content[0].text);
    const display=JSON.parse(full.content[0].text).value;
    assert.equal(display.fullscreen,mode==='on');
    assert.deepEqual(display.buffer,display.gpu);
    assert.deepEqual(display.buffer,display.css.map(n=>Math.round(n*display.dpr)));
  }
  assert.equal((await rpc('tools/call',{name:'sskr_screenshot',arguments:{label:'../outside'}})).error.code,-32602);
  const changed=await invoke('sskr_command',{command:'campaign.goal 6'});
  assert.equal(changed.isError,false);
  assert.deepEqual((await call('campaign.goals'))[0].tasks.map(t=>t.id),[15,16,17]);
  const photo=await invoke('sskr_screenshot',{label:'mcp-inspection'});
  assert.equal(photo.content[1].mimeType,'image/png');
  assert.deepEqual(Buffer.from(photo.content[1].data,'base64'),readFileSync(JSON.parse(photo.content[0].text).value.path));
  const reopened=await invoke('sskr_open_scene',{scene:'entrance'});
  assert.equal(JSON.parse(reopened.content[0].text).value.variant,3845);
  assert.deepEqual((await call('render.info')).actorTriangles,{Fritz:2161,Klaus:2133,Rocco:1856});
  const entranceTargets=await call('scene.targets');
  for (const name of ['unit.Fritz','unit.Rocco','unit.Klaus']) {
    assert.deepEqual((await call('camera.frame '+name)).anchor,entranceTargets[name]);
  }
  assert.deepEqual(await call('unit.get'),{stance:'stand',ap:53});
  assert.equal((await call('unit.stance stand')).ap,53);
  const crouch=await invoke('sskr_command',{command:'unit.stance crouch'});
  assert.deepEqual(JSON.parse(crouch.content[0].text).value,{stance:'crouch',ap:52});
  assert.deepEqual(await call('unit.stance crouch'),{stance:'crouch',ap:52});
  async function awaitClip(id,min,max) {
    const end=Date.now()+6500;
    while(Date.now()<end) {
      const observed=await call('render.info');
      if(observed.clip===id && observed.progress>=min && observed.progress<=max) return observed;
      await new Promise(resolve=>setTimeout(resolve,30));
    }
    throw Error('Animation did not reach clip '+id+' between '+min+' and '+max);
  }
  await awaitClip(685,0.999,1);
  assert.deepEqual(await call('unit.stance stand'),{stance:'stand',ap:51});
  const rising=await awaitClip(661,0.1,0.65);
  const later=await awaitClip(661,0.7,0.99);
  assert.ok(later.progress>rising.progress);
  await awaitClip(687,0,1);
  assert.equal((await invoke('sskr_command',{command:'campaign.goal 6'})).isError,true);
  const finished=once(mcp,'close');
  mcp.stdin.end();
  assert.equal((await finished)[0],0);
  console.log('PASS: CLI and MCP share one live WASM world; camera poses, frames, goals, stance/AP, invalid input and PNG readback verified.');
} finally {
  if(mcp && mcp.exitCode===null) mcp.kill();
  await request({op:'stop'}).catch(()=>{});
}
