    static const char DASHBOARD_HTML[] PROGMEM=R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>PrintDeck</title><link rel="icon" type="image/png" sizes="192x192" href="/printdeck-192.png"><link rel="apple-touch-icon" sizes="180x180" href="/printdeck-180.png"><link rel="manifest" href="/printdeck.webmanifest"><meta name="theme-color" content="#0C1721"><meta name="apple-mobile-web-app-title" content="PrintDeck"><style>
:root{color-scheme:dark;--bg:#0d151e;--panel:#192634;--surface:#11202e;--text:#eef4f8;--muted:#9db0bf;--line:#344657;--accent:#54ddbe;--nozzle:#c084fc;--bed:#60a5fa;--warn:#ffb65c}
:root[data-theme=white]{color-scheme:light;--bg:#ebf0f5;--panel:#fff;--surface:#f3f6f9;--text:#18212f;--muted:#475569;--line:#c6d2df;--accent:#006f52;--nozzle:#6f30ab;--bed:#0858a7;--warn:#a5460c}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:15px/1.45 system-ui,sans-serif}main{max-width:1000px;margin:auto;padding:18px}header{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}h1{font-size:clamp(23px,5vw,32px);margin:0;overflow-wrap:anywhere}h2{font-size:17px;margin:0 0 12px}h3{font-size:16px;overflow-wrap:anywhere;margin:6px 0 14px}small,.muted{color:var(--muted)}a{color:var(--accent);text-decoration:none}nav{display:flex;gap:8px;flex-wrap:wrap;margin:14px 0}nav a,select{border:1px solid var(--line);border-radius:9px;padding:9px 12px;background:var(--panel);color:var(--text);font:inherit}nav a:hover{border-color:var(--accent)}.state{display:inline-flex;align-items:center;gap:6px;color:var(--accent);font-weight:650;font-size:13px}.state:before{content:"";width:8px;height:8px;border-radius:50%;background:currentColor}.state.warn{color:var(--warn)}.banner{background:var(--surface);color:var(--warn);border:1px solid var(--warn);padding:10px 12px;border-radius:10px;margin:10px 0}.layout{display:grid;grid-template-columns:minmax(0,1.55fr) minmax(0,1fr);gap:12px}article,details{background:var(--panel);border:1px solid var(--line);border-radius:14px;padding:15px;min-width:0;margin:0 0 12px}.layout article{margin:0}.hero{display:grid;grid-template-columns:minmax(0,1fr) minmax(110px,145px);gap:12px;align-items:center}.thumb{width:100%;height:auto;aspect-ratio:160/116;object-fit:contain;background:#192531;border-radius:10px}.thumb[hidden]{display:none}.hero:has(.thumb[hidden]){grid-template-columns:1fr}.pct{font-size:38px;font-weight:730;letter-spacing:-.05em;line-height:1.15;font-variant-numeric:tabular-nums}progress{width:100%;height:10px;accent-color:var(--accent);border:0;border-radius:8px;background:var(--line);overflow:hidden}progress::-webkit-progress-bar{background:var(--line);border-radius:8px}progress::-webkit-progress-value{background:var(--accent);border-radius:8px}progress::-moz-progress-bar{background:var(--accent)}.inline{display:flex;gap:12px;flex-wrap:wrap;justify-content:space-between;margin-top:8px;color:var(--muted);font-size:13px}.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}.metric{background:var(--surface);border-radius:9px;padding:10px 11px;min-width:0;color:var(--muted);font-size:13px;overflow-wrap:anywhere}.metric strong{display:block;color:var(--text);font-size:19px;font-weight:680;margin-top:4px;font-variant-numeric:tabular-nums}.metric.nozzle strong{color:var(--nozzle)}.metric.bed strong{color:var(--bed)}.section-gap{margin-top:12px}canvas{display:block;width:100%;height:160px;max-width:100%}.chart-legend{display:flex;gap:16px;margin-top:4px;font-size:13px;color:var(--muted)}.chart-legend span:before{content:"";display:inline-block;width:10px;height:3px;background:var(--nozzle);vertical-align:middle;margin-right:5px}.chart-legend span+span:before{background:var(--bed)}summary{font-weight:650;cursor:pointer}details[open] summary{margin-bottom:12px}table{width:100%;border-collapse:collapse;table-layout:fixed;font-size:13px}td,th{text-align:left;border-bottom:1px solid var(--line);padding:8px 5px;overflow-wrap:anywhere}th:first-child{width:52%}th{color:var(--muted)}footer{color:var(--muted);font-size:12px;padding:5px 0 16px}#filament .metric{border-left:4px solid var(--line)}@media(max-width:690px){main{padding:12px}.layout{grid-template-columns:1fr;gap:10px}.hero{grid-template-columns:minmax(0,1fr) minmax(85px,112px)}nav{gap:6px}nav a{padding:8px 10px;font-size:13px}article,details{padding:12px}.pct{font-size:34px}.metric strong{font-size:18px}}@media(max-width:340px){main{padding:8px}.hero{grid-template-columns:1fr}.thumb{max-width:140px}.metric{padding:8px}.metric strong{font-size:16px}}

[hidden]{display:none!important}button{font:inherit;cursor:pointer}button:focus-visible,a:focus-visible,select:focus-visible{outline:2px solid var(--accent);outline-offset:2px}
.topnav{position:sticky;top:0;z-index:3;background:var(--bg);border-bottom:1px solid var(--line);margin:16px 0;padding:8px 0 10px;gap:8px}.topnav a{display:flex;align-items:center;gap:8px;padding:10px 15px;font-weight:650}.topnav a[aria-current=page]{background:var(--accent);border-color:var(--accent);color:var(--bg)}.topnav .nav-icon{width:18px;height:18px;fill:none;stroke:currentColor;stroke-width:1.7;stroke-linejoin:round;stroke-linecap:round}
.settings-head{display:flex;justify-content:space-between;align-items:flex-start;gap:10px;margin-bottom:14px}.settings-head h2{font-size:22px;margin:0 0 4px}.settings-layout{display:grid;grid-template-columns:minmax(178px,230px) minmax(0,1fr);gap:12px;align-items:start}.settings-menu{margin:0;padding:8px;background:var(--panel);border:1px solid var(--line);border-radius:14px;display:flex;flex-direction:column;gap:3px;min-width:0}.settings-menu h3{font-size:11px;text-transform:uppercase;letter-spacing:.08em;color:var(--muted);margin:12px 8px 3px}.settings-menu h3:first-child{margin-top:5px}.settings-menu a{padding:9px 10px;border:1px solid transparent;border-radius:8px;color:var(--text);font-size:14px;overflow-wrap:anywhere}.settings-menu a:hover{background:var(--surface)}.settings-menu a[aria-current=page]{background:var(--surface);border-color:var(--accent);color:var(--accent);font-weight:650}.settings-content{scroll-margin-top:68px;min-width:0;margin:0;padding:0;border:1px solid var(--line);border-radius:14px;background:var(--panel);overflow:hidden}.settings-content iframe{display:block;width:100%;min-height:260px;height:560px;border:0;background:var(--panel);color-scheme:inherit}.frame-head{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:8px;border-bottom:1px solid var(--line);padding:10px 14px}.frame-head strong{font-size:14px}.frame-head a,.frame-head button,.backup-list a{font-size:13px;border:1px solid var(--line);border-radius:7px;padding:6px 9px;background:var(--panel);color:var(--accent)}.frame-head button:hover,.frame-head a:hover,.backup-list a:hover{border-color:var(--accent)}.settings-intro{padding:18px}.settings-intro h2{font-size:19px}.settings-intro p{color:var(--muted)}.backup-list{display:flex;flex-wrap:wrap;gap:8px}.statusline{font-size:12px;color:var(--muted);padding:8px 14px}.settings-menu .downloads{display:flex;flex-wrap:wrap;gap:4px}.settings-menu .downloads a{font-size:12px;color:var(--accent)}.summary-grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:8px;margin-top:12px}.summary-grid .metric{background:var(--panel);border:1px solid var(--line)}.summary-grid strong{font-size:20px}
@media(max-width:690px){.settings-layout{grid-template-columns:1fr;gap:10px}.settings-menu{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:3px}.settings-menu h3{grid-column:1/-1}.settings-menu a{font-size:13px;padding:8px 7px}.settings-menu .downloads{grid-column:1/-1}.settings-head h2{font-size:20px}.summary-grid{grid-template-columns:repeat(2,minmax(0,1fr))}.topnav a{padding:9px 12px}.settings-content iframe{min-height:240px}}
.companionbar83{align-items:center;margin:0 0 12px}.companionbar83 button{background:var(--surface);color:var(--text);border:1px solid var(--line);border-radius:9px;padding:9px 13px}.compact83 .detail83{display:none!important}.compact83 .layout{grid-template-columns:1fr}.compact83 .hero .thumb{max-width:110px}@media(max-width:690px){.topnav a,.companionbar83 button,.settings-menu a{min-height:44px;display:flex;align-items:center}}

.control891 h2{margin:0 0 3px}.controlhead891{display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap;margin-bottom:13px}.controlbuttons891{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px;margin-bottom:10px}.control891 button,.control891 input{border:1px solid var(--line);border-radius:8px;padding:9px 10px;background:var(--panel);color:var(--text);min-height:42px;font:inherit;min-width:0}.control891 button:not(:disabled):hover{border-color:var(--accent);color:var(--accent)}.control891 button:disabled,.control891 input:disabled{opacity:.46;cursor:not-allowed}.control891 .stop891{color:#fff;background:#a9343a;border-color:#a9343a}.control891 .stop891:not(:disabled):hover{color:white;background:#bd3f46}.controlgrid891{display:grid;grid-template-columns:1.35fr 1fr 1fr;gap:8px}.speed891{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:6px;margin:8px 0}.speed891 button{font-size:13px;padding:6px}.speed891 button[aria-pressed=true]{border-color:var(--accent);color:var(--accent);opacity:1}.temp891{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:6px;margin:8px 0}.temp891 input{width:100%}.controlstatus891{color:var(--accent);margin:12px 0 2px}.controlhint891{font-size:12px;margin:8px 0 0}@media(max-width:690px){.controlgrid891{grid-template-columns:repeat(2,minmax(0,1fr))}.controlgrid891>div:first-child{grid-column:1/-1}.speed891{grid-template-columns:repeat(4,minmax(0,1fr))}}@media(max-width:340px){.controlgrid891{grid-template-columns:1fr}.speed891{grid-template-columns:repeat(2,minmax(0,1fr))}}

.motion892{margin-top:14px;padding-top:14px;border-top:1px solid var(--line)}.motionstep892{display:flex;align-items:center;gap:6px;color:var(--muted);font-size:13px}.motionstep892 select{min-height:42px;padding:6px 10px}.motionlayout892{display:grid;grid-template-columns:minmax(0,2fr) minmax(75px,1fr);gap:10px;margin:8px 0}.xy892{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));grid-template-rows:repeat(3,48px);gap:6px}.xy892 .yplus892{grid-column:2;grid-row:1}.xy892 .xminus892{grid-column:1;grid-row:2}.xy892 .home892{grid-column:2;grid-row:2;border-color:var(--accent);color:var(--accent)}.xy892 .xplus892{grid-column:3;grid-row:2}.xy892 .yminus892{grid-column:2;grid-row:3}.z892{display:flex;flex-direction:column;gap:6px;justify-content:center}.z892 button{min-height:48px}@media(max-width:340px){.motionlayout892{grid-template-columns:minmax(0,2.5fr) minmax(64px,1fr)}.motionlayout892 button{padding:6px 3px}}
.brand894{display:flex;align-items:center;gap:10px;min-width:0}.brand894 img{border-radius:11px;flex:0 0 auto}.brand894>div{min-width:0}#filament{gap:8px}#filament.external894{grid-template-columns:1fr}#filament .spool894{border:1px solid var(--line);padding:10px;display:grid;grid-template-columns:54px minmax(0,1fr);align-items:center;gap:9px}#filament .spool894.loaded894{border-color:var(--accent)}#filament .spool894 strong{margin:2px 0;font-size:17px;line-height:1.25}#filament .reel894{width:52px;height:52px;border:5px solid var(--line);border-radius:50%;background:repeating-radial-gradient(circle,var(--reel) 0 3px, color-mix(in srgb,var(--reel) 78%,#000) 4px 5px);display:grid;place-items:center;box-shadow:0 2px 5px #0002}#filament .reel894:after{content:"";width:15px;height:15px;border:3px solid var(--line);border-radius:50%;background:var(--panel)}#filament.external894 .spool894{grid-template-columns:98px 1fr;padding:14px}#filament.external894 .reel894{width:90px;height:90px;border-width:7px}#filament .spool894 small{display:block;line-height:1.5}#filament .loaded894 .spoolstatus894{color:var(--accent)}#filament .spoolcolor894{font:12px ui-monospace,monospace;display:flex;align-items:center;gap:5px;margin-top:5px}#filament .swatch894{width:14px;height:14px;border-radius:3px;border:1px solid var(--line)}@media(max-width:400px){#filament .spool894{grid-template-columns:40px minmax(0,1fr);gap:6px;padding:8px}#filament .reel894{width:39px;height:39px;border-width:4px}}
</style></head><body><main><header><div class="brand894"><img src="/printdeck-192.png" alt="PrintDeck" width="44" height="44"><div><h1 id="name">Printer</h1><span id="connection" class="state warn" role="status">Connecting</span> <a id="connectionPolicy" class="muted" href="#settings/connection">Connection policy</a></div></div><label class="muted">Appearance <select id="appearance" aria-label="Dashboard appearance"><option value="auto">Auto (TFT)</option><option value="white">White</option><option value="dark">Dark</option></select></label></header>
<nav class="topnav" aria-label="Main navigation">
<a id="navlive" href="#live" aria-current="page"><svg class="nav-icon" viewBox="0 0 24 24" aria-hidden="true"><rect x="3" y="3" width="18" height="18" rx="3"/><path d="M8 16v-5m4 5V7m4 9v-8"/></svg>Live Dashboard</a>
<a id="navsettings" href="#settings"><svg class="nav-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="M4 7h16M4 12h16M4 17h16"/><circle cx="8" cy="7" r="2" fill="var(--panel)"/><circle cx="16" cy="12" r="2" fill="var(--panel)"/><circle cx="10" cy="17" r="2" fill="var(--panel)"/></svg>Settings</a>
</nav>
<section id="livePanel" aria-label="Live dashboard">
<div id="stale" class="banner" role="status" hidden>Waiting for data</div><div class="inline companionbar83"><button type="button" id="compact83" aria-pressed="false">Compact view</button><a href="#settings/companion">Favorites &amp; LED</a><a href="#settings/share">Share dashboard</a><a href="#settings/intelligence">Print Intelligence</a></div>
<div class="layout"><article><div class="hero"><div><small id="stage">Current job</small><h3 id="job">--</h3><div class="pct" id="percent">--%</div><progress id="progress" max="100" value="0" aria-label="Print progress"></progress><div class="inline"><span id="remaining">-- remaining</span><span id="eta">ETA --</span></div><div class="inline"><span id="layer">Layer --</span><span id="fresh">--</span></div></div><img id="img" class="thumb" hidden alt="Model thumbnail"></div></article>
<article><h2>Live temperature</h2><div class="grid" id="temps"></div></article></div>

