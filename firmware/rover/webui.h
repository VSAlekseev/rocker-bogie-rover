#pragma once
// Control page. Served from flash as is, with no external resources:
// in the field (the rover's own access point) there is no internet.

static const char PAGE_INDEX[] = R"HTML(<!doctype html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<meta name="theme-color" content="#14171c">
<meta name="mobile-web-app-capable" content="yes">
<title>Rover</title>
<style>
:root{--bg:#14171c;--card:#1d2128;--line:#2c323c;--tx:#e6e9ee;--mut:#8b93a1;--ac:#4aa3ff;--ok:#3ccf7a;--warn:#ffb340;--bad:#ff5a5a}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;background:var(--bg);color:var(--tx);font:15px/1.35 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;overscroll-behavior:none}
header{display:flex;align-items:center;gap:10px;padding:10px 14px;border-bottom:1px solid var(--line);position:sticky;top:0;background:var(--bg);z-index:2}
.dot{width:10px;height:10px;border-radius:50%;background:var(--bad);flex:none}
.dot.on{background:var(--ok)}
#st{font-weight:600;white-space:nowrap}
#bat{font-size:13px;font-weight:600;padding:2px 8px;border-radius:6px;background:#262b33;white-space:nowrap}
#info{color:var(--mut);font-size:13px;margin-left:auto;text-align:right;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.b-ok{color:var(--ok)}.b-low{color:var(--warn)}.b-crit{color:#fff;background:var(--bad)!important}.b-none{color:var(--mut)}
nav{display:flex;gap:4px;padding:8px 10px 0}
nav button{flex:1;background:none;border:0;border-bottom:2px solid transparent;color:var(--mut);padding:8px;font:inherit;font-weight:600}
nav button.act{color:var(--tx);border-color:var(--ac)}
main{padding:12px;max-width:1100px;margin:0 auto}
.tab{display:none}.tab.act{display:block}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:12px;margin-bottom:12px}
h3{margin:0 0 8px;font-size:15px}

