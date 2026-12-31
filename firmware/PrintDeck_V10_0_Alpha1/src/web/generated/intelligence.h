    static const char page87[] PROGMEM=R"INTEL87(<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Print Intelligence</title><style>
:root{--bg:#0d151e;--panel:#192634;--surface:#11202e;--text:#eef4f8;--muted:#9db0bf;--line:#344657;--accent:#54ddbe;--warn:#ffb65c;--nozzle:#b67bf8;--bed:#36cda0}
*{box-sizing:border-box}body{max-width:950px;margin:20px auto;padding:16px;background:var(--bg);color:var(--text);font:15px/1.5 system-ui,sans-serif}a{color:var(--accent)}h1{font-size:24px}h2{font-size:19px;margin:0 0 6px}p,small{color:var(--muted)}section{background:var(--panel);border:1px solid var(--line);padding:15px;border-radius:12px;margin:12px 0}button{border:0;background:var(--accent);color:var(--bg);border-radius:7px;padding:9px 13px;font:600 14px system-ui;cursor:pointer}button:disabled{opacity:.6}.head{display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap}.grid87{display:grid;grid-template-columns:repeat(auto-fit,minmax(210px,1fr));gap:12px}canvas{width:100%;height:155px;display:block;margin:8px 0}.stats87{display:flex;gap:8px;flex-wrap:wrap}.stat87{flex:1;background:var(--surface);border-radius:7px;padding:8px;min-width:68px;color:var(--muted);font-size:12px}.stat87 strong{display:block;color:var(--text);font-size:16px}.legend87{display:flex;flex-wrap:wrap;gap:8px 15px;font-size:12px;color:var(--muted)}.dot87{display:inline-block;width:9px;height:9px;border-radius:3px;margin-right:5px}.bar87{display:flex;height:9px;overflow:hidden;border-radius:5px;background:var(--line);margin:10px 0}.job87{padding:10px 0;border-bottom:1px solid var(--line);overflow-wrap:anywhere}.job87:last-child{border:0}summary{cursor:pointer;color:var(--text);font-weight:600}.job87 p{margin:5px 0}.code87{display:inline-block;padding:2px 6px;margin:3px 3px 3px 0;border-radius:4px;background:var(--surface);color:var(--text);font:12px monospace;overflow-wrap:anywhere}.status87{font-size:13px;color:var(--muted)}.error87{color:var(--warn)}
</style><body><a href="/" target="_top">Back to dashboard</a><div class="head"><h1>Print Intelligence</h1><button id="refresh87">Refresh</button></div><p id="status87" role="status">Loading observed data…</p>
<section><h2>Thermal analytics</h2><small>Last 30 min · 15 s samples · dashed = target · gaps = missing data</small><canvas id="thermal87" width="720" height="150" aria-label="Nozzle and bed temperatures and targets"></canvas><div id="thermalLegend87" class="legend87"></div></section>
<section><h2>Room environment</h2><small id="roomState87">Last 60 min · 1 min samples</small><div class="grid87"><div><h3>Temperature / °C</h3><div id="tempStats87" class="stats87"></div><canvas id="temp87" width="420" height="150" aria-label="Room temperature"></canvas></div><div><h3>Humidity / % RH</h3><div id="rhStats87" class="stats87"></div><canvas id="rh87" width="420" height="150" aria-label="Room humidity"></canvas></div></div></section>
<section><h2>Current print timeline</h2><p id="active87">--</p><div id="timeline87"></div><small>Observed phases only; heating/calibration from known printer stages. Unobserved includes transitions, telemetry gaps and blocked loops. Monitoring may begin mid-print.</small></section>
<section><h2>Print history plus</h2><small id="jobCapacity88">Known results for active printer. Detailed phases are available for newly observed jobs.</small><div id="jobs87"></div></section>
<section><h2>Error history</h2><small id="errorState87">Last 16 distinct observed reports · raw MQTT codes, no guessed meanings</small><div id="errors87"></div></section>
<script>
const el=id=>document.getElementById(id),txt=(p,v)=>p.textContent=v,make=(tag,v,cls)=>{let e=document.createElement(tag);if(v!==undefined)e.textContent=v;if(cls)e.className=cls;return e};
const good=v=>typeof v==='number'&&Number.isFinite(v),colors=['#f3a745','#5d9cec','#a78bfa','#2cba91','#e4be56','#8492a6'],labels=['Heating','Calibration','Other preparation','Printing','Paused','Unobserved'];
const duration=n=>!good(n)?'--':Math.floor(n/3600)+'h '+Math.floor(n%3600/60)+'m '+Math.floor(n%60)+'s';
const themeVar=(name,fallback)=>getComputedStyle(document.documentElement).getPropertyValue(name).trim()||fallback;
function legend(p,list){p.replaceChildren(...list.map(([name,color])=>{let e=make('span'),d=make('i',undefined,'dot87');d.style.background=color;e.append(d,document.createTextNode(name));return e}))}
function graph(id,rows,series,windowSec,interval,fixed){
 const c=el(id),g=c.getContext('2d'),w=c.width,h=c.height,l=40,r=8,t=10,b=23,p=w-l-r,q=h-t-b;
 const values=rows.flatMap(row=>series.map(s=>row[s[0]])).filter(good);
 let lo=fixed?fixed[0]:values.length?Math.min(...values):0,hi=fixed?fixed[1]:values.length?Math.max(...values):1;
 if(!fixed){let extra=Math.max(.5,(hi-lo)*.15);lo-=extra;hi+=extra}
 g.clearRect(0,0,w,h);g.font='12px system-ui';g.fillStyle=themeVar('--muted','#9db0bf');g.strokeStyle=themeVar('--line','#344657');g.lineWidth=1;
 for(let i=0;i<4;i++){let y=t+i*q/3;g.beginPath();g.moveTo(l,y);g.lineTo(w-r,y);g.stroke();g.fillText((hi-i*(hi-lo)/3).toFixed(fixed?0:1),0,y+4)}
 g.fillText('-'+windowSec/60+' min',l,h-4);g.fillText('Now',w-36,h-4);
 if(!values.length){g.fillText('No valid samples',l+10,t+q/2);return}
 for(const [idx,color,dash] of series){
  let prev=null;g.strokeStyle=color;g.fillStyle=color;g.lineWidth=2;g.setLineDash(dash?[5,4]:[]);g.beginPath();
  for(const row of rows){let v=row[idx],age=row[0];if(!good(v)||!good(age)||age>windowSec){prev=null;continue}
   let x=l+(1-age/windowSec)*p,y=t+(1-Math.max(0,Math.min(1,(v-lo)/(hi-lo))))*q;
   if(prev!==null&&prev-age<=interval*1.6&&prev>=age)g.lineTo(x,y);else g.moveTo(x,y);
   prev=age;
  }g.stroke();g.setLineDash([]);
  for(const row of rows){if(!good(row[idx])||row[0]>windowSec)continue;let x=l+(1-row[0]/windowSec)*p,y=t+(1-Math.max(0,Math.min(1,(row[idx]-lo)/(hi-lo))))*q;g.fillRect(x-1,y-1,2,2)}
 }
}
function stat(p,rows,i){let vs=rows.map(x=>x[i]).filter(good);let vals=vs.length?[Math.min(...vs),vs.reduce((a,b)=>a+b,0)/vs.length,Math.max(...vs)]:[null,null,null];p.replaceChildren(...vals.map((v,n)=>{let box=make('div',['Min','Avg','Max'][n],'stat87');box.append(make('strong',good(v)?v.toFixed(1):'--'));return box}))}
function timeline(p,phases){p.replaceChildren();if(!Array.isArray(phases)){p.append(make('p','No phase detail available'));return}let total=phases.reduce((a,b)=>a+b,0),bar=make('div',undefined,'bar87'),lg=make('div',undefined,'legend87');
 phases.forEach((v,i)=>{if(total&&v){let seg=make('span');seg.style.background=colors[i];seg.style.width=(v/total*100)+'%';bar.append(seg)}});
 legend(lg,labels.map((name,i)=>[name+' '+duration(phases[i]),colors[i]]));p.append(bar,lg)}
let cache87={},busy87=false;
function redraw87(){const d=cache87.thermal;if(d){let n=themeVar('--nozzle','#b67bf8'),b=themeVar('--bed','#36cda0');graph('thermal87',d.samples,[[1,n,false],[2,n,true],[3,b,false],[4,b,true]],1800,15,[0,350]);legend(el('thermalLegend87'),[['Nozzle / target',n],['Bed / target',b]])}
 const room=cache87.room;if(room){txt(el('roomState87'),(room.sensorValid?'Sensor online':'Sensor offline')+' · last 60 min · '+room.samples.length+' samples');stat(el('tempStats87'),room.samples,1);stat(el('rhStats87'),room.samples,2);graph('temp87',room.samples,[[1,'#e7a34c',false]],3600,60,null);graph('rh87',room.samples,[[2,themeVar('--accent','#54ddbe'),false]],3600,60,null)}}
function showJobs(d){txt(el("jobCapacity88"),"Printer "+d.slot+" · "+d.retained+" jobs retained across reboot. Older records may have no phase detail.");txt(el('active87'),d.tracking?(d.current+' · '+(d.online?(d.progress>=0?d.progress+'%':'Progress unknown'):'Telemetry unavailable')):'No tracked active print');timeline(el('timeline87'),d.phases);const p=el('jobs87');p.replaceChildren();
 for(const j of d.jobs){let item=make('details',undefined,'job87'),summary=make('summary',j.name+' · '+j.result);item.append(summary,make('p',j.when+' · '+(j.phases?'Observed printing '+duration(j.phases[3]):'Legacy running estimate '+duration(j.running))));if(j.phases){item.append(make('p','End progress: '+(j.progress>=0?j.progress+'%':'--')+' · Layers '+(j.layer>=0?j.layer:'--')+'/'+(j.totalLayer>0?j.totalLayer:'--')));let phases=make('div');timeline(phases,j.phases);item.append(phases)}p.append(item)}if(!d.jobs.length)p.append(make('p','No observed results yet'))}
function showErrors(d){txt(el('errorState87'),'Retains '+d.retained+' reports across reboot · '+(d.pending?'Pending save':'Saved')+' · raw MQTT codes');let p=el('errors87');p.replaceChildren();for(const e of d.errors){let item=make('div',undefined,'job87');item.append(make('strong',e.state+' · '+e.when),make('p',e.progress>=0?'Progress '+e.progress+'%':'Progress unknown'));if(e.print)item.append(make('span','PRINT '+e.print,'code87'));for(let code of e.codes)item.append(make('span','HMS '+code,'code87'));if(e.more)item.append(make('p','+'+e.more+' more HMS'));p.append(item)}if(!d.errors.length)p.append(make('p','No error codes observed yet'))}
async function refresh87(){if(busy87)return;busy87=true;el('refresh87').disabled=true;let failed=[];txt(el('status87'),'Loading…');
 try{for(const key of ['thermal','room','jobs','errors']){try{const resp=await fetch('/intelligence-data?kind='+key,{cache:'no-store'});if(!resp.ok)throw Error(resp.status);const d=await resp.json();cache87[key]=d;if(key==='jobs')showJobs(d);if(key==='errors')showErrors(d);redraw87()}catch(e){failed.push(key)}}txt(el('status87'),failed.length?'Unavailable: '+failed.join(', ')+' · refresh to retry; prior data may be stale':'Updated '+new Date().toLocaleTimeString()+' · manual refresh')}finally{busy87=false;el('refresh87').disabled=false}}
el('refresh87').addEventListener('click',refresh87);
new MutationObserver(redraw87).observe(document.documentElement,{attributes:true,attributeFilter:['style']});
refresh87();
</script></body></html>)INTEL87";