<article class="section-gap control891" aria-labelledby="controlTitle"><div class="controlhead891"><div><h2 id="controlTitle">Printer Control</h2><small id="controlTarget891">Active printer only</small></div><span class="state warn" id="controlState891">Waiting for data</span></div>
<div class="controlbuttons891"><button id="cPause" type="button" disabled>Pause</button><button id="cStop" class="stop891" type="button" disabled>Stop</button><button id="cLight" type="button" disabled>Light</button></div>
<div class="controlgrid891"><div class="metric"><div>Print speed</div><div class="speed891"><button data-speed891="silent" disabled>Silent</button><button data-speed891="standard" disabled>Standard</button><button data-speed891="sport" disabled>Sport</button><button data-speed891="ludicrous" disabled>Ludicrous</button></div><small id="cSpeed">Current: --</small></div>
<div class="metric nozzle"><label for="cNozzle">Nozzle target</label><strong id="cNozzleLive">-- °C</strong><div class="temp891"><input id="cNozzle" type="number" min="0" max="300" step="1" inputmode="numeric" placeholder="°C" disabled><button id="cNozzleApply" disabled>Apply</button></div><small id="cNozzleRange">50–300°C; 0 only idle</small></div>
<div class="metric bed"><label for="cBed">Bed target</label><strong id="cBedLive">-- °C</strong><div class="temp891"><input id="cBed" type="number" min="0" max="100" step="1" inputmode="numeric" placeholder="°C" disabled><button id="cBedApply" disabled>Apply</button></div><small id="cBedRange">30–100°C; 0 only idle</small></div></div>

