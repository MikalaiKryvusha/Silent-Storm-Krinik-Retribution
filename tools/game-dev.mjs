// Local operator for one live SSKR browser. Commands enter WASM through NGlobal.
import { createHash } from 'node:crypto';
import { createReadStream, existsSync, mkdirSync, openSync, closeSync, statSync, chmodSync } from 'node:fs';
import { createServer as httpServer } from 'node:http';
import { createServer as pipeServer, createConnection } from 'node:net';
import { spawn } from 'node:child_process';
import { once } from 'node:events';
import { createRequire } from 'node:module';
import { tmpdir } from 'node:os';
import { extname, join, resolve, sep } from 'node:path';
import { fileURLToPath } from 'node:url';
import { setTimeout as delay } from 'node:timers/promises';
import { tools } from './toolchain.mjs';

const script = fileURLToPath(import.meta.url);
const root = resolve(import.meta.dirname, '..'), dist = join(root, 'build', 'web-terrain');
const session = process.env.KR_DEV_SESSION || 'main';
if (!/^[a-zA-Z0-9_-]{1,48}$/.test(session)) throw Error('Invalid KR_DEV_SESSION');
const output = join(root, 'build', 'game-dev', session);
const key = createHash('sha256').update(root + '\n' + session).digest('hex').slice(0,20);
const endpoint = process.platform === 'win32' ? '\\\\.\\pipe\\sskr-dev-' + key : join(tmpdir(), 'sskr-dev-' + key + '.sock');
const scenes = ['menu','axis','allies','entrance'];

export function request(message) {
  return new Promise((resolveReply,reject) => {
    const socket = createConnection(endpoint);
    let response = '';
    socket.setEncoding('utf8');
    socket.setTimeout(60_000, () => socket.destroy(Error('Game command timed out')));
    socket.once('connect', () => socket.write(JSON.stringify(message) + '\n'));
    socket.on('data', chunk => { response += chunk; });
    socket.once('error', reject);
    socket.once('end', () => {
      try { resolveReply(JSON.parse(response)); }
      catch { reject(Error('Game host closed without a reply')); }
    });
  });
}

export async function startGame(scene = 'axis') {
  if (!scenes.includes(scene)) throw Error('Choose menu, axis, allies or entrance');
  try { return await request({op:'status'}); }
  catch (error) { if (!['ENOENT','ECONNREFUSED'].includes(error.code)) throw error; }
  mkdirSync(output,{recursive:true});
  const log = openSync(join(output,'host.log'),'a');
  const child = spawn(process.execPath,[script,'host',scene],{
    cwd:root, detached:true, windowsHide:true, stdio:['ignore',log,log],
  });
  closeSync(log); child.unref();
  for (let i=0;i<100;i++) {
    await delay(200);
    try { return await request({op:'status'}); }
    catch (error) { if (!['ENOENT','ECONNREFUSED'].includes(error.code)) throw error; }
    if (child.exitCode !== null) break;
  }
  throw Error('Game host did not start. See ' + join(output,'host.log'));
}

function serveBuild() {
  const mime = { '.wasm':'application/wasm','.js':'text/javascript','.html':'text/html; charset=utf-8','.css':'text/css','.json':'application/json','.png':'image/png' };
  return httpServer((req,res) => {
    let file;
    try {
      const path = decodeURIComponent(new URL(req.url,'http://127.0.0.1').pathname);
      file = resolve(dist,'.'+(path==='/'?'/index.html':path));
      if (!file.startsWith(dist+sep) || !statSync(file).isFile()) throw Error();
    } catch { res.writeHead(404).end();return; }
    res.writeHead(200,{'Content-Type':mime[extname(file)]||'application/octet-stream','Cache-Control':'no-store'});
    createReadStream(file).on('error',()=>res.destroy()).pipe(res);
  });
}

async function enter(page, url, scene) {
  if (!scenes.includes(scene)) throw Error('Unknown scene');
  await page.goto(url + (scene==='entrance'?'&scene=entrance':''));
  await page.waitForFunction(()=>window.sskrDev?.call('help').ok);
  if (scene==='menu') {
    await page.getByRole('main',{name:'Silent Storm main menu'}).waitFor();
    return;
  }
  if (scene!=='entrance') {
    const menu=page.getByRole('main',{name:'Silent Storm main menu'});
    await menu.getByRole('button',{name:'CAMPAIGN'}).click();
    const campaign=page.getByRole('main',{name:'Campaign options'});
    await campaign.getByRole('button',{name:scene.toUpperCase()}).click();
    await campaign.getByRole('button',{name:'NEXT'}).click();
    const hero=page.getByRole('main',{name:'Character selection'});
    await hero.locator('[data-command="n1male"]').click();
    await hero.getByRole('button',{name:'NEXT'}).click();
    await page.getByRole('main',{name:'Character appearance'}).getByRole('button',{name:'NEXT'}).click();
  }
  await page.waitForFunction(()=>window.sskrDev.call('scene.state').value?.worldReady);
}

