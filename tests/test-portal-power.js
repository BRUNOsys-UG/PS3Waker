'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const source=fs.readFileSync('portal_ui.h','utf8');
const hero=source.match(/<div class="actions hero">([\s\S]*?)<\/div>/)[1];
assert.match(hero,/action="\/power"[^>]*><button data-remote class="wake">Power On/);
assert.match(hero,/action="\/power\/menu"[^>]*><button data-remote class="standby">Power menu/);
assert.match(source,/id="power-off-hint"/);
assert.match(source,/Register BD Remote Control/);
assert.match(source,/action="\/power\/probe" data-confirm="This Bluetooth probe may wake the PS3/);
assert.match(hero,/action="\/power\/off"[^>]*><button data-remote data-power-off class="standby">Power Off/);
assert.doesNotMatch(source,/Wake \+ A|Wii/);
const elements=new Map(),element=id=>{
 if(!elements.has(id))elements.set(id,{classList:{toggle(){},remove(){}},dataset:{},disabled:false,textContent:''});
 return elements.get(id);
};
const forms=[...source.matchAll(/<form method="post" action="([^"]+)"([^>]*)>([\s\S]*?)<\/form>/g)].map(([,path,attrs,content])=>({
 action:'http://ps3waker.local'+path,
 dataset:{success:attrs.match(/data-success="([^"]+)"/)?.[1],confirm:attrs.match(/data-confirm="([^"]+)"/)?.[1]},
 button:{disabled:false,remote:content.includes('data-remote'),dataset:{...(content.includes('data-menu-key')?{menuKey:''}:{}),...(content.includes('data-menu-end')?{menuEnd:''}:{}),...(content.includes('data-power-off')?{powerOff:''}:{})}},
 body:[...content.matchAll(/<input type="hidden" name="([^"]+)" value="([^"]+)"/g)].map(([,k,v])=>[k,v]),
 addEventListener(type,cb){assert.equal(type,'submit');this.submit=cb;}
}));
const remote=forms.filter(f=>f.button.remote).map(f=>f.button);
assert.equal(remote.length,16); // 15 remote actions + diagnostic probe
const end=remote.find(b=>'menuEnd' in b.dataset);
const ordinary=remote.filter(b=>b!==end);
const off=remote.find(b=>'powerOff' in b.dataset);
let status={paired:true,busy:false,bluetoothReady:true,connected:false,consolePower:'unknown',activity:'Ready',mode:'sta',ip:'192.168.1.50'};
let poll, available=true, confirmAllowed=true, calls=[];
const context={
 document:{
  getElementById:element,querySelector(){return null;},
  querySelectorAll(selector){return selector==='form'?forms:selector==='form button'?forms.map(f=>f.button):selector==='[data-remote]'?remote:[];}
 },
 fetch:async(url,opts)=>{calls.push({url,opts});if(url==='/status')return{ok:available,json:async()=>status};return{ok:true,text:async()=>'{}'};},
 URLSearchParams,FormData:class{constructor(f){return f.body;}},
 setInterval(cb){poll=cb;},confirm(){return confirmAllowed;}
};
const flush=()=>new Promise(r=>setImmediate(r));
(async()=>{
 vm.runInNewContext(source.match(/<script>([\s\S]*?)<\/script>/)[1],context);await flush();
 assert.ok(ordinary.every(b=>!b.disabled)&&end.disabled);assert.equal(element('status').textContent,'PS3 registered');
 status={...status,powerOffAllowed:false};await poll();assert.ok(off.disabled&&ordinary.filter(b=>b!==off).every(b=>!b.disabled));assert.equal(element("power-off-hint").hidden,false);
 status={...status,powerOffAllowed:true};await poll();assert.ok(!off.disabled);assert.equal(element("power-off-hint").hidden,true);
 status={...status,busy:true,powerOffActive:true};await poll();assert.ok(remote.every(b=>b.disabled));
 status={...status,busy:false,powerOffActive:false,paired:false};await poll();assert.ok(remote.every(b=>b.disabled));
 status={...status,paired:true,bluetoothReady:false};await poll();assert.ok(remote.every(b=>b.disabled));
 status={...status,bluetoothReady:true};await poll();assert.ok(ordinary.every(b=>!b.disabled)&&end.disabled);
 for(const f of forms.filter(f=>f.button.remote&&!f.dataset.confirm&&f.button!==end)){
  await f.submit({preventDefault(){}});await flush();
  const posted=calls.filter(c=>c.opts.method==='POST').at(-1);
  assert.equal(posted.url,f.action);assert.equal(posted.opts.body.get('_ui'),'1');
  for(const [k,v] of f.body)assert.equal(posted.opts.body.get(k),v);
  assert.ok(element('notice-text').textContent.includes('requested'));
 }
 assert.equal(calls.filter(c=>c.opts.method==='POST').length,14);
 status={...status,busy:true,connected:true,menuSession:true,menuReady:true,remoteBattery:5,remoteBatteryMax:5};
 await poll();assert.equal(element('controller-panel').open,true);
 for(const b of remote)assert.equal(b.disabled,!('menuKey' in b.dataset||'menuEnd' in b.dataset));
 assert.equal(end.hidden,false);assert.match(element('technical').textContent,/Remote battery: 5\/5/);
 status={...status,menuReady:false};await poll();assert.ok(remote.every(b=>b.disabled));
 status={...status,menuReady:true};await poll();
 const endForm=forms.find(f=>f.button===end);await endForm.submit({preventDefault(){}});await flush();
 assert.equal(calls.filter(c=>c.opts.method==='POST').at(-1).opts.body.get('key'),'end_remote');
 status={...status,busy:false,connected:false,menuSession:false,menuReady:false};await poll();assert.ok(end.disabled&&end.hidden);
 const probe=forms.find(f=>f.action.endsWith('/power/probe'));confirmAllowed=false;
 await probe.submit({preventDefault(){}});assert.equal(calls.filter(c=>c.url===probe.action).length,0);
 confirmAllowed=true;await probe.submit({preventDefault(){}});await flush();assert.equal(calls.filter(c=>c.url===probe.action).length,1);
 status={...status,powerProbe:{result:'echo_reply',active:false,acl:true,hostSignal:true,hciStatus:0,disconnectReason:22}};
 await poll();assert.match(element('probe-result').textContent,/echo_reply.*Disconnect: 0x16/);
 assert.equal(element('console-power').textContent,'Console power: Unknown');
 status={...status,consolePower:'on',powerMonitor:{ip:'192.168.1.100',result:'reply',misses:0,validated:true}};
 await poll();assert.equal(element('console-power').textContent,'Console power: On');
 assert.equal(element('power-monitor-status').textContent,'192.168.1.100 · Echo reply received');
 status={...status,consolePower:'off',powerMonitor:{...status.powerMonitor,result:'timeout',misses:3}};
 await poll();assert.equal(element('console-power').textContent,'Console power: Standby');
 assert.match(element('power-monitor-status').textContent,/3\/3 missed replies/);

 available=false;await poll();assert.ok(remote.every(b=>b.disabled));assert.equal(element('status').textContent,'Device unavailable');
 available=true;await poll();assert.ok(ordinary.every(b=>!b.disabled)&&end.disabled);
 console.log('PASS: PS3 portal structure, all 15 action forms and power menu navigation gating, confirmed manual probe, passive status, busy gating, offline recovery and feedback');
})().catch(err=>{console.error(err);process.exitCode=1;});
