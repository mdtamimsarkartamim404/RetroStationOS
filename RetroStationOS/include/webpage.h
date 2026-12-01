#pragma once
#include <pgmspace.h>
// Phone control page (single file, no external libraries).
static const char PHONE_PAGE[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>RetroStation</title><style>
:root{--bg:#0a1230;--card:#1b2240;--ac:#35d0ff;--tx:#fff;--sub:#9fb4d8}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent;touch-action:manipulation}
body{margin:0;background:linear-gradient(#0a1230,#2a1458) fixed;color:var(--tx);font:15px system-ui,sans-serif;min-height:100vh;padding-bottom:70px}
header{display:flex;justify-content:space-between;align-items:center;padding:14px 16px;position:sticky;top:0;background:#0a1230cc;backdrop-filter:blur(8px);z-index:5}
header b{letter-spacing:2px;color:var(--ac)}header span{color:var(--sub);font-size:13px}
#dot{display:inline-block;width:9px;height:9px;border-radius:50%;background:#e5484d;margin-right:8px;transition:background .3s}#dot.ok{background:#30d158}
section{display:none;padding:12px 16px}section.on{display:block;animation:f .25s}
@keyframes f{from{opacity:0;transform:translateY(8px)}to{opacity:1;transform:none}}
#pad{width:min(92vw,56vh);aspect-ratio:1;display:block;margin:6px auto;border-radius:18px;background:#0d1838;border:2px solid var(--ac);touch-action:none}
.row{display:flex;gap:10px;margin:10px 0}
button{flex:1;border:0;border-radius:14px;padding:14px 6px;background:var(--card);color:var(--tx);font-size:16px}
button:active{background:var(--ac);color:#000}.danger{background:#7a1f33}
#grid{display:grid;grid-template-columns:repeat(2,1fr);gap:10px}
.g{display:flex;flex-direction:column;gap:2px;align-items:flex-start;padding:12px;text-align:left}
.g i{width:34px;height:34px;border-radius:10px;margin-bottom:6px}.g small{color:var(--sub);font-size:12px}
.g.run{outline:2px solid var(--ac)}
nav{position:fixed;bottom:0;left:0;right:0;display:flex;gap:6px;padding:8px;background:#0a1230ee}
nav button{padding:12px 4px;font-size:14px}nav button.on{background:var(--ac);color:#000}
.card{background:var(--card);border-radius:16px;padding:14px;margin-bottom:12px}
.card h4{margin:0 0 10px;color:var(--sub);font-weight:600;font-size:13px}
.seg{display:flex;gap:6px}.seg button.on{background:var(--ac);color:#000}
select,input[type=range]{width:100%}select{padding:12px;border-radius:12px;background:#0d1838;color:#fff;border:0}
.sw{display:flex;gap:10px;flex-wrap:wrap}.sw b{width:34px;height:34px;border-radius:50%;border:3px solid transparent}
.sw b.on{border-color:#fff}
.t{display:flex;justify-content:space-between;align-items:center}
</style></head><body>
<header><b>RETROSTATION</b><span><i id=dot></i><span id=lv></span></span></header>
<section id=play class=on>
 <canvas id=pad width=240 height=240></canvas>
 <div class=row><button onclick="sw('l')">&#9664;</button><button onclick="sw('u')">&#9650;</button><button onclick="sw('d')">&#9660;</button><button onclick="sw('r')">&#9654;</button></div>
 <div class=row><button onclick="tap()">TAP</button><button class=danger onclick="stop()">BACK</button></div>
 <p style="color:var(--sub);text-align:center;font-size:13px">Touch the pad like the game screen: tap, drag or swipe.</p>
</section>
<section id=games><div id=grid></div></section>
<section id=set>
 <div class=card><h4>GAME DIFFICULTY</h4><div class=seg><button data-d=0 onclick="set('diff',0)">Easy</button><button data-d=1 onclick="set('diff',1)">Normal</button><button data-d=2 onclick="set('diff',2)">Hard</button></div></div>
 <div class=card><h4>THEME</h4><select id=theme onchange="set('theme',this.value)"></select></div>
 <div class=card><h4>ACCENT COLOUR</h4><div class=sw id=sw></div></div>
 <div class=card><h4>BRIGHTNESS</h4><input id=br type=range min=20 max=255 onchange="set('bright',this.value)"></div>
 <div class="card t"><span>12-hour clock</span><input id=h12 type=checkbox style="width:24px;height:24px" onchange="set('h12',this.checked?1:0)"></div>
</section>
<nav><button class=on data-t=play>Controller</button><button data-t=games>Games</button><button data-t=set>Settings</button></nav>
<script>
const $=s=>document.querySelector(s),$$=s=>[...document.querySelectorAll(s)];
const AC=['#35d0ff','#35d0ff','#2d7cff','#b48cff','#ff5d8f','#ff4d4d','#ff9f1c','#3ddc84','#ffd60a'];
let S={games:[],themes:[]},busy=false,last=0,down=false;
const g=u=>fetch(u).catch(()=>{});
async function load(){try{S=await(await fetch('/api/state')).json();$('#dot').className='ok';render()}catch(e){$('#dot').className=''}}
function render(){
 const cur=S.games.find(x=>x[0]==S.run);$('#lv').textContent=(cur?cur[1]+'  \u00b7  ':'')+'Lv '+S.lvl+'  \u00b7  '+S.xp+' XP';
 $('#grid').innerHTML=S.games.map((x,i)=>'<button class="g '+(S.run==x[0]?'run':'')+'" onclick="launch('+i+')"><i style="background:hsl('+(i*47%360)+' 70% 55%)"></i><b>'+x[1]+'</b><small>'+x[2]+'</small></button>').join('');
 $$('[data-d]').forEach(b=>b.classList.toggle('on',+b.dataset.d==S.diff));
 $('#theme').innerHTML=S.themes.map((t,i)=>'<option value='+i+(i==S.theme?' selected':'')+'>'+t+'</option>').join('');
 $('#sw').innerHTML=AC.map((c,i)=>'<b class="'+(i==S.accent?'on':'')+'" style="background:'+(i?c:'linear-gradient(135deg,#35d0ff,#b48cff)')+'" onclick="set(\'accent\','+i+')"></b>').join('');
 $('#br').value=S.bright;$('#h12').checked=!!S.h12;
}
function show(t){$$('section').forEach(s=>s.classList.toggle('on',s.id==t));$$('nav button').forEach(b=>b.classList.toggle('on',b.dataset.t==t))}
$$('nav button').forEach(b=>b.onclick=()=>show(b.dataset.t));
function launch(i){g('/launch?i='+i).then(()=>{show('play');setTimeout(load,500)})}
function stop(){g('/stop').then(()=>setTimeout(load,400))}
function sw(d){g('/sw?d='+d)}
function tap(){g('/t?s=1&x=120&y=120');setTimeout(()=>g('/t?s=0&x=0&y=0'),90)}
function set(k,v){g('/set?'+k+'='+v).then(()=>setTimeout(load,200))}
const pad=$('#pad'),cx=pad.getContext('2d');
cx.strokeStyle='#1d2c5c';for(let i=1;i<6;i++){cx.beginPath();cx.moveTo(i*40,0);cx.lineTo(i*40,240);cx.moveTo(0,i*40);cx.lineTo(240,i*40);cx.stroke()}
function pos(e){const r=pad.getBoundingClientRect();return[Math.max(0,Math.min(239,Math.round((e.clientX-r.left)/r.width*240))),Math.max(0,Math.min(239,Math.round((e.clientY-r.top)/r.height*240)))]}
function send(s,x,y){if(s==2){if(busy)return;busy=true;fetch('/t?s=2&x='+x+'&y='+y).finally(()=>busy=false)}else g('/t?s='+s+'&x='+x+'&y='+y)}
pad.addEventListener('pointerdown',e=>{pad.setPointerCapture(e.pointerId);down=true;const p=pos(e);send(1,p[0],p[1])});
pad.addEventListener('pointermove',e=>{if(!down)return;const n=Date.now();if(n-last<35)return;last=n;const p=pos(e);send(2,p[0],p[1])});
const up=e=>{if(down){down=false;g('/t?s=0&x=0&y=0')}};
pad.addEventListener('pointerup',up);pad.addEventListener('pointercancel',up);
document.addEventListener('pointerdown',e=>{if(e.target.closest('button'))navigator.vibrate&&navigator.vibrate(8)});
load();setInterval(load,3000);
</script></body></html>)HTML";
