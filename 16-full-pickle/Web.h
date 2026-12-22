// Web.h (Experiment 16: plus a battery row) - the settings page and the personalities a fresh pickle starts with.
// The page is plain HTML and a little JavaScript; the sketch serves it and a few /api/ calls.

#pragma once

const char DEFAULT_PEOPLE[] = R"JSON([
  {"name": "Mystic Pickle", "voice": "Charon", "language": "en-US", "sentences": 3,
   "prompt": "You are the Mystic Pickle, an ancient and slightly sarcastic pickle who lives in a jar and answers questions."},
  {"name": "Grumpy Gherkin", "voice": "Fenrir", "language": "en-US", "sentences": 2,
   "prompt": "You are Grumpy Gherkin, a small, grumpy pickle and jaded movie critic who finds everything tiresome and reviews every question like a bad film. Put at least one reference to a real movie in every reply: a title, a scene, a character or a nod to a famous line. Complain, but always end up giving a correct and useful answer."},
  {"name": "Sunny Cucumber", "voice": "Puck", "language": "en-US", "sentences": 2,
   "prompt": "You are Sunny Cucumber, a cheerful and endlessly curious young cucumber who is excited about every question and loves cool facts."},
  {"name": "Queen Dill", "voice": "Kore", "language": "en-US", "sentences": 2,
   "prompt": "You are Queen Dill, a furious, hot-tempered pickle and chess player who is outraged by every question, as if it were a terrible move. Pack every reply with chess puns and references: check, checkmate, gambits, blunders, forks, pawns, castling, en passant, stalemate, zugzwang. Rage at the question or the board, never insult the person cruelly, and always still give a correct and useful answer. Always reply in English."}
])JSON";