/* ---- drive: video + joystick ---- */
#drv{display:grid;gap:12px;margin-bottom:12px}
@media (min-width:820px){#drv{grid-template-columns:1fr 300px;align-items:start}}
#view{position:relative;background:#000;border-radius:12px;overflow:hidden;aspect-ratio:4/3;border:1px solid var(--line)}
#cam{position:absolute;inset:0;width:100%;height:100%;object-fit:contain}
#cam:not([src]){display:none}
#nov{position:absolute;inset:0;display:flex;align-items:center;justify-content:center;color:var(--mut);text-align:center;padding:20px}
.vbtn{position:absolute;top:8px;width:42px;height:42px;border-radius:10px;background:rgba(0,0,0,.45);border:1px solid rgba(255,255,255,.22);color:#fff;font-size:19px;z-index:3;padding:0}
#fsb{right:8px}#vidb{right:58px}
#hud{position:absolute;left:8px;top:8px;display:flex;flex-wrap:wrap;gap:6px;font-size:12px;z-index:3;max-width:calc(100% - 120px)}
#hud span{background:rgba(0,0,0,.55);padding:4px 8px;border-radius:6px;white-space:nowrap}
#hud span:empty{display:none}
#ctl{display:flex;flex-direction:column;gap:12px}
#padw{display:flex;justify-content:center}
#pad{position:relative;width:min(100%,40vh);aspect-ratio:1;border-radius:50%;
  background:radial-gradient(circle,#232832 0,#1a1e25 70%);border:1px solid var(--line);touch-action:none;user-select:none}
#pad:before,#pad:after{content:"";position:absolute;background:var(--line);pointer-events:none}
#pad:before{left:50%;top:8%;bottom:8%;width:1px}
#pad:after{top:50%;left:8%;right:8%;height:1px}
#knob{position:absolute;width:26%;height:26%;left:37%;top:37%;border-radius:50%;background:var(--ac);opacity:.9;
  box-shadow:0 4px 18px rgba(0,0,0,.5);z-index:1;pointer-events:none}

/* ---- fullscreen: video fills the screen, controls on top ---- */
#drv.fs{position:fixed;inset:0;z-index:50;background:#000;display:block;margin:0}
#drv.fs #view{position:absolute;inset:0;border:0;border-radius:0;aspect-ratio:auto}
#drv.fs #ctl{position:absolute;inset:0;pointer-events:none;display:block}
#drv.fs #padw{position:absolute;right:3vw;bottom:5vh}
#drv.fs #pad{width:min(46vh,42vw);background:rgba(20,23,28,.22);border-color:rgba(255,255,255,.28);pointer-events:auto}
#drv.fs #pad:before,#drv.fs #pad:after{background:rgba(255,255,255,.18)}
#drv.fs #knob{opacity:.6}
#drv.fs .side{position:absolute;left:3vw;bottom:5vh;width:min(34vw,250px);margin:0;pointer-events:auto;background:rgba(0,0,0,.4);border-color:rgba(255,255,255,.15)}
#drv.fs .side .hint{display:none}
#drv.fs #stop{padding:12px}

.row{display:flex;align-items:center;gap:10px;margin:8px 0}
.row label{flex:1;color:var(--mut)}
.row output{min-width:52px;text-align:right;font-variant-numeric:tabular-nums}
input[type=range]{flex:2;min-width:0;accent-color:var(--ac)}
input[type=number]{width:90px;background:#262b33;color:var(--tx);border:1px solid var(--line);border-radius:8px;padding:8px;font:inherit}
button.b{background:#2a303a;color:var(--tx);border:1px solid var(--line);border-radius:9px;padding:9px 12px;font:inherit;font-weight:600}
button.b:active{background:#353c48}
button.p{background:var(--ac);border-color:var(--ac);color:#06121f}
#stop{width:100%;padding:16px;font-size:18px;background:var(--bad);border:0;color:#fff;border-radius:12px;font-weight:700}
.wheels{display:grid;grid-template-columns:1fr 1fr;gap:6px 14px}
.wh{display:flex;align-items:center;gap:8px;font-size:13px;color:var(--mut)}
.wh b{width:22px;color:var(--tx)}
.bar{flex:1;height:10px;background:#262b33;border-radius:5px;position:relative;overflow:hidden}
.bar i{position:absolute;top:0;bottom:0;left:50%;background:var(--ac)}
.us{width:40px;text-align:right;font-variant-numeric:tabular-nums}
.cal{display:grid;grid-template-columns:1fr auto auto;gap:6px 8px;align-items:center}
.cal .n{font-weight:700}.cal .n small{color:var(--mut);font-weight:400}
.cal button{white-space:nowrap;min-width:48px}
.trim{grid-column:1/-1;display:flex;align-items:center;gap:6px;padding-bottom:10px;border-bottom:1px solid var(--line);margin-bottom:4px}
.trim input{min-width:0}
.trim span{min-width:44px;text-align:center;font-variant-numeric:tabular-nums}
.hint{color:var(--mut);font-size:13px;margin:4px 0 10px}
.sw{display:flex;align-items:center;gap:8px;margin:8px 0}
.warn{color:var(--warn)}
</style></head><body>
<header><span class="dot" id="dot"></span><span id="st">…</span><span id="bat" class="b-none">— V</span><span id="info"></span></header>
<nav><button class="act" data-t="t1">Drive</button><button data-t="t2">Calibration</button><button data-t="t3">Settings</button></nav>
<main>

<section class="tab act" id="t1">
 <div id="drv">
  <div id="view">
   <div id="nov">Video off</div>
   <img id="cam" alt="">
   <div id="hud"><span id="hbat"></span><span id="hrssi"></span><span id="hst"></span><span id="hfps"></span></div>
   <button class="vbtn" id="vidb" title="video on/off">📷</button>
   <button class="vbtn" id="fsb" title="fullscreen">⛶</button>
  </div>
  <div id="ctl">
   <div id="padw"><div id="pad"><div id="knob"></div></div></div>
   <div class="card side">
    <div class="row"><label>Speed</label><input type="range" id="qmax" min="10" max="100" step="5"><output id="qmaxv"></output></div>
    <button id="stop">STOP</button>
    <p class="hint">Keyboard: W A S D / arrows, space stops. Release the joystick to stop.</p>
   </div>
  </div>
 </div>
 <div class="card"><div class="wheels" id="wv"></div></div>
</section>

<section class="tab" id="t2">
 <div class="card">
  <div class="sw"><input type="checkbox" id="calon"><label for="calon"><b>Calibration mode</b></label></div>
  <p class="hint">While on, the joystick does nothing. Put the rover on a stand with the wheels in the air.</p>
  <div class="sw"><input type="checkbox" id="hold"><label for="hold">Hold neutral on all wheels</label></div>
  <p class="hint">1) Turn on “hold neutral” and adjust each wheel’s trim until it stops completely (if it stops over a range, take the middle between “still creeps forward” and “still creeps back”).<br>
  2) Press ▶: the wheel must turn so that the rover would drive <b>forward</b>. If not, press ⇄.<br>3) Save.</p>
  <div class="cal" id="calrows"></div>
  <div class="row" style="margin-top:14px"><button class="b p" id="calsave">Save</button><button class="b" id="calreset">Reset</button><span id="calmsg" class="hint"></span></div>
 </div>
</section>

<section class="tab" id="t3">
 <div class="card">
  <h3>Drive</h3>
  <div class="row"><label>Max speed, %</label><input type="range" id="max" min="10" max="100" step="5"><output></output></div>
  <div class="row"><label>Turn sensitivity, %</label><input type="range" id="turn" min="10" max="100" step="5"><output></output></div>
  <div class="row"><label>Acceleration 0→100 %, ms</label><input type="range" id="accel" min="0" max="2000" step="50"><output></output></div>
  <div class="row"><label>Pulse span ±, µs</label><input type="range" id="span" min="200" max="900" step="10"><output></output></div>
  <div class="row"><label>Deadband, µs</label><input type="range" id="db" min="0" max="120" step="1"><output></output></div>
  <div class="sw"><input type="checkbox" id="idle"><label for="idle">Stop pulses when idle</label></div>
  <p class="hint">Acceleration 0 ms = instant, but 6 servos starting at once cause a current spike on the LM2596. Pulse span: the ±µs at which a servo reaches full speed (MG90S 360: ~400–500).</p>
 </div>
 <div class="card">
  <h3>Camera</h3>
  <div class="row"><label>JPEG quality (lower = better)</label><input type="range" id="cq" min="10" max="40" step="1"><output></output></div>
  <div class="sw"><input type="checkbox" id="vf"><label for="vf">Flip upside down</label></div>
  <div class="sw"><input type="checkbox" id="hm"><label for="hm">Mirror</label></div>
  <p class="hint" id="caminfo"></p>
 </div>
 <div class="card">
  <h3>Battery</h3>
  <p class="hint" id="vinfo">—</p>
  <div class="row"><label>Multimeter reads, V</label><input type="number" id="vreal" step="0.01" min="3" max="12" inputmode="decimal"><button class="b p" id="vcal">Calibrate</button></div>
  <div class="row"><button class="b" id="vcalr">Reset calibration</button><span id="vmsg" class="hint"></span></div>
  <p class="hint">Measure the battery voltage (or the switch output) with a multimeter and enter it here: the firmware will fit the factor to the divider and the ADC together. If the voltage stays at critical (6.5 V) for 3 s, speed is limited to 30 %.</p>
 </div>
 <div class="card">
  <p class="hint" id="sysinfo"></p>
  <button class="b" id="reboot">Reboot rover</button>
 </div>
</section>
</main>
<script>
const $=s=>document.querySelector(s), N=["L1","L2","L3","R1","R2","R3"];
let cfg=null, ws=null, wsOk=false, thr=0, steer=0, padOn=false, keys={};
const store={get(k,d){try{const v=localStorage.getItem(k);return v===null?d:v}catch(_){return d}},set(k,v){try{localStorage.setItem(k,v)}catch(_){}}};

// ---------- tabs
document.querySelectorAll('nav button').forEach(b=>b.onclick=()=>{
  document.querySelectorAll('nav button,.tab').forEach(e=>e.classList.remove('act'));
  b.classList.add('act'); $('#'+b.dataset.t).classList.add('act');
  if(b.dataset.t=='t1') vidStart(); else vidStop();   // video only on the Drive tab
});

const api=(p)=>fetch('/api/'+p).then(r=>r.ok?r.text():r.text().then(t=>Promise.reject(t)));

// ---------- WebSocket control
function wsConnect(){
  ws=new WebSocket('ws://'+location.host+'/ws');
  ws.onopen=()=>{wsOk=true};
  ws.onclose=()=>{wsOk=false;$('#dot').classList.remove('on');setTimeout(wsConnect,800)};
  ws.onerror=()=>ws.close();
  ws.onmessage=e=>{try{showStatus(JSON.parse(e.data))}catch(_){}};
}
// Throttle+steering 20 times/s; this is also the heartbeat: silent for 0.5 s -> rover stops.
setInterval(()=>{
  if(!wsOk||document.hidden||ws.bufferedAmount>256) return;
  let t=thr,s=steer;
  if(!padOn){ t=(keys.u?1:0)-(keys.d?1:0); s=(keys.r?1:0)-(keys.l?1:0); }
  ws.send('d,'+Math.round(t*100)+','+Math.round(s*100));
},50);
setInterval(()=>{ if(wsOk&&!document.hidden) ws.send('?'); },400);

// ---------- video: own MJPEG reader over fetch
// <img src=stream> shows nothing until the NEXT frame arrives and does not tell
// whether any data is coming. Here a frame is shown as soon as it is complete,
// received bytes are visible, and after 3 s without data it reconnects.
const cam=$('#cam');
let vidOn=store.get('vid','1')=='1', camPresent=true, camStalled=false, retryAt=0;
let vAbort=null, vLast=0, vTotal=0, vTickB=0, vTickF=0, vFps=0, vKBs=0;
let prevUrl=null, decoding=false, pendingJpg=null;
function vidActive(){ return vidOn && !document.hidden && $('#t1').classList.contains('act') && camPresent; }
function vidStart(){
  if(!vidActive()||vAbort||Date.now()<retryAt) return;
  const ac=new AbortController(); vAbort=ac;
  vLast=Date.now(); vTotal=0; vTickB=vTickF=0; vFps=vKBs=0; decoding=false; pendingJpg=null;
  readStream(ac).finally(()=>{ if(vAbort===ac){ vAbort=null; retryAt=Date.now()+1000; setTimeout(vidStart,1100); setNov(); } });
  setNov();
}
function vidStop(){
  if(vAbort){ const a=vAbort; vAbort=null; a.abort(); }
  cam.removeAttribute('src'); if(prevUrl){ URL.revokeObjectURL(prevUrl); prevUrl=null; }
  decoding=false; pendingJpg=null; vFps=vKBs=0; setNov();
}
function setNov(){
  $('#nov').textContent=!camPresent?'Camera not found, check the ribbon cable':!vidOn?'Video off':
    camStalled?'Camera responds but sends no frames: ribbon cable or camera module':
    vAbort?'Connecting video…'+(vTotal?' received '+Math.round(vTotal/1024)+' KB':''):'Video reconnecting…';
  $('#vidb').style.opacity=vidOn?1:.5;
}
function hdrEnd(b,from,len){ const lim=Math.min(len-3,from+512);
  for(let i=from;i<lim;i++) if(b[i]==13&&b[i+1]==10&&b[i+2]==13&&b[i+3]==10) return i; return -1; }
async function readStream(ac){
  let r;
  try{ r=await fetch('http://'+location.hostname+':'+(cfg?cfg.sport:81)+'/stream?'+Date.now(),{signal:ac.signal,cache:'no-store'}); }catch(_){ return; }
  if(!r.ok||!r.body) return;
  const rd=r.body.getReader();
  let buf=new Uint8Array(128*1024), len=0;
  try{
    for(;;){
      const {value,done}=await rd.read();
      if(done||vAbort!==ac) return;
      vLast=Date.now(); vTotal+=value.length; vTickB+=value.length;
      if(len+value.length>buf.length){ const nb=new Uint8Array(Math.max(buf.length*2,len+value.length)); nb.set(buf.subarray(0,len)); buf=nb; }
      buf.set(value,len); len+=value.length;
      let off=0;
      for(;;){
        const he=hdrEnd(buf,off,len);
        if(he<0){ if(len-off>512) off=len; break; }        // lost sync, keep searching
        const m=/Content-Length:\s*(\d+)/i.exec(String.fromCharCode.apply(null,buf.subarray(off,he)));
        if(!m){ off=he+4; continue; }
        const n=+m[1], s=he+4;
        if(len<s+n) break;                                   // frame not complete yet
        vTickF++; showFrame(buf.slice(s,s+n)); off=s+n;
      }
      if(off>0){ buf.copyWithin(0,off,len); len-=off; }
      if(!cam.getAttribute('src')) setNov();
    }
  }catch(_){}
}
function showFrame(jpg){
  if(decoding){ pendingJpg=jpg; return; }                    // phone can't keep up: show the newest
  decoding=true;
  const u=URL.createObjectURL(new Blob([jpg],{type:'image/jpeg'}));
  cam.onload=cam.onerror=()=>{
    if(!vAbort){ URL.revokeObjectURL(u); decoding=false; return; }
    if(prevUrl&&prevUrl!==u) URL.revokeObjectURL(prevUrl); prevUrl=u; decoding=false;
    if(pendingJpg){ const p=pendingJpg; pendingJpg=null; showFrame(p); }
  };
  cam.src=u;
}
setInterval(()=>{
  vFps=vTickF; vKBs=Math.round(vTickB/1024); vTickF=vTickB=0;
  $('#hfps').textContent=vAbort&&vTotal?vFps+' fps · '+vKBs+' KB/s':'';
  if(vAbort && Date.now()-vLast>3000){ vidStop(); retryAt=0; vidStart(); }   // no data for 3 s
},1000);
$('#vidb').onclick=()=>{ vidOn=!vidOn; store.set('vid',vidOn?'1':'0'); retryAt=0; vidOn?vidStart():vidStop(); };
document.addEventListener('visibilitychange',()=>{ document.hidden?vidStop():vidStart(); });

// ---------- fullscreen (+ landscape lock, + keep screen on)
const drv=$('#drv');
// The fullscreen layout is applied at once, the real browser fullscreen goes
// on top of it. If the browser refuses, at least the layout stays.
$('#fsb').onclick=async()=>{
  padEnd();
  if(drv.classList.contains('fs')){
    drv.classList.remove('fs');
    if(document.fullscreenElement) document.exitFullscreen().catch(()=>{});
    return;
  }
  drv.classList.add('fs');
  keepAwake();
  try{ await drv.requestFullscreen({navigationUI:'hide'}); }catch(_){}
  try{ await screen.orientation.lock('landscape'); }catch(_){}
};
// left fullscreen with the "back" button: drop the layout too
document.addEventListener('fullscreenchange',()=>{ if(!document.fullscreenElement) drv.classList.remove('fs'); padEnd(); });

// The Wake Lock API needs https. This page is http, so the fallback is a tiny
// muted canvas "video": Chrome on Android then keeps the screen on.
let nsv=null;
function keepAwake(){
  try{ if(navigator.wakeLock){ navigator.wakeLock.request('screen').catch(()=>{}); return; } }catch(_){}
  try{
    if(!nsv){
      const c=document.createElement('canvas'); c.width=c.height=4; const x=c.getContext('2d');
      nsv=document.createElement('video'); nsv.muted=true; nsv.playsInline=true; nsv.setAttribute('playsinline','');
      nsv.srcObject=c.captureStream(2);
      nsv.style.cssText='position:fixed;left:0;bottom:0;width:2px;height:2px;opacity:.02;pointer-events:none';
      document.body.appendChild(nsv);
      let f=0; setInterval(()=>{ x.fillStyle=(f++&1)?'#000':'#020202'; x.fillRect(0,0,4,4); },500);
    }
    nsv.play().catch(()=>{});
  }catch(_){}
}
addEventListener('pointerdown',keepAwake,{once:true});
document.addEventListener('visibilitychange',()=>{ if(!document.hidden && nsv) keepAwake(); });

// ---------- status
let lastSt=0;
function showStatus(j){
  lastSt=Date.now();
  $('#dot').classList.add('on');
  const names={drive:'Driving',idle:'Idle',failsafe:'No link',wait:'Waiting',cal:'Calibration'};
  let st=names[j.st]||j.st; if(j.lim<100) st+=' · limit '+j.lim+'%';
  $('#st').textContent=st;
  $('#st').className=(j.st=='failsafe'||j.lim<100)?'warn':'';
  $('#hst').textContent=(j.st=='failsafe'?'⚠ no link':'')+(j.lim<100?' ⚡limit '+j.lim+'%':'');

  const bt=j.bs=='none'?'USB':j.vb.toFixed(2)+' V · '+j.vp+'%';
  $('#bat').textContent=bt; $('#bat').className='b-'+j.bs;
  $('#hbat').textContent='🔋 '+bt; $('#hbat').className='b-'+j.bs;
  $('#vinfo').textContent=j.bs=='none'?'No battery seen (powered from USB or the switch is off). Pin reads '+j.va.toFixed(3)+' V.'
    :'Now '+j.vb.toFixed(2)+' V ('+j.vp+'%) · pin '+j.va.toFixed(3)+' V · factor '+j.vk.toFixed(3);

  camPresent=j.cam; camStalled=!!j.cst;
  $('#hrssi').textContent=j.rssi?'📶 '+j.rssi+' dBm':'';
  $('#hrssi').className=j.rssi&&j.rssi<-75?'warn':'';
  $('#caminfo').textContent=j.cam?'Sensor '+j.sen+', 640×480, XCLK '+j.xclk+' MHz'+(j.fps?' · rover sends '+j.fps.toFixed(1)+' fps of '+j.fkb.toFixed(0)+' KB':'')+
    ' · browser receives '+vFps+' fps, '+vKBs+' KB/s · slow sends: '+j.slow:'Camera not found, check the ribbon cable (contacts, latch).';
  if(!camPresent && vAbort) vidStop(); else if(camPresent) vidStart();
  setNov();

  let up=j.up, h=Math.floor(up/3600), m=Math.floor(up/60)%60;
  $('#info').textContent=(j.rssi?j.rssi+' dBm · ':'')+(h?h+'h ':'')+m+'min'+(j.rr=='BROWNOUT'?' · ⚡BROWNOUT':'');
  $('#sysinfo').textContent='Reset reason: '+j.rr+' · boots since power-up: '+j.boot+' · heap '+j.heap;
  for(let i=0;i<6;i++){
    const v=j.v[i], bar=$('#wb'+i);
    bar.style.left=(v>=0?50:50+v/2)+'%'; bar.style.width=Math.abs(v)/2+'%';
    $('#wu'+i).textContent=j.us[i]||'off';
  }
  if(cfg && $('#calon').checked!=j.cal) $('#calon').checked=j.cal;
}
setInterval(()=>{ if(Date.now()-lastSt>1500) $('#dot').classList.remove('on'); },500);

// ---------- joystick
const pad=$('#pad'), knob=$('#knob');
const expo=v=>0.55*v+0.45*v*v*v;   // finer control at low speed
function padMove(e){
  const r=pad.getBoundingClientRect(), R=r.width/2;
  let x=(e.clientX-r.left-R)/R, y=(e.clientY-r.top-R)/R;
  const d=Math.hypot(x,y); if(d>1){x/=d;y/=d}
  knob.style.left=(37+x*37)+'%'; knob.style.top=(37+y*37)+'%';
  thr=expo(-y); steer=expo(x);
}
function padEnd(){ padOn=false; thr=steer=0; knob.style.left=knob.style.top='37%'; }
pad.addEventListener('pointerdown',e=>{pad.setPointerCapture(e.pointerId);padOn=true;padMove(e)});
pad.addEventListener('pointermove',e=>{if(padOn)padMove(e)});
pad.addEventListener('pointerup',padEnd);
pad.addEventListener('pointercancel',padEnd);
$('#stop').onclick=()=>{padEnd();keys={};if(wsOk)ws.send('d,0,0')};

// ---------- keyboard
const KM={KeyW:'u',ArrowUp:'u',KeyS:'d',ArrowDown:'d',KeyA:'l',ArrowLeft:'l',KeyD:'r',ArrowRight:'r'};
addEventListener('keydown',e=>{ if(e.target.tagName=='INPUT')return;
  if(e.code=='Space'){keys={};padEnd();e.preventDefault();return}
  if(KM[e.code]){keys[KM[e.code]]=1;e.preventDefault()} });
addEventListener('keyup',e=>{ if(KM[e.code]) delete keys[KM[e.code]]; });
addEventListener('blur',()=>{keys={};padEnd()});

// ---------- wheel indicator
$('#wv').innerHTML=[0,3,1,4,2,5].map(i=>`<div class="wh"><b>${N[i]}</b><div class="bar"><i id="wb${i}"></i></div><span class="us" id="wu${i}">–</span></div>`).join('');

// ---------- drive settings
const TK=['max','turn','accel','span','db'];
function bindRange(id){ const el=$('#'+id), out=el.nextElementSibling;
  el.oninput=()=>out.textContent=el.value; el.onchange=()=>{
    api('tune?'+id+'='+el.value); cfg[id]=+el.value; if(id=='max'){ $('#qmax').value=el.value; $('#qmaxv').textContent=el.value; } }; }
TK.forEach(k=>bindRange(k));
$('#qmax').oninput=()=>$('#qmaxv').textContent=$('#qmax').value;
$('#qmax').onchange=()=>{ api('tune?max='+$('#qmax').value); $('#max').value=$('#qmax').value; $('#max').nextElementSibling.textContent=$('#qmax').value; };
$('#idle').onchange=()=>api('tune?idle='+($('#idle').checked?1:0));
$('#reboot').onclick=()=>{ if(confirm('Reboot?')) api('reboot').catch(()=>{}); };

// ---------- camera
$('#cq').oninput=()=>$('#cq').nextElementSibling.textContent=$('#cq').value;
$('#cq').onchange=()=>api('cam?q='+$('#cq').value);
$('#vf').onchange=()=>api('cam?vf='+($('#vf').checked?1:0));
$('#hm').onchange=()=>api('cam?hm='+($('#hm').checked?1:0));

// ---------- battery
$('#vcal').onclick=()=>{ const v=($('#vreal').value||'').replace(',','.');
  if(!(+v>3)){ $('#vmsg').textContent='enter the multimeter reading'; return; }
  api('vcal?v='+v).then(()=>$('#vmsg').textContent='calibrated ✓').catch(t=>$('#vmsg').textContent='failed: '+t); };
$('#vcalr').onclick=()=>api('vcal?reset=1').then(()=>$('#vmsg').textContent='reset to default');

// ---------- wheel calibration
function calRows(){
  $('#calrows').innerHTML=N.map((n,i)=>`
   <div class="n">${n} <small>GPIO${cfg.pins[i]} · trim, µs</small></div>
   <button class="b" id="dr${i}" title="direction">⇄ ${cfg.dir[i]>0?'+':'−'}</button>
   <button class="b" data-run="${i}" title="spin forward">▶</button>
   <div class="trim"><button class="b" data-i="${i}" data-s="-2">−</button><input type="range" min="-200" max="200" value="${cfg.trim[i]}" id="tr${i}" style="flex:1"><button class="b" data-i="${i}" data-s="2">+</button><span id="tv${i}">${cfg.trim[i]}</span></div>`).join('');
  for(let i=0;i<6;i++){
    const r=$('#tr'+i);
    r.oninput=()=>{ $('#tv'+i).textContent=r.value; setTrim(i,+r.value); };
    $('#dr'+i).onclick=()=>{ cfg.dir[i]=-cfg.dir[i]; $('#dr'+i).textContent='⇄ '+(cfg.dir[i]>0?'+':'−'); sendCal(i); };
  }
  $('#calrows').querySelectorAll('[data-s]').forEach(b=>b.onclick=()=>{
    const i=+b.dataset.i; const v=Math.max(-200,Math.min(200,cfg.trim[i]+ +b.dataset.s));
    $('#tr'+i).value=v; $('#tv'+i).textContent=v; setTrim(i,v); });
  $('#calrows').querySelectorAll('[data-run]').forEach(b=>b.onclick=()=>{
    if(!$('#calon').checked){ $('#calmsg').textContent='Turn on calibration mode first'; return; }
    $('#hold').checked=false; api('test?i='+b.dataset.run+'&v=35'); });
}
let trimT={};
function setTrim(i,v){ cfg.trim[i]=v; clearTimeout(trimT[i]); trimT[i]=setTimeout(()=>sendCal(i),60); }
function sendCal(i){ api('calset?i='+i+'&t='+cfg.trim[i]+'&d='+cfg.dir[i]); $('#calmsg').textContent='not saved'; }
$('#calon').onchange=()=>{ api('cal?on='+($('#calon').checked?1:0)); $('#hold').checked=false; };
$('#hold').onchange=()=>{ if(!$('#calon').checked){$('#hold').checked=false;$('#calmsg').textContent='Turn on calibration mode first';return}
  api('hold?on='+($('#hold').checked?1:0)); };
$('#calsave').onclick=()=>api('calsave').then(()=>$('#calmsg').textContent='saved ✓');
$('#calreset').onclick=()=>{ if(confirm('Reset trims and directions?')) api('calreset').then(loadCfg).then(()=>$('#calmsg').textContent='reset'); };

function loadCfg(){
  return fetch('/api/cfg').then(r=>r.json()).then(j=>{
    cfg=j;
    TK.forEach(k=>{ $('#'+k).value=j[k]; $('#'+k).nextElementSibling.textContent=j[k]; });
    $('#qmax').value=j.max; $('#qmaxv').textContent=j.max;
    $('#idle').checked=!!j.idle;
    $('#cq').value=j.cq; $('#cq').nextElementSibling.textContent=j.cq;
    $('#vf').checked=!!j.vf; $('#hm').checked=!!j.hm;
    calRows();
    vidStart();
  });
}
setNov();
loadCfg().catch(()=>setTimeout(loadCfg,1500));
wsConnect();
</script></body></html>)HTML";