<div class="motion892"><div class="controlhead891"><div><h2>Axis Control</h2><small id="motionState892">Idle printer only</small></div><label class="motionstep892">Step <select id="motionStep892"><option value="1">1 mm</option><option value="5">5 mm</option><option value="10">10 mm</option></select></label></div>
<div class="motionlayout892"><div class="xy892" aria-label="X and Y axis movement"><button class="yplus892" data-motion892="y+" type="button" disabled>Y+</button><button class="xminus892" data-motion892="x-" type="button" disabled>X−</button><button class="home892" data-motion892="home" type="button" disabled>Home</button><button class="xplus892" data-motion892="x+" type="button" disabled>X+</button><button class="yminus892" data-motion892="y-" type="button" disabled>Y−</button></div><div class="z892" aria-label="Z axis movement"><button data-motion892="z+" type="button" disabled>Z+ ↑</button><button data-motion892="z-" type="button" disabled>Z− ↓</button><small>Z max 5 mm per step</small></div></div><p class="muted controlhint891">Home first. Clear the build plate and stay beside the printer. Controls unlock after a timed wait and fresh idle report; this does not confirm movement. Check each move before the next click.</p></div>
<p class="controlstatus891" id="cReport" role="status" aria-live="polite">No command sent</p><small id="cNotice" role="status"></small><p class="muted controlhint891">Stop requires confirmation. Temperature and motion commands send on one click. Switch the active printer on TFT. Use only on a trusted LAN; monitor heating and printing directly.</p></article>
<div class="layout section-gap"><article class="detail83"><h2>Temperature history</h2><small>Recent samples · up to 15 minutes</small><canvas id="chart" width="600" height="160" aria-label="Nozzle and bed temperature chart"></canvas><div class="chart-legend"><span>Nozzle</span><span>Bed</span></div></article><article><h2 id="filamentTitle">Filament</h2><div class="grid" id="filament"></div><h2 class="section-gap">Printer controls status</h2><div class="grid" id="metrics"></div></article></div>
<div class="summary-grid detail83" id="overview" aria-label="Print statistics"></div>
<article id="fleetPanel" class="section-gap detail83" hidden><h2>Printer fleet</h2><p class="muted" id="fleetGate"></p><div class="summary-grid" id="fleetCards"></div><p><a href="#settings/fleet">Manage printers</a></p></article>
<div class="section-gap detail83"><details><summary>Print history</summary><p id="totals" class="muted">--</p><p><a href="/history.csv">Export CSV</a></p><table><thead><tr><th>Job</th><th>Result</th><th>Observed time</th></tr></thead><tbody id="history"></tbody></table></details><details><summary>Device resources</summary><div class="grid" id="resources"></div></details></div><footer>Local network · Authenticated LAN dashboard · <span id="updated">Not updated yet</span></footer></section>
<section id="settingsPanel" aria-label="Settings" hidden>
<div class="settings-head"><div><h2>Settings</h2><small>Manage the monitor without leaving the dashboard.</small></div><small id="settingsstatus">Live polling paused</small></div>
<div class="settings-layout"><nav class="settings-menu" aria-label="Settings categories">
<h3>Device &amp; display</h3>
<a href="#settings/product" data-page="product">Product Center</a><a href="#settings/share" data-page="share">Connect &amp; share</a><a href="#settings/device" data-page="device">Device &amp; network</a><a href="#settings/connection" data-page="connection">Connection Manager</a><a href="#settings/discovery" data-page="discovery">Discover printers</a><a href="#settings/companion" data-page="companion">Smart Companion</a><a href="#settings/display" data-page="display">Display &amp; screensaver</a>
<a href="#settings/personal" data-page="personal">Theme &amp; personalization</a><a href="#settings/profiles" data-page="profiles">Display profiles</a>
<a href="#settings/telegram" data-page="telegram">Printer &amp; Telegram</a><a href="#settings/notifications" data-page="notifications">Notifications</a>
<h3>Automation</h3>
<a href="#settings/automation" data-page="automation">Smart Automation</a><a href="#settings/led" data-page="led">LED Studio</a>
<h3>Monitoring</h3>
<a href="#settings/intelligence" data-page="intelligence">Print Intelligence</a><a href="#settings/analytics" data-page="analytics">Print Analytics</a><a href="#settings/events" data-page="events">Event log</a>
<a href="#settings/fleet" data-page="fleet">Printer fleet</a><a href="#settings/reliability" data-page="reliability">Link reliability</a><a href="#settings/diagnostics" data-page="diagnostics">Diagnostics</a>
<h3>System</h3>
<a href="#settings/security" data-page="security">Web administrator</a><a href="#settings/performance" data-page="performance">Performance &amp; health</a><a href="#settings/hardware" data-page="hardware">Hardware health</a><a href="#settings/soak" data-page="soak">Reliability test</a><a href="#settings/firmware" data-page="firmware">Firmware update</a><a href="#settings/backup" data-page="backup">Backup &amp; restore</a>
</nav>
<div class="settings-content">
<div id="intro" class="settings-intro"><h2>Monitor configuration</h2><p>Select a category to change settings, manage notifications or update firmware.</p><p>Live polling pauses while settings are open; the ESP32 continues its local printer monitoring.</p></div>
<div id="backupPanel" class="settings-intro" hidden><h2>Backup &amp; restore</h2><p>Download saved preferences or restore a previous backup. Network credentials and Telegram secrets are excluded.</p><div class="backup-list"><a href="/config-backup.json" download>Download configuration</a><a href="/display-backup.json" download>Download display</a><a href="#settings/config-restore">Restore configuration</a><a href="#settings/display-restore">Restore display</a></div></div>
<div id="framePanel" hidden><div class="frame-head"><strong id="frameTitle">Settings</strong><div><button id="reloadPage" type="button">Reload</button> <a id="openPage" href="/ui" target="_blank" rel="noopener">Open separately</a></div></div><p id="frameStatus" class="statusline" role="status" hidden>Loading…</p><iframe id="settingsFrame" title="Settings content" src="about:blank"></iframe></div>
</div></div><footer>Local network · PrintDeck V10.0 Alpha 1</footer>
</section></main><script>
const el=id=>document.getElementById(id),t=(id,v)=>{const node=el(id),value=String(v??'');if(node&&node.textContent!==value)node.textContent=value;};
const valid=x=>typeof x==='number'&&Number.isFinite(x)&&x>=0,val=x=>valid(x)?x:'--',pct=x=>valid(x)?x+'%':'--',temp1=x=>valid(x)?x.toFixed(1):'--';
let lastTheme='dark',failureCount75=0,groupKeys75={};
let pref='auto',lastData=null,imageGeneration=-1,timer=null,busy=false,lastUpdated=null,chartData=null,failed=false,liveView=true,activePage='',frameObserver=null,frameTimeout=null,requestController=null;
try{let s=localStorage.getItem('a1-monitor-appearance');if(['auto','white','dark'].includes(s))pref=s;lastTheme=localStorage.getItem('a1-monitor-last-theme')==='white'?'white':'dark'}catch(e){}
el('appearance').value=pref;
let compact83=false;try{compact83=localStorage.getItem('printdeck-compact')==='1'}catch(e){}
function setCompact83(){el('livePanel').classList.toggle('compact83',compact83);el('compact83').setAttribute('aria-pressed',String(compact83));t('compact83',compact83?'Full dashboard':'Compact view');if(!compact83&&chartData)chart(chartData)}
el('compact83').addEventListener('click',()=>{compact83=!compact83;try{localStorage.setItem('printdeck-compact',compact83?'1':'0')}catch(e){}setCompact83()});setCompact83();
function theme(){if(lastData){const next=(lastData.themeLight===true||lastData.theme===4)?'white':'dark';if(lastTheme!==next){lastTheme=next;try{localStorage.setItem('a1-monitor-last-theme',lastTheme)}catch(e){}}}const effective=pref==='auto'?lastTheme:pref;if(document.documentElement.dataset.theme!==effective){document.documentElement.dataset.theme=effective;syncChildTheme()}if(chartData&&liveView)chart(chartData)}
el('appearance').addEventListener('change',()=>{pref=el('appearance').value;try{localStorage.setItem('a1-monitor-appearance',pref)}catch(e){}theme()});theme();
function group75(id,key,build){const sig=JSON.stringify(key);if(groupKeys75[id]!==sig){el(id).replaceChildren(...build());groupKeys75[id]=sig}}
function fleet75(d){const list=d.fleet||[];el('fleetPanel').hidden=!list.length;t('fleetGate','Active: '+d.name+' · other printers: read-only snapshots · '+d.fleetGate);group75('fleetCards',list,()=>list.map(s=>{let a=document.createElement('div');a.className='metric';let name=document.createElement('strong');name.textContent=s.name;a.append(name);let status=document.createElement('p');status.textContent=s.state+(s.live?' · '+s.age+'s ago':'');a.append(status);let stats=document.createElement('p');stats.textContent=s.live?val(s.progress)+'% · '+val(s.nozzle)+' / '+val(s.bed)+' °C · '+(valid(s.remaining)?Math.floor(s.remaining/60)+'h '+(s.remaining%60)+'m':'--'):'No fresh snapshot';a.append(stats);let progress=document.createElement('progress');progress.max=100;progress.value=s.live&&valid(s.progress)?Math.min(100,s.progress):0;a.append(progress);return a}))}
function metric(label,value,cls){let a=document.createElement('div');a.className='metric'+(cls?' '+cls:'');a.textContent=label;let b=document.createElement('strong');b.textContent=value;a.append(b);return a}
function chart(d){if(compact83)return;let c=el('chart'),g=c.getContext('2d'),w=c.width,h=c.height,p=getComputedStyle(document.documentElement);let sig=JSON.stringify([document.documentElement.dataset.theme,w,h,d.nozzleHistory,d.bedHistory]);if(groupKeys75.chart===sig)return;groupKeys75.chart=sig;g.clearRect(0,0,w,h);
for(let y=0;y<=3;y++){const yy=8+y*(h-20)/3;g.strokeStyle=p.getPropertyValue('--line');g.beginPath();g.moveTo(32,yy);g.lineTo(w-2,yy);g.stroke();g.fillStyle=p.getPropertyValue('--muted');g.font='12px system-ui';g.fillText(300-y*100,0,yy+4)}
for(const [data,color] of [[d.nozzleHistory,'--nozzle'],[d.bedHistory,'--bed']]){g.strokeStyle=p.getPropertyValue(color).trim();g.fillStyle=g.strokeStyle;g.lineWidth=2;g.beginPath();let prev=false,points=[];(data||[]).forEach((n,i)=>{if(!valid(n)){prev=false;return}let x=32+(59-Math.min(59,data.length-1-i))*(w-34)/59,y=8+(h-20)*(1-Math.min(n,300)/300);if(prev)g.lineTo(x,y);else g.moveTo(x,y);points.push([x,y]);prev=true});g.stroke();if(points.length===1){g.beginPath();g.arc(points[0][0],points[0][1],3,0,Math.PI*2);g.fill()}}
}