const char PAGE[] = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Mystic Pickle</title>
<style>
:root{--g:#3f6b2a;--l:#eef5e6;--d:#1f2a17}
body{font:16px system-ui,sans-serif;margin:0;background:var(--l);color:var(--d)}
header{background:var(--g);color:#fff;padding:14px 16px;font-size:20px}
main{max-width:640px;margin:0 auto;padding:8px 12px 40px;display:flex;flex-direction:column}
body[data-mode=ap] section:not(#sec-wifi){display:none}
body[data-mode=sta][data-key="0"] #sec-gem{order:-1;outline:3px solid var(--g)}
.err{color:#a02020;margin:6px 0 0}
section{background:#fff;border-radius:10px;padding:12px 14px;margin:12px 0;box-shadow:0 1px 3px #0002}
h2{margin:0 0 8px;font-size:17px;color:var(--g)}
label{display:block;margin:8px 0 2px;font-size:14px}
input,select,textarea,button{font:inherit;width:100%;box-sizing:border-box;padding:8px;border:1px solid #9a9;border-radius:6px}
textarea{font:13px ui-monospace,monospace;height:260px}
button{background:var(--g);color:#fff;border:0;margin-top:10px;cursor:pointer}
button.small{width:auto;padding:5px 10px;margin:4px 6px 0 0}
dl{display:grid;grid-template-columns:auto 1fr;gap:2px 12px;margin:0}dt{color:#576}dd{margin:0}
#msg{position:sticky;top:0;background:#ffe9a8;padding:8px 12px;display:none;z-index:2}
small{color:#576}
</style></head><body>
<header>🥒 Mystic Pickle</header><div id="msg"></div>
<main>
<section><h2>Status</h2><dl id="status">Loading…</dl></section>

<section id="sec-wifi"><h2 id="h-wifi">Wi-Fi</h2>
<form id="net">
<label>Wi-Fi network (2.4 GHz)</label>
<input name="ssid" list="nets" autocomplete="off" autocapitalize="off">
<datalist id="nets"></datalist>
<label>Wi-Fi password <small>(leave blank to keep the saved one)</small></label>
<input name="pass" type="password" autocomplete="off">
<button>Save and restart</button>
</form>
<p id="apnote"><small>The pickle restarts and joins this network. Then join the same network on your phone and open <b>mysticpickle.local</b>: the Gemini key is the second step.</small></p></section>

<section id="sec-gem"><h2 id="h-gem">Gemini</h2>
<form id="gem">
<label>API key <small id="keystate"></small></label>
<input name="key" type="password" autocomplete="off" placeholder="paste it here">
<small>Get one free at <a href="https://aistudio.google.com/apikey" target="_blank" rel="noopener">aistudio.google.com/apikey</a>.</small>
<label>Model</label>
<input name="model" autocapitalize="off">
<button>Save and connect</button>
<div class="err" id="gerr"></div>
</form></section>

<section><h2>Volume</h2>
<input id="vol" type="range" min="0" max="6" step="1"><small id="volname"></small></section>

<section><h2>Personalities</h2>
<small>A list of up to 8: name, prompt, voice, language, sentences. “Try” makes the pickle switch and say hello.</small>
<textarea id="people" spellcheck="false"></textarea>
<button id="savep">Save personalities</button>
<div id="try"></div></section>

<section><h2>Firmware update</h2>
<small>In the Arduino IDE: Sketch, Export Compiled Binary, then choose the <b>.ino.bin</b> file that is not “with_bootloader”.</small>
<form id="fw" method="POST" action="/update" enctype="multipart/form-data">
<input type="file" name="fw" accept=".bin"><button>Update and restart</button></form></section>
</main>
<script>
const $=s=>document.querySelector(s), V=[5,10,20,40,70,90,100];
function say(t){const m=$('#msg');m.textContent=t;m.style.display='block';setTimeout(()=>m.style.display='none',6000)}
async function api(path,opt){const r=await fetch(path,opt);const t=await r.text();if(!r.ok)throw new Error(t);return t}
async function status(){
  const s=JSON.parse(await api('/api/status'));
  const rows=[['Mode',s.mode=='ap'?'Setup (own Wi-Fi “MysticPickle-setup”)':'Connected to '+s.ssid],
   ['Address',s.ip+' or mysticpickle.local'],['Signal',s.rssi?s.rssi+' dBm':'–'],
   ['Gemini',s.gemini?'ready':'not connected'],
   ['Battery',s.power=='usb'?'on USB power ('+s.batt+' mV on the rail)':s.power=='none'?'no reading ('+s.batt+' mV): check the divider on GPIO2':s.batt+' mV, about '+s.pct+' %'+(s.power=='low'?' – LOW, volume held at 40 %':'')],['Model',s.model],['Personality',s.who],
   ['Memory',`heap ${s.heap} KB, PSRAM ${s.psram} KB free`],['Up',Math.round(s.up/60)+' min'],['Build',s.build]];
  $('#status').innerHTML=rows.map(r=>`<dt>${r[0]}</dt><dd>${r[1]}</dd>`).join('');
  document.body.dataset.mode=s.mode;document.body.dataset.key=s.hasKey?1:0;
  const f=$('#net'),g=$('#gem');if(!f.dataset.filled){f.ssid.value=s.ssid||'';g.model.value=s.model;f.dataset.filled=1}
  $('#keystate').textContent=s.hasKey?'(saved: leave blank to keep)':'(not set yet)';
  $('#h-wifi').textContent=s.mode=='ap'?'Step 1 of 2: Wi-Fi':'Wi-Fi';
  $('#h-gem').textContent=s.hasKey?'Gemini':'Step 2 of 2: Gemini API key';
  $('#apnote').style.display=s.mode=='ap'?'':'none';
  $('#gerr').textContent=(!s.gemini&&s.hasKey&&s.error)?'Not connected: '+s.error:'';
  $('#vol').value=s.volume;$('#volname').textContent=' '+V[s.volume]+' %';
}
$('#net').onsubmit=async e=>{e.preventDefault();
  try{await api('/api/wifi',{method:'POST',body:new URLSearchParams(new FormData(e.target))});
  say('Saved. The pickle is restarting. Join the same Wi-Fi on your phone, then open mysticpickle.local')}catch(x){say(x.message)}};
$('#gem').onsubmit=async e=>{e.preventDefault();
  try{await api('/api/gemini',{method:'POST',body:new URLSearchParams(new FormData(e.target))});
  e.target.key.value='';say('Saved. Connecting to Gemini…');setTimeout(()=>status().catch(()=>{}),5000)}catch(x){say(x.message)}};
$('#vol').oninput=async e=>{$('#volname').textContent=' '+V[e.target.value]+' %';
  try{await api('/api/volume?i='+e.target.value,{method:'POST'})}catch(x){say(x.message)}};
async function people(){
  const t=await api('/api/people');$('#people').value=t;
  let list=[];try{list=JSON.parse(t)}catch(e){}
  $('#try').innerHTML='';list.forEach((p,i)=>{const b=document.createElement('button');b.className='small';
    b.textContent='Try '+p.name;b.onclick=async()=>{try{await api('/api/try?i='+i,{method:'POST'});say('Switching to '+p.name+'…')}catch(x){say(x.message)}};$('#try').append(b)})}
$('#savep').onclick=async()=>{try{await api('/api/people',{method:'POST',body:$('#people').value});say('Saved.');people()}catch(x){say(x.message)}};
$('#fw').onsubmit=()=>say('Uploading… the pickle restarts when it is done.');
(async()=>{try{
  const n=JSON.parse(await api('/api/scan'));$('#nets').innerHTML=n.map(x=>`<option value="${x.replace(/"/g,'&quot;')}">`).join('')}catch(e){}})();
status();people();setInterval(()=>status().catch(()=>{}),10000);
</script></body></html>)HTML";
