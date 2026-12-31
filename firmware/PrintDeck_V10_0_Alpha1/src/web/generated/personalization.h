    static const char PERSONAL_HTML[] PROGMEM=R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Personalization studio</title>
<style>
:root{color-scheme:dark;--panel:#192634;--surface:#11202e;--line:#344657;--text:#eef4f8;--muted:#9db0bf;--accent:#54ddbe;--warn:#ffb65c}*{box-sizing:border-box}body{margin:0 auto;max-width:950px;padding:16px;font:15px/1.45 system-ui;background:var(--panel);color:var(--text)}h1{font-size:24px;margin:0 0 5px}h2{font-size:16px;margin:0 0 10px}p,small{color:var(--muted)}a{color:var(--accent)}fieldset{border:1px solid var(--line);border-radius:12px;padding:12px;margin:12px 0;min-width:0}legend{padding:0 5px;font-weight:650}input,select,button{font:inherit;color:var(--text);background:var(--surface);border:1px solid var(--line);padding:8px;border-radius:7px}button{cursor:pointer}button:disabled{opacity:.5;cursor:not-allowed}button.primary{background:var(--accent);color:var(--surface);font-weight:700}input[type=color]{width:68px!important;height:38px!important;padding:3px!important;display:inline-block}input[type=checkbox]{width:auto;accent-color:var(--accent)}input[type=number]{width:85px}input[type=text]{width:100%}label{display:block;margin:7px 0}.palette{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:7px}.palette label{display:flex;align-items:center;justify-content:space-between;gap:8px;min-width:0}.layout{display:grid;grid-template-columns:minmax(0,1.15fr) minmax(0,1fr);gap:14px;align-items:start}.preview{border:1px solid var(--line);border-radius:12px;padding:12px;margin-top:12px;min-width:0}.preview canvas{display:block;width:100%;max-width:480px;height:auto;margin:10px auto;border:5px solid #080c10;border-radius:8px;background:#101820;image-rendering:auto}.views,.actions,.tools{display:flex;gap:6px;flex-wrap:wrap;align-items:center}.views button[aria-pressed=true]{border-color:var(--accent);color:var(--accent)}.views button{font-size:13px;padding:6px 9px}.checks{display:grid;grid-template-columns:1fr 1fr;gap:0 8px}.check{display:flex;align-items:center;gap:5px;margin:5px 0}.warn{color:var(--warn);font-weight:600}.ok{color:var(--accent)}.actions{margin:10px 0}.actions button{flex:1}.help{font-size:12px}.controls{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:5px}.controls select{max-width:100%;width:100%}.preview p{margin:6px 0}.swatch{display:inline-block;width:12px;height:12px;border-radius:3px;border:1px solid var(--line);margin-right:4px}@media(max-width:740px){.layout{grid-template-columns:1fr}.preview{order:-1}.palette label{font-size:13px}.preview canvas{max-width:360px}}@media(max-width:360px){.palette{grid-template-columns:1fr}.controls{grid-template-columns:1fr}}
</style></head><body><h1>Theme &amp; personalization</h1><p id="status" role="status">Loading saved settings…</p>
<form method="post" action="/personal" id="form"><input type="hidden" name="token" id="token">
<div class="layout"><div>
<fieldset id="paletteControls" disabled><legend>Custom palette</legend><div class="tools"><label>Preset <select id="preset"><option value="0">Obsidian</option><option value="1">Cyber</option><option value="2">Industrial</option><option value="3">Ocean</option><option value="4">White</option></select></label><button type="button" id="usePreset">Load colors</button></div>
<div class="palette"><label>Background <input type="color" id="c0" name="c0" required></label><label>Cards <input type="color" id="c1" name="c1" required></label><label>Accent <input type="color" id="c2" name="c2" required></label><label>Nozzle <input type="color" id="c3" name="c3" required></label><label>Bed <input type="color" id="c4" name="c4" required></label></div>
<p id="contrast" class="help" role="status"></p><small>Text and metric colors must contrast with both background and cards. The firmware chooses dark or light text automatically.</small></fieldset>
<fieldset id="saverControls" disabled><legend>Screensaver</legend><div class="controls">
<label>Clock<select id="clock" name="clock"><option value="0">Digital</option><option value="1">Flip</option><option value="2">Analog</option><option value="3">Retro</option></select></label>
<label>Background effect<select id="effect" name="effect"><option value="0">Bokeh</option><option value="1">Starfield</option><option value="2">Rings</option><option value="3">Clean</option></select></label>
<label>Density <input id="count" name="count" type="number" min="4" max="14" step="1" required></label>
<label>Motion<select id="speed" name="speed"><option value="1">Slow</option><option value="2">Normal</option><option value="3">Fast</option></select></label>
<label>Strength (%) <input id="strength" name="strength" type="number" min="25" max="100" step="1" required></label></div>
<label class="check"><input type="checkbox" id="customBubbles" name="customBubbles" value="1"> Use custom effect colors</label>
<div class="palette"><label>Color A <input type="color" id="bubbleA" name="bubbleA"></label><label>Color B <input type="color" id="bubbleB" name="bubbleB"></label></div>
<div class="checks"><label class="check"><input type="checkbox" id="seconds" name="seconds" value="1"> Seconds</label><label class="check"><input type="checkbox" id="date" name="date" value="1"> Date</label><label class="check"><input type="checkbox" id="print" name="print" value="1"> Print progress</label><label class="check"><input type="checkbox" id="room" name="room" value="1"> Room sensor</label></div>
<small>Idle timeout and automatic day/night switching remain in Display settings.</small></fieldset>
<fieldset id="bootControls" disabled><legend>Startup</legend><label>Brand name (1–24 ASCII characters)<input id="brand" name="brand" type="text" maxlength="24" required></label><label>Startup effect <select id="bootStyle" name="bootStyle"><option value="0">Off</option><option value="1">Animated logo</option><option value="2">Minimal logo</option></select></label><small>Only the boot screen changes; the configured printer name stays the same.</small></fieldset>
<div class="actions"><button id="save" name="action" value="save" type="submit" disabled>Save settings</button><button id="apply" class="primary" name="action" value="apply" type="submit" disabled>Save &amp; use Custom</button></div><button id="resetDraft" type="button" disabled>Reset draft</button>
<p class="help">Save keeps your current theme. Save &amp; use Custom selects Custom and turns off automatic White/Obsidian switching. The changes are saved on the monitor.</p></div>
<div class="preview"><h2>TFT preview</h2><div class="views"><button type="button" data-view="printer" aria-pressed="true">Printer</button><button type="button" data-view="saver" aria-pressed="false">Screensaver</button><button type="button" data-view="boot" aria-pressed="false">Startup</button></div>
<canvas id="preview" width="320" height="240" aria-label="320 by 240 TFT layout preview"></canvas><p class="help">320 × 240 • Custom palette draft • Sample print data, not a screenshot of the actual TFT.</p><p class="help" id="paletteState"></p></div></div></form>
<script>
'use strict';
const $=id=>document.getElementById(id),form=$('form'),canvas=$('preview'),g=canvas.getContext('2d');
const presets=[['#090e13','#172029','#42e0ad','#c084fc','#60a5fa'],['#080a1b','#171c34','#22d3ee','#c084fc','#60a5fa'],['#111111','#252525','#fbbf24','#c084fc','#60a5fa'],['#091722','#152e3e','#60beff','#d8b4fe','#93c5fd'],['#ebf0f5','#ffffff','#006f52','#6f30ab','#0858a7']];
const hex=n=>'#'+(n>>>0).toString(16).padStart(6,'0'),numbers=['effect','count','speed','strength','bootStyle'],checks=['seconds','date','print','room'];
let loaded=false,defaults=null,view='printer',valid=false,bootStart=performance.now();
function fillStyle(s,clock){
  s.colors.forEach((v,i)=>$('c'+i).value=hex(v));
  for(const k of numbers)$(k).value=String(s[k]);
  $('bubbleA').value=hex(s.bubbleA);$('bubbleB').value=hex(s.bubbleB);$('customBubbles').checked=s.customBubbles;
  checks.forEach((k,i)=>$(k).checked=!!(s.showFlags&(1<<i)));$('brand').value=s.brand;$('clock').value=String(clock);
}
function rgb565(c){const n=parseInt(c.slice(1),16);return [(n>>19&31)/31,(n>>10&63)/63,(n>>3&31)/31]}
function lum(c){const rgb=rgb565(c).map(v=>v<=.04045?v/12.92:Math.pow((v+.055)/1.055,2.4));return .2126*rgb[0]+.7152*rgb[1]+.0722*rgb[2]}
function ratio(a,b){let x=lum(a),y=lum(b);return (Math.max(x,y)+.05)/(Math.min(x,y)+.05)}
function palette(){
  const [bg,card,accent,nozzle,bed]=Array.from({length:5},(_,i)=>$('c'+i).value);
  const score=c=>Math.min(ratio(c,bg),ratio(c,card));const fg=score('#000000')>=score('#ffffff')?'#000000':'#ffffff';
  return {bg,card,accent,nozzle,bed,fg,score,min:Math.min(score(fg),score(accent),score(nozzle),score(bed))};
}
function mix(a,b,f){const A=parseInt(a.slice(1),16),B=parseInt(b.slice(1),16);const c=[16,8,0].map(n=>Math.round(((A>>n)&255)*f+((B>>n)&255)*(1-f)));return 'rgb('+c.join(',')+')'}
function rect(x,y,w,h,r,c){g.fillStyle=c;g.beginPath();g.moveTo(x+r,y);g.arcTo(x+w,y,x+w,y+h,r);g.arcTo(x+w,y+h,x,y+h,r);g.arcTo(x,y+h,x,y,r);g.arcTo(x,y,x+w,y,r);g.closePath();g.fill()}
function text(s,x,y,size,c,align='left',weight=500,max=300){g.fillStyle=c;g.font=weight+' '+size+'px system-ui,sans-serif';g.textAlign=align;g.textBaseline='middle';g.fillText(s,x,y,max)}
function line(x,y,x2,y2,c,w=1){g.beginPath();g.strokeStyle=c;g.lineWidth=w;g.moveTo(x,y);g.lineTo(x2,y2);g.stroke()}
function circle(x,y,r,c,fill=true){g.beginPath();g.arc(x,y,r,0,Math.PI*2);if(fill){g.fillStyle=c;g.fill()}else{g.strokeStyle=c;g.lineWidth=1;g.stroke()}}
function bar(x,y,w,h,v,p){rect(x,y,w,h,h/2,mix(p.fg,p.bg,.25));if(v>0)rect(x,y,w*v,h,Math.min(h/2,w*v/2),p.accent)}
function printer(p){
  text('Bambu Lab A1',9,14,16,p.fg,'left',650);rect(230,4,82,21,6,mix(p.accent,p.bg,.2));text('PRINTING',271,14,10,p.accent,'center',650);
  line(8,28,312,28,mix(p.fg,p.bg,.25));rect(8,33,193,117,8,p.card);rect(14,37,181,92,5,p.bg);
  const poly=(points,c)=>{g.fillStyle=c;g.beginPath();points.forEach(([x,y],i)=>i?g.lineTo(x,y):g.moveTo(x,y));g.closePath();g.fill()};
  poly([[104,47],[143,67],[104,87],[65,67]],p.accent);poly([[65,67],[104,87],[104,116],[65,94]],mix(p.accent,p.bg,.72));poly([[104,87],[143,67],[143,94],[104,116]],mix(p.accent,p.bg,.43));
  text('Gearbox Enclosure.3mf',15,138,13,p.fg,'left',500,171);
  [['NOZZLE','220','220°C',p.nozzle],['BED','60','60°C',p.bed]].forEach((a,i)=>{const y=33+i*60;rect(207,y,105,57,7,p.card);text(a[0],215,y+9,10,p.fg);text(a[1],215,y+31,26,a[3],'left',700);text('TARGET',215,y+48,9,p.fg);text(a[2],304,y+48,10,p.fg,'right')});
  rect(8,155,304,53,8,p.card);text('42%',15,173,26,p.accent,'left',750);text('TIME LEFT',152,164,9,p.fg,'center');text('2h 18m',152,180,14,p.fg,'center');text('ETA',305,164,9,p.fg,'right');text('13:00',305,180,14,p.fg,'right');
  text('Layer 121/386',15,195,10,p.fg);bar(15,202,290,4,.42,p);
  ['Light on','Speed','Back'].forEach((n,i)=>{rect(8+i*103,211,98,20,6,p.card);text(n,57+i*103,220,10,i===0?p.accent:p.fg,'center')});
  rect(127,234,10,3,1,p.accent);for(let i=1;i<5;i++)circle(132+i*12,235,1,p.fg)
}
function effects(p,t){
 const mode=+$('effect').value;if(mode===3)return;
 const count=Math.min(14,Math.max(4,+$('count').value||14)),strength=Math.min(1,Math.max(.25,(+$('strength').value||100)/100));
 const tick=Math.floor(t/(+$('speed').value===1?500:+$('speed').value===3?125:250));
 for(let i=0;i<count;i++){const r=9+i*7%20,rx=320-2*r-2,ry=240-2*r-2,px=(tick*(1+i%3)+137*i+59)%(2*rx),py=(tick*(1+(i+1)%3)+83*i+113)%(2*ry);
 const x=r+1+(px<rx?px:2*rx-px),y=r+1+(py<ry?py:2*ry-py),hue=$('customBubbles').checked?$(i%3===0?'bubbleB':'bubbleA').value:(i%3===0?p.bed:p.accent);
 if(mode===0){let gr=g.createRadialGradient(x-r/4,y-r/4,0,x,y,r);gr.addColorStop(0,hue);gr.addColorStop(1,hue+'00');g.globalAlpha=.23*strength;circle(x,y,r,gr);g.globalAlpha=1;}
 else if(mode===1){circle(x,y,1+i%2,mix(hue,p.bg,.4*strength));if(i%4===0){line(x-3,y,x+3,y,mix(hue,p.bg,.25*strength));line(x,y-3,x,y+3,mix(hue,p.bg,.25*strength))}}
 else{circle(x,y,r,mix(hue,p.bg,.34*strength),false);circle(x,y,r-2,mix(hue,p.bg,.15*strength),false)}
 }
}
function saver(p,t){
 effects(p,t);let clock=+$('clock').value;
 if(clock===1){for(let i=0;i<2;i++){rect(37+i*133,32,113,86,9,p.card);text(i?'42':'10',93+i*133,75,62,p.fg,'center',650);line(41+i*133,74,146+i*133,74,p.bg)}text(':',160,73,34,p.accent,'center')}
 else if(clock===2){circle(160,74,55,p.card);for(let i=0;i<12;i++){let a=i*Math.PI/6;line(160+45*Math.sin(a),74-45*Math.cos(a),160+51*Math.sin(a),74-51*Math.cos(a),i%3===0?p.accent:p.fg)}line(160,74,137,58,p.fg,3);line(160,74,122,87,p.fg,2);circle(160,74,3,p.accent);text('10:42',301,100,15,p.fg,'right')}
 else if(clock===3){text('10:42',160,72,66,p.accent,'center',700)}
 else{text('10',146,72,67,p.fg,'right',650);text(':',160,72,67,p.accent,'center',650);text('42',174,72,67,p.fg,'left',650)}
 if($('seconds').checked)text('19',302,107,14,p.accent,'right');
 if($('date').checked)text('Wed  /  30 Dec 2026',160,141,13,p.fg,'center');
 if($('date').checked||$('print').checked)line(42,151,278,151,mix(p.fg,p.bg,.25));
 if($('print').checked){rect(12,159,296,42,8,p.card);circle(23,173,3,p.accent);text('Bambu Lab A1',31,173,13,p.fg);text('42%',298,173,14,p.accent,'right',650);bar(22,190,276,5,.42,p)}
 if($('room').checked){text('29.4°C',60,220,14,p.fg);text('58.2%',198,220,14,p.fg)}
}
const bootLogo90=new Image();bootLogo90.src='/printdeck-192.png';
bootLogo90.onload=()=>paint();
function startup(p,t){let mode=+$('bootStyle').value;if(!mode){text('Startup animation disabled',160,120,15,p.fg,'center');return}
 let f=mode===2?1:Math.max(0,Math.min(1,(t-bootStart)/650));
 if(bootLogo90.complete&&bootLogo90.naturalWidth)g.drawImage(bootLogo90,120,24,80,80);
 text($('brand').value||'PRINTDECK',160,132,24,p.fg,'center',650,300);text('V10.0 A1 / MODULAR',160,163,10,p.fg,'center');bar(60,193,200,6,f,p)}
function paint(){if(!loaded||!g||document.hidden)return;if(window.frameElement&&window.frameElement.getBoundingClientRect().width===0)return;let p=palette();g.fillStyle=p.bg;g.fillRect(0,0,320,240);if(view==='printer')printer(p);else if(view==='saver')saver(p,performance.now());else startup(p,performance.now())}
function validate(){if(!loaded)return;const p=palette(),brand=$('brand').value,brandOk=/^[ -~]{1,24}$/.test(brand);
 valid=p.min>=4.5&&brandOk&&form.checkValidity();$('contrast').textContent=p.min>=4.5?'Palette contrast OK · '+p.min.toFixed(2)+':1':'Palette contrast too low · '+p.min.toFixed(2)+':1 (minimum 4.5:1)';
 $('contrast').className=p.min>=4.5?'help ok':'help warn';$('save').disabled=!valid;$('apply').disabled=!valid;paint()}
form.addEventListener('input',()=>{bootStart=performance.now();validate()});form.addEventListener('change',validate);
form.addEventListener('submit',e=>{if(!valid)e.preventDefault()});
$('usePreset').addEventListener('click',()=>{presets[+$('preset').value].forEach((v,i)=>$('c'+i).value=v);validate()});
$('resetDraft').addEventListener('click',()=>{if(defaults){fillStyle(defaults,0);validate()}});
document.querySelectorAll('[data-view]').forEach(b=>b.addEventListener('click',()=>{view=b.dataset.view;bootStart=performance.now();document.querySelectorAll('[data-view]').forEach(x=>x.setAttribute('aria-pressed',String(x===b)));paint()}));
fetch('/personal-data',{cache:'no-store'}).then(r=>{if(!r.ok)throw Error('HTTP');return r.json()}).then(d=>{
 defaults=d.defaults;fillStyle(d.style,d.clock);$('token').value=d.token;loaded=true;
 for(const id of ['paletteControls','saverControls','bootControls','resetDraft'])$(id).disabled=false;
 $('status').textContent=new URLSearchParams(location.search).get('saved')==='1'?'Settings saved.':'Edit the draft, then save or activate Custom.';
 $('paletteState').textContent=d.autoTheme?'TFT: automatic day/night theme active':d.theme===5?'TFT: Custom active':'TFT: preset theme active';
 validate();
}).catch(()=>{$('status').textContent='Unable to load settings. Reload this page.'});
setInterval(()=>{if(view!=='printer')paint()},250);
</script></body></html>
)HTML";