let control891=null,controlAt891=0,sending891=false;
const tempIds891={nozzle:'cNozzle',bed:'cBed'};
function controlsFresh891(){return !!control891&&liveView&&!document.hidden&&!failed&&performance.now()-controlAt891<12000&&!sending891}
function controlValue891(action){
  const input=el(tempIds891[action]);if(!input||!/^\d{1,3}$/.test(input.value))return null;
  const value=Number(input.value),c=control891;if(!c)return null;
  const min=c[action+'Min'],max=c[action+'Max'];
  return ((value===0&&!c.active)||(value>=min&&value<=max))?value:null;
}
function updateControls891(){
  const c=control891,ready=controlsFresh891()&&c.ready;
  const allow=a=>!!(ready&&c[a]);
  const paused=lastData?.rawState==='PAUSE',on=lastData?.light===1;
  el('cPause').dataset.action=paused?'resume':'pause';t('cPause',paused?'Resume':'Pause');
  el('cLight').dataset.action=on?'light-off':'light-on';t('cLight',on?'Light off':'Light on');
  el('cPause').disabled=!allow(el('cPause').dataset.action);el('cStop').disabled=!allow('stop');el('cLight').disabled=!allow(el('cLight').dataset.action);
  document.querySelectorAll('[data-speed891]').forEach(b=>{const a=b.dataset.speed891;b.disabled=!allow(a);b.setAttribute('aria-pressed',String((lastData?.speed||'').toLowerCase()===a))});
  for(const a of ['nozzle','bed']){
    const input=el(tempIds891[a]),target=lastData?.[a+'Target'];
    input.disabled=!allow(a);const v=controlValue891(a);
    el(tempIds891[a]+'Apply').disabled=!allow(a)||v===null||(valid(target)&&Math.abs(target-v)<.6);
  }
  const step=Number(el('motionStep892').value);
  document.querySelectorAll('[data-motion892]').forEach(b=>{
    const a=b.dataset.motion892;
    b.disabled=a==='home'?!allow('home'):!allow('jog')||(a[0]==='z'&&step>5);
  });
  el('motionStep892').disabled=!ready||!!c.motionPending;
  t('motionState892',!controlsFresh891()?'Waiting for fresh data':c.motionPending?(c.motionWait?'Wait '+c.motionWait+' s · supervise printer':'Waiting for fresh idle report'):!c.home?'Motion locked / waiting for fresh idle state':c.motionHomed?'Jog available · check printer':'Home first');
  const status=sending891?'Sending…':!controlsFresh891()?'Waiting for fresh data':c.reason;
  t('controlState891',status);el('controlState891').className='state'+(ready&&!c.pending?'':' warn');
}
function renderControls891(d,requestedAt901){
  const c=d.controls,old=control891;
  if(!c){control891=null;updateControls891();return}
  if(old&&(old.context!==c.context||old.slot!==c.slot)){
    for(const id of Object.values(tempIds891))el(id).value='';
    if(!sending891)t('cNotice','');
  }
  control891=c;controlAt891=requestedAt901;
  t('controlTarget891','Printer '+c.slot+' · '+d.name);t('cSpeed','Current: '+d.speed);
  t('cNozzleLive',temp1(d.nozzleTarget)+' °C');t('cBedLive',temp1(d.bedTarget)+' °C');
  t('cNozzleRange',c.nozzleMin+'–'+c.nozzleMax+'°C'+(c.active?'':' or 0 to turn off'));
  t('cBedRange',c.bedMin+'–'+c.bedMax+'°C'+(c.active?'':' or 0 to turn off'));
  t('cReport',c.result);updateControls891();
}
async function sendControl891(action){
  const c=control891,jog=/^[xyz][+-]$/.test(action),home=action==='home';
  if(!controlsFresh891()||!c.ready||!c[jog?'jog':action])return;
  const temp=action==='nozzle'||action==='bed',value=temp?controlValue891(action):jog?Number(el('motionStep892').value):null;
  if(temp&&value===null)return;
  if(jog&&(![1,5,10].includes(value)||(action[0]==='z'&&value>5)))return;
  const confirmed=action==='stop';
  const who=lastData.name+' (Printer '+c.slot+')';
  if(confirmed&&!confirm('Stop current print on '+who+'?'))return;
  if(!controlsFresh891()||control891!==c){t('cNotice','Data changed; review and try again.');return}
  sending891=true;updateControls891();t('cNotice','Sending command…');
  const params=new URLSearchParams({action,token:c.token,slot:String(c.slot),stamp:String(c.stamp),context:String(c.context),confirm:confirmed?'1':'0'});
  if(temp||jog)params.set('value',String(value));
  const abort=new AbortController(),limit=setTimeout(()=>abort.abort(),10000);
  try{
    const r=await fetch('/printer-command',{method:'POST',body:params,cache:'no-store',signal:abort.signal});
    const msg=await r.text();
    t('cNotice',r.status===202?(home||jog?'Motion sent. Supervise printer during wait.':'Accepted by monitor. Check the command result above.'):(msg.length<240?msg:'Command rejected; refresh dashboard.'));
  }catch(e){t('cNotice','Request outcome unknown. Check printer; command will not retry.')}
  finally{
    clearTimeout(limit);sending891=false;control891=null;
    for(const id of Object.values(tempIds891))el(id).value='';
    updateControls891();if(liveView&&!busy)tick();
  }
}
el('cPause').addEventListener('click',()=>sendControl891(el('cPause').dataset.action));
el('cStop').addEventListener('click',()=>sendControl891('stop'));
el('cLight').addEventListener('click',()=>sendControl891(el('cLight').dataset.action));
document.querySelectorAll('[data-speed891]').forEach(b=>b.addEventListener('click',()=>sendControl891(b.dataset.speed891)));
document.querySelectorAll('[data-motion892]').forEach(b=>b.addEventListener('click',()=>sendControl891(b.dataset.motion892)));
el('motionStep892').addEventListener('change',updateControls891);
for(const a of ['nozzle','bed']){
  el(tempIds891[a]).addEventListener('input',updateControls891);
  el(tempIds891[a]+'Apply').addEventListener('click',()=>sendControl891(a));
}
setInterval(()=>{if(liveView&&!document.hidden)updateControls891()},1000);

