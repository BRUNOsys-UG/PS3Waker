// SPDX-License-Identifier: GPL-3.0-only
// PS3Waker — original project concept and development: Benedikt Hübschen (BRUNOsys).
// See NOTICE for attribution.
#pragma once

// Self-contained portal: no external fonts, scripts, images or CDN.
static const char kPortalHead[] = R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="theme-color" content="#16191e"><title>BRUNOsys - PS3Waker</title><style>
:root{
  color-scheme:dark;font:16px/1.5 system-ui,-apple-system,sans-serif;
  --bg:#17191e;--panel:#24272e;--line:#444953;--text:#f0f3f7;--muted:#b7c0cc;
  --blue:#91c9ff;--cyan:#478dd1;--silver:#c2c7d0;--surface:#191d24;
  --focus:#91c9ff;--danger:#ff9da7;
}
*{box-sizing:border-box}
body{margin:0;background:linear-gradient(145deg,#272e3b 0,#1d2027 300px,var(--bg) 100%);color:var(--text);padding-bottom:100px}
main{max-width:760px;margin:auto;padding:16px}
header{background:linear-gradient(#252a32,#15181e);border-bottom:2px solid var(--cyan)}
.brand{max-width:760px;margin:auto;display:flex;align-items:center;gap:14px;padding:20px 16px}
.logo{width:42px;height:42px;display:block;flex:none;overflow:visible}
.logo .power-blue{stroke:var(--cyan)}
.logo .power-red{stroke:var(--silver)}
h1{font-size:1.55rem;line-height:1.15;margin:0;color:#e6eaf0;letter-spacing:-.025em}
header small{font-size:.72rem;letter-spacing:.14em;text-transform:uppercase}
h2{font-size:1.12rem;margin:0 0 12px}
h3{font-size:1rem;margin:20px 0 8px}
p{margin:8px 0 14px}
small,.hint{color:var(--muted);font-size:.83rem}
section,details.panel{background:var(--panel);border:1px solid var(--line);border-radius:16px;margin:0 0 14px;padding:16px;box-shadow:0 2px 6px #34434b0b}
details.panel>summary{font-weight:650;font-size:1.05rem;cursor:pointer;min-height:44px;display:flex;align-items:center;justify-content:space-between;gap:8px}
details.panel>summary::after{content:'+';font-size:1.4rem;color:var(--blue)}
details[open].panel>summary::after{content:'−'}
details.panel[open]>summary{margin-bottom:12px;border-bottom:1px solid var(--line)}
.actions{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}
.actions form{margin:0;min-width:0}
.actions button{height:100%;width:100%;min-height:64px}
.hero button{min-height:86px;font-size:1.1rem;border-radius:20px;border-width:2px}
.hero .wake,.save{background:linear-gradient(#355f91,#234369);border-color:#77b6ed;color:#fff}
.hero .manual-menu{grid-column:1/-1}.hero .manual-menu button{min-height:44px;font-size:.95rem;border-radius:10px}
.hero .standby{background:linear-gradient(#3d424c,#2e333d);border-color:#737e8b;color:#f0f3f7}
button,input,select{font:inherit;border:1px solid #8b9da7;border-radius:10px;min-height:44px}
button{padding:10px 12px;background:linear-gradient(#3b414a,#2c3037);color:var(--text);cursor:pointer;font-weight:650;line-height:1.25;box-shadow:0 1px 2px #34434b0d;overflow-wrap:anywhere}
button:not(:disabled):hover{border-color:var(--blue);background:#384d68}
button:focus-visible,input:focus-visible,select:focus-visible,summary:focus-visible,a:focus-visible{outline:3px solid var(--focus);outline-offset:3px}
button:disabled{opacity:.55;cursor:not-allowed}
.save{width:100%;margin-top:12px}
.danger{color:var(--danger);border-color:#c98085}
.danger:not(:disabled):hover{background:#502e37;border-color:var(--danger)}
label{display:flex;flex-direction:column;gap:6px;margin:12px 0}
label:has(input[type=checkbox]){flex-direction:row;align-items:center;justify-content:space-between;min-height:44px}
input:not([type=checkbox]),select{background:var(--surface);color:var(--text);width:100%;min-width:0;padding:10px}
input[type=checkbox]{accent-color:var(--blue);width:24px;height:24px;min-height:0;flex:none}
.status{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin-bottom:12px}
.dot{width:10px;height:10px;border-radius:50%;background:#a0a9af;flex:none}
.dot.online{background:var(--blue)}
.console-power{display:inline-flex;align-items:center;gap:8px;background:var(--surface);border:1px solid var(--line);border-radius:999px;padding:5px 12px;font-size:.86rem;font-weight:600;white-space:nowrap;margin-left:auto}
.console-power::before{content:'';width:9px;height:9px;flex:none;border-radius:50%;background:#8c99a0}
.console-power[data-state=on]::before{background:#25803b}
.console-power[data-state=off]::before{background:#c54d3d}
.subtle{font-size:.86rem;color:var(--muted)}
.notification{position:fixed;z-index:5;bottom:0;left:0;right:0;background:#20252c;border-top:3px solid var(--cyan);padding:12px 16px;box-shadow:0 -4px 20px #34434b24}
.notification.error{border-color:var(--danger)}
.notice-inner{max-width:728px;margin:auto;display:flex;align-items:center;gap:12px}
.notice-inner>div{flex:1;overflow-wrap:anywhere}
.notification button{min-width:44px}
[hidden]{display:none!important}
a{color:var(--blue)}
code{overflow-wrap:anywhere}
.diagnostics{margin-top:15px;color:var(--muted);font-size:.83rem}
.diagnostics>summary{min-height:36px;align-content:center}
section>.diagnostics{border-top:1px solid var(--line);padding-top:6px;margin-top:8px}
.diagnostics .actions{margin:8px 0}
summary{cursor:pointer}
.result-page{margin-top:24px}
.result-page a{display:inline-block;margin-top:12px}
.network-summary,#technical,#probe-result{overflow-wrap:anywhere}
@media(min-width:600px){main{padding:24px}label{flex-direction:row;align-items:center;justify-content:space-between}input:not([type=checkbox]),select{width:52%}.hero button{min-height:100px}.save{width:auto;min-width:160px}}
@media(max-width:420px){.console-power{margin-left:0}}
@media(prefers-reduced-motion:no-preference){button{transition:background .12s,opacity .12s,border-color .12s}}
</style></head><body><header><div class="brand"><svg class="logo" viewBox="0 0 48 48" aria-hidden="true" focusable="false" fill="none" stroke-width="4" stroke-linecap="round"><path class="power-blue" d="M16 10 A18 18 0 0 0 24 44"/><path class="power-red" d="M32 10 A18 18 0 0 1 24 44 M24 4 V23"/></svg><div><small>BRUNOsys</small><h1>PS3Waker</h1></div></div></header><main><noscript><p class="hint">Enable JavaScript for in-page feedback and live status.</p></noscript>)HTML";

static const char kPortalControls[] = R"HTML(<section>
<div class="status"><span class="dot" id="status-dot"></span><strong id="status">Connecting…</strong><span id="console-power" class="console-power" data-state="unknown" aria-live="polite">Console power: Unknown</span></div>
<p id="activity" class="subtle" aria-live="polite"></p>
<div class="actions hero">
<form method="post" action="/power" data-success="Power On requested."><button data-remote class="wake">Power On</button></form>
<form method="post" action="/power/off" data-success="Power Off requested. Waiting for console status."><button data-remote data-power-off class="standby">Power Off</button></form>
<form method="post" action="/power/menu" class="manual-menu" data-success="Power menu requested. Confirm on screen."><button data-remote class="standby">Power menu</button></form>
</div>
<p id="power-off-hint" class="hint" hidden>Power Off requires a successful PS3 ping while power monitoring is enabled.</p>
<p class="hint">Power menu holds PS and keeps the remote connected for navigation. Select Turn Off System on the TV and confirm with Cross or Enter. Use only while the console is on. The connection closes after 30 seconds idle.</p>
<details class="diagnostics" id="controller-panel"><summary>Controller controls</summary><div class="actions">
<form method="post" action="/remote" data-success="PS button requested."><input type="hidden" name="key" value="ps"><button data-remote>PS button</button></form>
<form method="post" action="/remote" data-success="Enter requested."><input type="hidden" name="key" value="enter"><button data-remote data-menu-key>Enter</button></form>
<form method="post" action="/remote" data-success="Cross requested."><input type="hidden" name="key" value="cross"><button data-remote data-menu-key>Cross</button></form>
<form method="post" action="/remote" data-success="Back requested."><input type="hidden" name="key" value="back"><button data-remote data-menu-key>Back</button></form>
<form method="post" action="/remote" data-success="Up requested."><input type="hidden" name="key" value="up"><button data-remote data-menu-key>Up</button></form>
<form method="post" action="/remote" data-success="Down requested."><input type="hidden" name="key" value="down"><button data-remote data-menu-key>Down</button></form>
<form method="post" action="/remote" data-success="Left requested."><input type="hidden" name="key" value="left"><button data-remote data-menu-key>Left</button></form>
<form method="post" action="/remote" data-success="Right requested."><input type="hidden" name="key" value="right"><button data-remote data-menu-key>Right</button></form>
<form method="post" action="/remote" data-success="Play requested."><input type="hidden" name="key" value="play"><button data-remote>Play</button></form>
<form method="post" action="/remote" data-success="Pause requested."><input type="hidden" name="key" value="pause"><button data-remote>Pause</button></form>
<form method="post" action="/remote" data-success="Stop requested."><input type="hidden" name="key" value="stop"><button data-remote>Stop</button></form>
</div><form method="post" action="/remote" data-success="Remote disconnect requested."><input type="hidden" name="key" value="end_remote"><button data-remote data-menu-end hidden>End remote session</button></form></details><details class="diagnostics"><summary>Connection details</summary><p id="technical">Loading…</p>
<p class="hint">The Bluetooth connection diagnostic may wake the PS3. It runs only when requested.</p>
<form method="post" action="/power/probe" data-confirm="This Bluetooth probe may wake the PS3. Continue?" data-success="Probe requested."><button data-remote>Probe connection</button></form>
<p id="probe-result" aria-live="polite">Probe not run</p></details></section>
<details class="panel" id="pairing-panel"><summary>Pairing &amp; reset</summary><p class="hint">On the PS3, open Settings → Accessory Settings → Register BD Remote Control. Start pairing here and complete registration within 60 seconds.</p><div class="actions"><form method="post" action="/pair" data-success="Registration window requested."><button>Start pairing</button></form><form method="post" action="/repair" data-confirm="Remove saved PS3 registration?"><input type="hidden" name="confirm" value="yes"><button>Remove pairing</button></form></div><p class="hint">Factory reset removes the saved PS3 registration and local network settings.</p><form method="post" action="/factory-reset" data-confirm="Remove pairing and restore all settings to defaults?"><input type="hidden" name="confirm" value="yes"><button class="danger">Factory reset</button></form></details>)HTML";

static const char kPortalEnd[] = R"HTML(<details class="diagnostics"><summary>About PS3Waker</summary><p>Original concept and development: Benedikt Hübschen (BRUNOsys). GPL-3.0; no warranty. You may redistribute under the license terms.</p></details></main><aside id="notice" class="notification" hidden role="status" aria-live="polite"><div class="notice-inner"><div id="notice-text"></div><button type="button" id="dismiss" aria-label="Dismiss message">×</button></div></aside><script>
(()=>{'use strict';const $=id=>document.getElementById(id);let submitting=false,restarting=false,updating=false,firstStatus=true,menuWasActive=false;function message(text,error=false,link=''){const n=$('notice');n.hidden=false;n.classList.toggle('error',error);$('notice-text').textContent=text;if(link){const a=document.createElement('a');a.href=link;a.textContent=' Open PS3Waker';$('notice-text').appendChild(a)}}$('dismiss').onclick=()=>$('notice').hidden=true;
function setPower(state){const power=$('console-power');power.dataset.state=state==='on'||state==='off'?state:'unknown';power.textContent='Console power: '+(state==='on'?'On':state==='off'?'Standby':'Unknown')}
async function update(){if(updating||restarting||submitting)return;updating=true;try{const r=await fetch('/status',{cache:'no-store'});if(!r.ok)throw Error();const s=await r.json();if(firstStatus){firstStatus=false;if(!s.paired)$('pairing-panel').open=true;if(s.mode==='ap'||s.mode==='ap-fallback')$('network-panel').open=true}$('status-dot').classList.toggle('online',s.paired);$('status').textContent=s.connected&&!s.powerProbe?.active?'Remote connected':s.paired?'PS3 registered':'Register BD remote';$('activity').textContent=s.activity||'';setPower(s.consolePower);$('power-off-hint').hidden=s.powerOffAllowed!==false;if(s.powerMonitor){const m=s.powerMonitor;const details={disabled:'Disabled',waiting_wifi:'Waiting for home Wi-Fi',waiting_reply:'Waiting for first ping',reply:'Echo reply received',timeout:m.misses+'/3 missed replies'+(!m.validated?' · IP not yet verified':''),error:'ICMP probe unavailable'};$('power-monitor-status').textContent=(m.ip?m.ip+' · ':'')+(details[m.result]||m.result);}$('console-power').title=s.consolePower==='off'?'Standby inferred from missing ICMP replies':'';if(s.menuSession&&!menuWasActive)$('controller-panel').open=true;menuWasActive=!!s.menuSession;for(const b of document.querySelectorAll('[data-remote]')){const end='menuEnd' in b.dataset;const menuKey='menuKey' in b.dataset;if(end)b.hidden=!s.menuSession;b.disabled=!s.paired||!s.bluetoothReady||(s.menuSession?(!s.menuReady||(!menuKey&&!end)):(s.busy||end||("powerOff" in b.dataset&&s.powerOffAllowed===false)));}const probe=s.powerProbe;if(probe){const hex=n=>'0x'+Number(n).toString(16).padStart(2,'0').toUpperCase();$('probe-result').textContent=(probe.active?'Running: ':'Result: ')+probe.result+' · ACL: '+(probe.acl?'yes':'no')+' · L2CAP traffic: '+(probe.hostSignal?'yes':'no')+' · HCI: '+hex(probe.hciStatus)+' · Disconnect: '+hex(probe.disconnectReason)}$('technical').textContent=(s.connected?'Connected':'Disconnected')+' · '+(s.activity||'')+' · Host: '+(s.host||'not saved')+' · Console power: '+s.consolePower+' · Remote battery: '+s.remoteBattery+'/'+s.remoteBatteryMax+' (emulated)';const mode=s.mode==='sta'?'Home Wi-Fi':s.mode==='ap-fallback'?'Setup Wi-Fi (fallback)':s.mode==='ap'?'Setup Wi-Fi':s.mode==='sta-connecting'?'Connecting to Wi-Fi':'Offline';$('network-status').textContent=mode+' · '+s.ip+(s.mqttEnabled?' · MQTT '+(s.mqttConnected?'connected':'offline'):'');}catch(e){$('status-dot').classList.remove('online');$('status').textContent='Device unavailable';$('activity').textContent='';setPower('unknown');$('power-off-hint').hidden=true;$('power-monitor-status').textContent='Device unavailable';for(const b of document.querySelectorAll('[data-remote]'))b.disabled=true;}finally{updating=false}}
for(const f of document.querySelectorAll('form'))f.addEventListener('submit',async e=>{e.preventDefault();if(submitting||restarting)return;if(f.dataset.confirm&&!confirm(f.dataset.confirm))return;submitting=true;const buttons=[...document.querySelectorAll('form button')];buttons.forEach(b=>b.disabled=true);try{const data=new URLSearchParams(new FormData(f));data.set('_ui','1');const r=await fetch(f.action,{method:'POST',body:data,cache:'no-store'});const raw=await r.text();let result={};try{result=JSON.parse(raw)}catch(_){}if(!r.ok){message(result.error||result.message||raw||'Request failed.',true);return}if(result.restart){restarting=true;message(result.message||'Settings saved. Restarting…',false,result.url);$('status').textContent='Restarting…';$('activity').textContent='Reconnect to the selected Wi-Fi network.';return}message(result.message||f.dataset.success||'Request accepted.');if(f.action.endsWith('/network')){for(const input of f.querySelectorAll('input[type=password]'))input.value='';for(const input of f.querySelectorAll('input[name=clear_wifi],input[name=clear_mqtt]'))input.checked=false}}catch(e){message('Could not reach PS3Waker. Check your Wi-Fi connection and try again.',true)}finally{submitting=false;if(!restarting){buttons.forEach(b=>b.disabled=false);update()}}});
// Keep hidden fields enabled so the complete configuration is always submitted.
function visibility(){const mode=document.querySelector('[name=mode]'),mqtt=document.querySelector('[name=mqtt]');if(mode&&$('sta-fields'))$('sta-fields').hidden=mode.value!=='sta';if(mqtt&&$('mqtt-fields'))$('mqtt-fields').hidden=!mqtt.checked}document.querySelector('[name=mode]')?.addEventListener('change',visibility);document.querySelector('[name=mqtt]')?.addEventListener('change',visibility);visibility();update();setInterval(update,2000);})();</script></body></html>)HTML";