async function host(scene) {
  if (!existsSync(join(dist,'kr.wasm'))) throw Error('Build the browser Entrance target first');
  mkdirSync(output,{recursive:true});
  const web=serveBuild();
  let browser,page,url,current,chain=Promise.resolve(),ready;
  const state=()=>page.evaluate(()=>window.sskrDev.call('scene.state'));
  async function handle(message) {
    await ready;
    switch(message.op) {
      case 'status':return {ok:true,value:{session,scene:current,url,state:(await state()).value}};
      case 'call':
        return page.evaluate(line=>window.sskrDev.call(line),message.line);
      case 'open':
        if (!scenes.includes(message.scene)) throw Error('Unknown scene');
        current='loading';
        try { await enter(page,url,message.scene);current=message.scene;return await state(); }
        catch(error) { current='error';throw error; }
      case 'shot': {
        if (typeof message.name!=='string' || !/^[a-zA-Z0-9_-]{1,64}$/.test(message.name)) throw Error('Use a short filename with letters, digits, - or _');
        const before=(await state()).value;
        if (before.worldReady) await page.waitForFunction(n=>window.sskrDev.call('scene.state').value.frame!==n,before.frame);
        const sample=()=>page.evaluate(()=>({
          state:window.sskrDev.call('scene.state').value,
          camera:window.sskrDev.call('camera.get').value??null,
        }));
        const first=await sample();
        const path=join(output,message.name+'.png');
        await page.screenshot({path,animations:'disabled'});
        const last=await sample();
        return {ok:true,value:{path,...last,frames:[first.state.frame,last.state.frame],
          cameraStable:JSON.stringify(first.camera)===JSON.stringify(last.camera)}};
      }
      case 'stop':return {ok:true,value:{stopping:session}};
      default:throw Error('Unknown game host operation');
    }
  }
  const ipc=pipeServer(socket=>{
    socket.on('error',()=>{});
    socket.setEncoding('utf8');
    let input='';
    socket.on('data',function read(chunk) {
      input+=chunk;
      if(input.length>8192) {socket.destroy();return;}
      if(!input.includes('\n')) return;
      socket.removeListener('data',read);
      chain=chain.then(async()=>{
        let message;
        try {
          message=JSON.parse(input);
          const result=await handle(message);
          socket.end(JSON.stringify(result)+'\n',()=>{if(message.op==='stop') void browser.close();});
        } catch(error) {socket.end(JSON.stringify({ok:false,error:error.message})+'\n');}
      });
    });
  });
  try {
    ipc.listen(endpoint);await once(ipc,'listening');
    if(process.platform!=='win32') chmodSync(endpoint,0o600);
    ready=(async()=>{
      web.listen(0,'127.0.0.1');await once(web,'listening');
      url='http://127.0.0.1:'+web.address().port+'/?dev=1';
      const {chromium}=createRequire(import.meta.url)(tools.playwright);
      browser=await chromium.launch({channel:'chromium',headless:process.env.KR_DEV_HEADLESS==='1',args:['--enable-unsafe-webgpu','--ignore-gpu-blocklist']});
      page=await browser.newPage({viewport:{width:1024,height:768}});
      await enter(page,url,scene);current=scene;
    })();
    await ready;
    await Promise.race([once(page,'close'),once(browser,'disconnected')]);
  } finally {
    ipc.close();web.close();if(browser) await browser.close();
  }
}

async function cli([op, ...args]) {
  if(op==='host') return host(args[0]);
  if(op==='mcp') return (await import('./game-dev-mcp.mjs')).runMcp();
  let result;
  if(op==='start') result=await startGame(args[0]);
  else if(op==='open') result=await request({op,scene:args[0]});
  else if(op==='shot') result=await request({op,name:args[0]||'scene'});
  else if(op==='call') result=await request({op,line:args.join(' ')});
  else if(['status','stop'].includes(op)) result=await request({op});
  else {
    console.log('game-dev start [axis|allies|entrance|menu] | open SCENE | status | call COMMAND [ARGS] | shot LABEL | stop | mcp');
    if(op && op!=='help') process.exitCode=2;
    return;
  }
  console.log(JSON.stringify(result,null,2));
  if(!result.ok) process.exitCode=1;
}
if(process.argv[1] && resolve(process.argv[1])===script) {
  cli(process.argv.slice(2)).catch(error=>{
    console.error(['ENOENT','ECONNREFUSED'].includes(error.code)?'No live SSKR session. Run: npm run dev:game -- start':error.message);
    process.exitCode=1;
  });
}