function renderFilament894(d){
  const list=d.filament||[],layout=d.filamentLayout;
  t('filamentTitle',layout===1?'Filament · AMS Lite':layout===0?'Filament · External spool':'Filament');
  el('filament').classList.toggle('external894',layout===0);
  group75('filament',[layout,d.online,list],()=>list.length?list.map(s=>{
    const card=document.createElement('div');card.className='metric spool894'+(s.loaded?' loaded894':'');
    const color=/^#[0-9a-f]{6}$/i.test(s.color||'')?s.color.toUpperCase():null;
    const reel=document.createElement('div');reel.className='reel894';reel.style.setProperty('--reel',color||'var(--line)');reel.setAttribute('aria-hidden','true');
    const info=document.createElement('div'),slot=document.createElement('small'),material=document.createElement('strong'),status=document.createElement('small'),hex=document.createElement('div');
    slot.textContent=s.slot;material.textContent=s.status==='EMPTY'?'Empty':s.material||'Unknown material';status.className='spoolstatus894';status.textContent=s.status||'UNKNOWN';
    hex.className='spoolcolor894';
    if(color){const swatch=document.createElement('span');swatch.className='swatch894';swatch.style.backgroundColor=color;hex.append(swatch,document.createTextNode(color));}
    else hex.textContent='Color: --';
    info.append(slot,material,status,hex);card.append(reel,info);return card;
  }):[metric('Filament',d.online?'Waiting for filament data':'Printer offline')]);
}
let imageKey901='',imageAttempt901=0,imageRetryAt901=0,imageToken901=0;
function renderPreview901(d){
  const im=el('img'),key=d.preview&&d.online?String(d.activeSlot)+':'+String(d.generation):'';
  if(key!==imageKey901){
    imageKey901=key;imageAttempt901=0;imageRetryAt901=0;imageGeneration=-1;++imageToken901;
    im.hidden=true;im.onload=im.onerror=null;im.removeAttribute('src');
  }
  if(!key||document.hidden||!liveView||imageGeneration===d.generation||performance.now()<imageRetryAt901)return;
  imageGeneration=d.generation;const token=++imageToken901;
  im.hidden=true;
  im.onload=()=>{if(token!==imageToken901||imageKey901!==key)return;imageAttempt901=0;im.hidden=false;};
  im.onerror=()=>{if(token!==imageToken901||imageKey901!==key)return;im.hidden=true;imageGeneration=-1;imageAttempt901=Math.min(4,imageAttempt901+1);imageRetryAt901=performance.now()+Math.min(30000,3000*2**(imageAttempt901-1));};
  im.src='/preview.png?v='+encodeURIComponent(d.generation);
}
function render(d,requestedAt901){lastData=d;chartData=d;theme();fleet75(d);t('name',d.name);t('connectionPolicy','Printer '+d.activeSlot+' · '+d.connectionPolicy+(d.selectionFault?' · select target on TFT':d.printerWrites?' · controls permitted':' · monitor only'));let status=d.hms?'WARNING · '+d.state:!d.online?(d.linkStage||d.state):d.stateFresh===false?'State stale · last '+d.state:d.state;t('connection',status);el('connection').className='state'+(!d.online||d.hms||d.stateFresh===false||(d.state==='PAUSED'||d.state==='PREPARING'||d.state==='SLICING')?' warn':'');t('stage',d.online?(d.stageLabel||'Current job'):(d.linkStage||'Printer offline'));t('job',d.online?d.file:'--');t('percent',valid(d.progress)?d.progress+'%':'--%');el('progress').value=valid(d.progress)?Math.min(100,d.progress):0;t('remaining',d.remaining+' remaining');t('eta','ETA '+d.eta);t('layer','Layer '+val(d.layer)+' / '+val(d.totalLayer));t('fresh',d.online&&d.stateFresh===false?(valid(d.stateAge)?'State '+d.stateAge+'s old':'Waiting for state'):valid(d.reportAge)?'Report '+d.reportAge+'s ago':'No live report');
renderPreview901(d);
group75('temps',[d.nozzle,d.nozzleTarget,d.bed,d.bedTarget,d.room,d.humidity,d.envAlarm,d.envPending,d.envEnabled,d.envSensorValid],()=>[metric('Nozzle',temp1(d.nozzle)+' / '+temp1(d.nozzleTarget)+' °C','nozzle'),metric('Bed',temp1(d.bed)+' / '+temp1(d.bedTarget)+' °C','bed'),metric('Room'+(d.envAlarm&3?' · alert':d.envEnabled&&(d.envPending&3)?' · checking':''),d.room),metric('Humidity'+(d.envAlarm&12?' · alert':d.envEnabled&&(d.envPending&12)?' · checking':''),d.humidity)]);
group75('metrics',[d.fan,d.heatbreak,d.speed,d.light],()=>[metric('Part fan',pct(d.fan)),metric('Heatbreak fan',pct(d.heatbreak)),metric('Speed',d.speed),metric('Light',d.light<0?'--':d.light?'On':'Off')]);
renderFilament894(d);
let total=d.done+d.failed+d.stopped;group75('overview',[d.done,d.failed,d.stopped,d.seconds],()=>[metric('Completed',d.done),metric('Success rate',total?Math.round(d.done*100/total)+'%':'--'),metric('Failed / stopped',d.failed+' / '+d.stopped),metric('Observed hours',(d.seconds/3600).toFixed(1)+' h')]);t('totals',d.done+' completed · '+d.failed+' failed · '+d.stopped+' stopped · '+(total?Math.round(d.done*100/total)+'% success':'--')+' · '+(d.seconds/3600).toFixed(1)+' h');
group75('history',d.history,()=>d.history.map(item=>{let row=document.createElement('tr');[item.name,item.result,(item.seconds/60).toFixed(1)+' min'].forEach(x=>{let cell=document.createElement('td');cell.textContent=x;row.append(cell)});return row}));
group75('resources',[Math.round(d.freeHeap/1024),Math.round(d.psram/1024),d.rssi,Math.floor(d.uptime/60),d.stripEnabled,d.stripReady,d.stripFailures,d.stripRule,d.keepAwakeActive,d.stripCurrent,d.profile,d.safeMode,Math.round(d.largestBlock/1024),d.fragmentation,d.renderMs,d.bootCheck,d.dashboardErrors],()=>[metric('Heap',Math.round(d.freeHeap/1024)+' KB'),metric('PSRAM free',Math.round(d.psram/1024)+' KB'),metric('Wi-Fi',d.rssi<0?d.rssi+' dBm':'--'),metric('Uptime',Math.floor(d.uptime/3600)+'h '+Math.floor(d.uptime%3600/60)+'m'),metric('External LED',d.stripEnabled?(d.stripReady?'Ready':'Waiting'):'Off'),metric('RMT failures',d.stripFailures),metric('LED automation',d.stripRule||'Normal'),metric('Display automation',d.keepAwakeActive?'Active-job awake':'Normal'),metric('LED estimated current',d.stripEnabled?d.stripCurrent+' mA':'--'),metric('Performance',d.profile+(d.safeMode?' / SAFE':'')),metric('Largest internal block',Math.round(d.largestBlock/1024)+' KB'),metric('Fragmentation estimate',d.fragmentation+'%'),metric('Worst render',d.renderMs+' ms'),metric('OTA boot check',d.bootCheck),metric('Dashboard errors',d.dashboardErrors||0)]);
lastUpdated=new Date();t('updated','Updated '+lastUpdated.toLocaleTimeString());el('stale').hidden=true;failed=false;failureCount75=0;renderControls891(d,requestedAt901);
}
const pages=Object.freeze({
product:['/product','Product Center'],share:['/share','Connect & share'],profiles:['/profiles','Display profiles'],security:['/security','Web administrator'],device:['/device','Device & network'],connection:['/connection','Connection Manager'],discovery:['/discovery','Discover printers'],companion:['/companion','Smart Companion'],display:['/ui','Display & screensaver'],personal:['/personal','Theme & personalization'],telegram:['/connected','Printer & Telegram'],
notifications:['/notifications','Notifications'],automation:['/automation','Smart Automation'],led:['/led','LED Studio'],
intelligence:['/intelligence','Print Intelligence'],analytics:['/analytics','Print Analytics'],events:['/events','Event log'],reliability:['/reliability','Link reliability'],
diagnostics:['/diagnostics','Diagnostics'],fleet:['/fleet','Printer fleet'],performance:['/performance','Performance & health'],hardware:['/hardware','Hardware health'],soak:['/soak','Reliability test'],firmware:['/firmware','Firmware update'],
'config-restore':['/config-restore','Restore configuration'],'display-restore':['/display-restore','Restore display']
});
function knownPage(key){return Object.prototype.hasOwnProperty.call(pages,key)}
const frame=el('settingsFrame');
function syncChildTheme(){
  try{const doc=el('settingsFrame').contentDocument;if(!doc||!doc.getElementById('unified-theme'))return;
    const root=doc.documentElement,p=getComputedStyle(document.documentElement);
    ['bg','panel','surface','text','muted','line','accent','warn'].forEach(k=>root.style.setProperty('--'+k,p.getPropertyValue('--'+k)));
    root.style.colorScheme=document.documentElement.dataset.theme==='white'?'light':'dark';
  }catch(e){}
}
function frameMessage(message){t('frameStatus',message);el('frameStatus').hidden=!message}
function clearFrameObserver(){if(frameObserver){frameObserver.disconnect();frameObserver=null}}
function loadPage(key){
  clearFrameObserver();clearTimeout(frameTimeout);
  activePage=key;const [path,title]=pages[key];t('frameTitle',title);el('openPage').href=path;
  frame.title=title;frame.style.height='560px';frameMessage('Loading '+title+'…');
  frame.src=path;frameTimeout=setTimeout(()=>frameMessage('Still loading. Check the monitor connection or open separately.'),12000);
}
function updateMenu(key){
  const marked=key==='config-restore'||key==='display-restore'?'backup':key;
  document.querySelectorAll('[data-page]').forEach(a=>{if(a.dataset.page===marked)a.setAttribute('aria-current','page');else a.removeAttribute('aria-current')});
}
function route(){
  const hash=location.hash.slice(1),settings=hash==='settings'||hash.startsWith('settings/');
  let key=settings?hash.split('/')[1]||'':'';
  if(key!=='backup'&&!knownPage(key))key='';
  const wasLive=liveView;liveView=!settings;
  if(wasLive!==liveView){control891=null;for(const id of Object.values(tempIds891))el(id).value='';updateControls891();}
  el('livePanel').hidden=settings;el('settingsPanel').hidden=!settings;
  el('navlive').toggleAttribute('aria-current',liveView);el('navsettings').toggleAttribute('aria-current',settings);
  if(liveView)el('navlive').setAttribute('aria-current','page');else el('navsettings').setAttribute('aria-current','page');
  if(settings){
    clearTimeout(timer);
    if(requestController){requestController.settingsAbort=true;requestController.abort();}
    if(wasLive){t('connection','Settings · live polling paused');el('connection').className='state warn'}
    updateMenu(key);
    el('intro').hidden=!!key;el('backupPanel').hidden=key!=='backup';el('framePanel').hidden=!knownPage(key);
    if(knownPage(key)&&activePage!==key)loadPage(key);
    if(window.matchMedia('(max-width:690px)').matches){
      if(knownPage(key))el('framePanel').scrollIntoView({block:'start'});
      else if(key==='backup')el('backupPanel').scrollIntoView({block:'start'});
      else el('settingsPanel').scrollIntoView({block:'start'});
    }
    // Preserve the selected form and unsaved edits when switching back to Live.
  }else{
    if(wasLive===false){t('connection','Refreshing…');el('connection').className='state warn';t('stale','Refreshing live data…');el('stale').hidden=false;window.scrollTo(0,0);}
    tick();
  }
}
frame.addEventListener('load',()=>{
  clearTimeout(frameTimeout);clearFrameObserver();
  if(!activePage)return;
  try{
    const doc=frame.contentDocument;if(!doc||!doc.body)throw Error('Frame unavailable');
    const path=frame.contentWindow.location.pathname;
    if(path==='/'||path==='/dashboard'){location.hash='settings';activePage='';frame.src='about:blank';return}
    if(path==='blank'||frame.contentWindow.location.href==='about:blank')return;
    const match=Object.keys(pages).find(k=>pages[k][0]===path);
    if(match&&match!==activePage){
      activePage=match;updateMenu(match);t('frameTitle',pages[match][1]);el('openPage').href=pages[match][0];
      if(liveView===false)history.replaceState(null,'','#settings/'+match);
    }
    const style=doc.createElement('style');style.id='unified-theme';style.textContent=`
*{box-sizing:border-box!important}html,body{background:var(--panel)!important;color:var(--text)!important;font:15px/1.45 system-ui,sans-serif!important;height:auto!important;min-height:0!important}
body{margin:0!important;padding:14px!important;max-width:none!important;overflow-wrap:anywhere}main{margin:0!important;padding:0!important;max-width:none!important;background:transparent!important}h1,h2,h3,legend{color:var(--text)!important}h1{font-size:23px!important;margin:0 0 14px!important}h2{font-size:17px!important}
p,small,label,pre{color:var(--muted)!important}pre{white-space:pre-wrap}a{color:var(--accent)!important}section,fieldset{background:var(--surface)!important;border:1px solid var(--line)!important;border-radius:10px!important;padding:12px!important;margin:12px 0!important;min-width:0!important}
input,select,textarea{max-width:100%!important;background:var(--panel)!important;color:var(--text)!important;border:1px solid var(--line)!important;border-radius:7px!important;padding:8px!important;font:inherit!important}
input[type=checkbox],input[type=radio]{width:auto!important;accent-color:var(--accent)}input[type=number]{width:auto;max-width:100%}input[type=file]{width:100%!important}textarea{width:100%!important}button{max-width:100%!important;background:var(--accent)!important;color:var(--bg)!important;border:0!important;border-radius:7px!important;padding:9px 12px!important;font:650 14px system-ui!important;cursor:pointer}button.danger{background:#a83636!important;color:white!important}
table{width:100%!important;table-layout:fixed!important;border-collapse:collapse!important}td,th{overflow-wrap:anywhere!important;border-color:var(--line)!important;padding:7px 4px!important}progress{max-width:100%;accent-color:var(--accent)}
`;if(doc.getElementById('unified-theme'))doc.getElementById('unified-theme').remove();(doc.head||doc.documentElement).append(style);syncChildTheme();
    frameMessage('');
    doc.addEventListener('click',e=>{
      const link=e.target.closest&&e.target.closest('a[href]');if(!link||e.defaultPrevented||e.ctrlKey||e.metaKey||e.shiftKey||e.altKey||e.button!==0)return;
      const url=new URL(link.href,frame.contentWindow.location.href);if(url.origin!==location.origin)return;
      if(url.pathname==='/'||url.pathname==='/dashboard'){e.preventDefault();location.hash='settings';return}
      const key=Object.keys(pages).find(k=>pages[k][0]===url.pathname);
      if(key){e.preventDefault();if(location.hash==='#settings/'+key)loadPage(key);else location.hash='settings/'+key;}
    });
    const fit=()=>{if(el('settingsPanel').hidden||el('framePanel').hidden)return;
      const h=Math.max(260,Math.ceil(doc.body.getBoundingClientRect().height)+8);
      frame.style.height=Math.min(6000,h)+'px';};
    fit();if(typeof ResizeObserver!=='undefined'){frameObserver=new ResizeObserver(fit);frameObserver.observe(doc.body)}
  }catch(e){frameMessage('Settings could not be embedded. Use Open separately.')}
});
el('reloadPage').addEventListener('click',()=>{if(knownPage(activePage)&&confirm('Reload this settings page? Unsaved changes will be lost.'))loadPage(activePage)});
window.addEventListener('hashchange',route);
window.addEventListener('resize',()=>{if(liveView&&chartData)chart(chartData)});
function schedule(ms){clearTimeout(timer);if(liveView&&!document.hidden)timer=setTimeout(tick,ms)}
async function tick(){clearTimeout(timer);if(busy||!liveView||document.hidden)return;busy=true;const requestedAt901=performance.now();
const controller=new AbortController();requestController=controller;let limit=setTimeout(()=>controller.abort(),6500);
try{let r=await fetch('/data',{cache:'no-store',signal:controller.signal});if(!r.ok)throw Error('HTTP');let d=await r.json();if(liveView&&!document.hidden&&!controller.settingsAbort)render(d,requestedAt901)}
catch(e){if(liveView&&!document.hidden&&!controller.settingsAbort){failed=true;failureCount75=Math.min(4,failureCount75+1);t('connection','Connection unavailable');el('connection').className='state warn';t('stale',lastUpdated?'Stale data — last update '+lastUpdated.toLocaleTimeString():'Waiting for connection');el('stale').hidden=false;control891=null;updateControls891()}}
finally{clearTimeout(limit);requestController=null;busy=false;if(liveView&&!document.hidden)schedule(controller.settingsAbort?0:failed?Math.min(30000,3000*2**failureCount75):(lastData?.pollMs||3000))}}
document.addEventListener('visibilitychange',()=>{
  if(!liveView)return;
  control891=null;
  for(const id of Object.values(tempIds891))el(id).value='';
  updateControls891();
  if(document.hidden){
    clearTimeout(timer);
    if(requestController){requestController.settingsAbort=true;requestController.abort();}
  }else{
    // Never re-enable controls from cached data on return; GET a fresh snapshot.
    t('stale','Refreshing live data…');el('stale').hidden=false;
    if(!busy)tick();
  }
});
route();
</script></body></html>)HTML";
