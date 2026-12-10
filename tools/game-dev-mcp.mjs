import { readFile } from 'node:fs/promises';
import { createInterface } from 'node:readline';
import { request, startGame } from './game-dev.mjs';

const scene = {type:'string',enum:['axis','allies','entrance','menu']};
const schema = (properties, required=[]) => ({type:'object',properties,required,additionalProperties:false});
const methods = [
  {name:'sskr_start',description:'Start a visible SSKR game or attach to the existing session. Starting does not reset a running mission.',inputSchema:schema({scene})},
  {name:'sskr_open_scene',description:'Reset this managed game and enter the requested scene through its normal entry.',inputSchema:schema({scene},['scene'])},
  {name:'sskr_status',description:'Read the active session, URL, mission and rendered frame number.',inputSchema:schema({})},
  {name:'sskr_fullscreen',description:'Enter or leave real browser fullscreen; read CSS, framebuffer and GPU texture dimensions.',inputSchema:schema({mode:{type:'string',enum:['on','off','status']}},['mode'])},
  {name:'sskr_command',description:'Invoke a live engine command. Use help to discover methods, arguments and units.',inputSchema:schema({command:{type:'string',minLength:1,maxLength:2048}},['command'])},
  {name:'sskr_screenshot',description:'Observe the next rendered game frame. Return the PNG image and the exact camera pose.',inputSchema:schema({label:{type:'string',pattern:'^[a-zA-Z0-9_-]{1,64}$'}},['label'])},
];
const versions = ['2025-11-25','2025-06-18','2025-03-26','2024-11-05'];
function validate(def, args) {
  if (!args || typeof args!=='object' || Array.isArray(args)) return false;
  const {properties,required}=def.inputSchema;
  if(required.some(key=>!Object.hasOwn(args,key))) return false;
  return Object.entries(args).every(([key,v])=>{
    const type=properties[key];
    return Object.hasOwn(properties,key) && typeof v==='string' && (!type.enum || type.enum.includes(v)) &&
      (!type.pattern || new RegExp(type.pattern).test(v)) && v.length>=(type.minLength||0) && v.length<=(type.maxLength||2048);
  });
}
async function call(name,args) {
  let result;
  switch(name) {
    case 'sskr_start':result=await startGame(args.scene);break;
    case 'sskr_open_scene':result=await request({op:'open',scene:args.scene});break;
    case 'sskr_status':result=await request({op:'status'});break;
    case 'sskr_fullscreen':result=await request({op:'fullscreen',mode:args.mode});break;
    case 'sskr_command':result=await request({op:'call',line:args.command});break;
    case 'sskr_screenshot':result=await request({op:'shot',name:args.label});break;
  }
  const content=[{type:'text',text:JSON.stringify(result)}];
  if(name==='sskr_screenshot' && result.ok) {
    content.push({type:'image',mimeType:'image/png',data:(await readFile(result.value.path)).toString('base64')});
  }
  return {content,isError:!result.ok};
}

export async function runMcp() {
  const input=createInterface({input:process.stdin,crlfDelay:Infinity});
  const send=message=>process.stdout.write(JSON.stringify({jsonrpc:'2.0',...message})+'\n');
  let initialized=false;
  for await (const line of input) {
    let msg;
    try {msg=JSON.parse(line);} catch {send({id:null,error:{code:-32700,message:'Parse error'}});continue;}
    if(!msg || msg.jsonrpc!=='2.0' || typeof msg.method!=='string') {
      send({id:msg?.id??null,error:{code:-32600,message:'Invalid request'}});continue;
    }
    if(msg.id===undefined) continue;
    const id=msg.id;
    if(msg.method==='initialize') {
      if(initialized || typeof msg.params?.protocolVersion!=='string') {
        send({id,error:{code:-32602,message:'Invalid initialize request'}});continue;
      }
      initialized=true;
      const offered=msg.params.protocolVersion;
      send({id,result:{protocolVersion:versions.includes(offered)?offered:versions[0],capabilities:{tools:{}},serverInfo:{name:'sskr-game',version:'1.0'}}});
    } else if(msg.method==='ping') send({id,result:{}});
    else if(!initialized) send({id,error:{code:-32002,message:'Initialize the session first'}});
    else if(msg.method==='tools/list') send({id,result:{tools:methods}});
    else if(msg.method==='tools/call') {
      const def=methods.find(m=>m.name===msg.params?.name), args=msg.params?.arguments??{};
      if(!def || !validate(def,args)) {send({id,error:{code:-32602,message:'Unknown tool or invalid arguments'}});continue;}
      try {send({id,result:await call(def.name,args)});}
      catch(error) {send({id,result:{isError:true,content:[{type:'text',text:error.message}]}});}
    } else send({id,error:{code:-32601,message:'Method not found'}});
  }
}
