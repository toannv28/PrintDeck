// ---- V6.9 Web: authenticated and read-only except notification preferences ----
void setupV69Routes(){
  webServer.on("/events",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();
    String h=v68Page("Event Journal");
    if(active88)h+="<p>Secondary event journal is session-only; job and error history are saved separately.</p>";
    h+="<p><a href='/events.csv'>Export CSV</a> | "+String(events.count)+" of "+String(EVENT_MAX)+" retained | "+String(eventDirty?"Pending save":"Saved")+"</p>";
    h+="<p>Events are observed by this monitor, not a complete printer log. No HMS codes, credentials or private tokens are recorded. Entries without NTP show boot-relative time.</p><section><table><tr><th>Time</th><th>Event</th><th>Detail</th><th>%</th></tr>";
    for(int i=0;i<events.count;i++){
      const EventRecord& e=eventAt(i);
      h+="<tr><td>"+htmlSafe(eventTime(e))+"</td><td>"+String(eventName(e.type))+"</td><td>"+htmlSafe(e.detail)+"</td><td>"+(e.progress>=0?String((int)e.progress):String("--"))+"</td></tr>";
    }
    h+="</table></section><p>NVS write failures this session: "+String(eventSaveErrors)+"</p></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/events.csv",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();
    String csv="epoch,boot_uptime_seconds,event,detail,progress\r\n";
    for(int i=0;i<events.count;i++){
      const EventRecord& e=eventAt(i);
      csv+=(e.epoch?String(e.epoch):String(""))+","+String(e.uptime)+","+csvField(eventName(e.type))+","+csvField(e.detail)+","+(e.progress>=0?String((int)e.progress):String(""))+"\r\n";
    }
    webServer.sendHeader("Content-Disposition","attachment; filename=monitor-events.csv");webServer.send(200,"text/csv; charset=utf-8",csv);
  });
  webServer.on("/notifications",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Notification options");
    h+="<p>Telegram must be enabled in <a href='/connected'>Printer &amp; Telegram</a>. Existing finish, pause, warning, offline and environment notifications are unchanged.</p><section><form method='post'>";
    h+="<label><input type='checkbox' name='milestones' value='1' "+String(tgMilestones?"checked":"")+"> Progress milestones: 25%, 50%, 75%, 90%</label>";
    h+="<label><input type='checkbox' name='recovery' value='1' "+String(tgRecovery?"checked":"")+"> Printer telemetry reconnected</label>";
    h+="<label><input type='checkbox' name='resume' value='1' "+String(tgResume?"checked":"")+"> Print resumed</label>";
    h+="<p>Optional events respect Telegram quiet hours. Milestones are sent only when a new boundary is observed during a live job; no catch-up after restart or disconnect. Routine events reserve one queue slot for important events.</p>"+csrfField()+"<button>Save notification options</button></form></section>";
    h+="<section><h2>Session delivery counters</h2><p>Queued: "+String(noticeQueued)+" | Sent: "+String(noticeSent)+" | Failed: "+String(noticeFailed)+"</p><p>Dropped: "+String(noticeDropped)+" | Muted: "+String(noticeMuted)+"</p><p>Last: "+htmlSafe(telegramLast)+"</p></section></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/notifications",HTTP_POST,[](){
    if(!v68Post())return;
    bool m=webServer.arg("milestones")=="1",r=webServer.arg("recovery")=="1",p=webServer.arg("resume")=="1";
    Preferences n;if(!n.begin(NVS_NAMESPACE,false)){webServer.send(500,"text/plain","NVS unavailable");return;}
    bool ok=n.putBool("tg_step69",m)&&n.putBool("tg_recover69",r)&&n.putBool("tg_resume69",p);n.end();
    loadNoticeOptions();
    if(!ok){webServer.send(500,"text/plain","Partial NVS write; check options");return;}
    redirect68("/notifications");
  });
  webServer.on("/reliability",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Link Reliability");
    h+="<section><h2>Since startup</h2><p>Fresh printer telemetry availability: <b>"+availabilityText()+"</b></p><p>Online observed: "+observedDuration(linkHealth.liveMs/1000)+" | Offline observed: "+observedDuration(linkHealth.offlineMs/1000)+" | Unclassified: "+observedDuration(linkHealth.gapMs/1000)+"</p>";
    h+="<p>Telemetry losses: "+String(linkHealth.losses)+" | Wi-Fi reconnect attempts: "+String(wifiAttempts)+" | MQTT attempts: "+String(mqttAttempts)+"</p><p>Worst loop gap: "+String(worstLoopGap)+" ms | Worst MQTT connect: "+String(worstMqttConnect)+" ms</p><p>Reset: "+String(resetReasonText())+"</p><small>Only intervals of at most 15 seconds with unchanged observed state are included in the availability percentage. Transition or longer intervals are not classified. Monitor uptime is not printer uptime.</small></section>";
    h+="<section><h2>Recent RAM / Wi-Fi samples</h2><p>Up to 60 samples, at least 60 seconds apart; newest first. Not persisted.</p><table><tr><th>Sample</th><th>RSSI</th><th>Free internal RAM</th></tr>";
    for(int i=0;i<healthCount;i++){
      int j=(healthHead+60-1-i)%60;
      h+="<tr><td>"+(i==0?String("Latest"):String(i)+" earlier")+"</td><td>"+(rssiSamples[j]?String((int)rssiSamples[j])+" dBm":String("--"))+"</td><td>"+String(heapSamples[j])+" KB</td></tr>";
    }
    h+="</table></section><p><a href='/diagnostics'>Resource diagnostics</a></p></body></html>";webServer.send(200,"text/html; charset=utf-8",h);
  });
}

// Product edition: independently stored web credential, offline demo and local profiles.
bool validAdmin80(const String& s){
  if(s.length()<8||s.length()>63)return false;
  for(size_t i=0;i<s.length();i++)if((uint8_t)s[i]<33||(uint8_t)s[i]>126)return false;
  return true;
}
const char* adminSecret80(){return adminPassword80[0]?adminPassword80:base88.code[0]?base88.code:ACCESS_CODE;}
void loadAdmin80(){
  Preferences p;if(!p.begin(NVS_NAMESPACE,true))return;
  String raw=p.getString("admin80","");p.end();
  if(validAdmin80(raw))raw.toCharArray(adminPassword80,sizeof(adminPassword80));
}
bool saveAdmin80(const String& s){
  if(demo80||!validAdmin80(s))return false;
  Preferences p;if(!p.begin(NVS_NAMESPACE,false))return false;
  bool ok=p.putString("admin80",s)>0&&p.getString("admin80","")==s;p.end();
  if(ok)s.toCharArray(adminPassword80,sizeof(adminPassword80));return ok;
}
void tickUptime80(){
  uint32_t now=millis();uptime80Ms+=(uint32_t)(now-uptime80Prev);uptime80Prev=now;
}
time_t demoEpoch80(){return (time_t)1767264120+(time_t)(millis()/1000);}
bool allowDemo80(){
  if(otaArmed()||otaWriting||otaPending75||pendingAction!=NO_ACTION||inFlight!=PRINT_NONE||previewBusy||telegramBusy||fleetBusy75)return false;
  if(!printerOnline())return true; // user must verify printer can be left unmonitored
  return stateSeen&&(printer.state=="IDLE"||printer.state=="FINISH"||printer.state=="FAILED"||printer.state=="STOPPED");
}
void startDemoReboot80(){
  if(!allowDemo80()){showFeedback("Demo blocked: wait for idle / tasks");return;}
  demoRequest80=DEMO80_MAGIC;demoRequestCheck80=~DEMO80_MAGIC;
  drawMessage("OFFLINE DEMO","No printer connection","Restarting...");
  delay(250);ESP.restart();
}
void drawGuide80(){
  static const char* titles[]={"Welcome to PrintDeck","Navigate screens","Physical controls","Web dashboard","Offline demonstration"};
  static const char* lines1[]={"Your smart printer companion","Rotate EC11 to change screens","LAN: White = Pause / Resume","Settings > Web QR: scan to open","Test without a real printer"};
  static const char* lines2[]={"Monitor your printer locally","Press to select a setting","LAN: Orange stops ACTIVE printer","Login: admin / web pass or code","Hold EC11 at power-on for Demo"};
  static const char* lines3[]={"No cloud account needed","Hold EC11 for 2s to return home","LAN Stop: no confirmation","Settings: Product Center / health","Demo: hold EC11 for 2s to exit"};
  const int i=constrain((int)guide80Step,0,4);
  spr.fillSprite(BG);drawPageHeading("QUICK START");
  spr.fillRoundRect(8,37,304,151,9,CARD);
  spr.fillCircle(36,62,15,mix565(ACCENT,CARD,4));centerText(String(i+1),36,62,ACCENT,4);
  textAt(fitText(titles[i],244,2),61,52,FG,2);
  for(int j=0;j<3;j++){
    const char* line=j==0?lines1[i]:j==1?lines2[i]:lines3[i];
    if(i==2&&!demo80&&!printerWrites82())line=j==0?"Hybrid: Pause / Stop locked":j==1?"Use printer or Bambu Handy":"LAN controls require permission";
    centerText(fitText(String(line),286,2),160,97+j*29,j==1&&i==2?ORANGE:FG,2);
  }
  for(int j=0;j<5;j++)spr.fillRoundRect(117+j*18,195,11,4,2,j==i?ACCENT:TRACK);
  centerText(demo80?"Rotate: page   Press: next   Hold: exit":i==4?"Press EC11: finish":"Press EC11: next   Hold: home",160,217,GRAY,1);
  pushFrame();
}
void drawDemoEntry80(){
  spr.fillSprite(BG);drawPageHeading("OFFLINE DEMO");
  spr.fillRoundRect(8,37,304,150,9,CARD);centerText("No live printer connection",160,62,ACCENT,2);
  centerText("Show simulated jobs and hardware test.",160,91,FG,2);
  centerText("Live monitoring stops until restart.",160,119,ORANGE,2);
  centerText("Check printer is safe to leave.",160,145,GRAY,2);
  centerText(allowDemo80()?"Press EC11 to reboot into Demo":"Wait for idle / active task to finish",160,199,allowDemo80()?ACCENT:ORANGE,1);
  centerText("Hold EC11: cancel / home",160,219,GRAY,1);pushFrame();
}
void demoSetPhase80(uint8_t phase){
  demoPhase80=phase%7;demoPhaseAt80=millis();demoLast80=0;uiDirty=true;
}
void demoFilament80(){
  const uint32_t rgb[]={0x5eead4,0xf5ad4b,0xc084fc,0x60a5fa};
  for(int i=0;i<4;i++){trays[i].kind=i==1?"PETG":"PLA";trays[i].rgb=rgb[i];trays[i].color=color565(rgb[i]);trays[i].known=trays[i].hasColor=true;trays[i].present=1;}
  externalTray=trays[0];amsKnown=true;amsPresent=demoAms80?1:0;activeTray=demoAms80?0:254;
}
void updateDemo80(){
  uint32_t now=millis();
  const uint32_t lengths[]={8000,22000,6000,7000,6500,7000,6000};
  if(demoAuto80&&now-demoPhaseAt80>=lengths[demoPhase80])demoSetPhase80((demoPhase80+1)%6);
  if(demoLast80&&now-demoLast80<500)return;demoLast80=now;
  uint32_t elapsed=now-demoPhaseAt80;
  const char* states[]={"PREPARE","RUNNING","PAUSE","FINISH","RUNNING","IDLE","STOPPED"};
  printer.state=states[demoPhase80];printer.filename="PrintDeck Demo.3mf";
  printer.progress=demoPhase80==0?0:demoPhase80==1?min(95,42+(int)(elapsed/1600)):demoPhase80==2?68:demoPhase80==3?100:demoPhase80==4?73:demoPhase80==6?29:0;
  printer.remaining=demoPhase80==1?max(1,138-(int)(elapsed/1000)):demoPhase80==2?68:demoPhase80==0?180:demoPhase80==4?53:0;
  printer.totalLayer=386;printer.layer=printer.progress*printer.totalLayer/100;printer.stage=demoPhase80==0?1:-1;
  bool cool=demoPhase80==3||demoPhase80==5||demoPhase80==6;
  printer.nozzleTarget=cool?0:220;printer.bedTarget=cool?0:60;
  printer.nozzle=demoPhase80==0?min(220,38+(int)(elapsed/42)):cool?demoPhase80==5?28:75:220;
  printer.bed=demoPhase80==0?min(60,25+(int)(elapsed/200)):cool?demoPhase80==5?28:46:60;
  printer.nozzleAt=printer.bedAt=printer.nozzleTargetAt=printer.bedTargetAt=now;
  printer.speedLevel=2;printer.speed=100;printer.partFan=80;printer.hotendFan=100;printer.light=1;
  printer.hmsTotal=demoPhase80==4?1:0;printer.printError=0;printer.hmsCount=0;printer.hmsKnown=true;printer.errorKnown=true;
  stateSeen=true;lastReport=lastStateReport=now;
  sensorValid=true;roomTemp=28.6f;roomHumidity=56.2f;
  uiDirty=true;
}
void drawDemoModel80(){
  // Original isometric sample part, no actual printer thumbnail or extra memory.
  uint16_t c=externalTray.color;
  spr.fillTriangle(104,43,149,66,104,88,c);spr.fillTriangle(104,43,59,66,104,88,c);
  uint16_t l=mix565(c,BG,10),r=mix565(c,BG,6);
  spr.fillTriangle(59,66,104,88,59,101,l);spr.fillTriangle(59,101,104,88,104,123,l);
  spr.fillTriangle(104,88,149,66,149,101,r);spr.fillTriangle(104,88,149,101,104,123,r);
  spr.drawLine(104,88,104,123,mix565(c,BG,13));
  spr.drawLine(67,74,95,88,mix565(c,BG,7));spr.drawLine(113,88,141,74,mix565(c,BG,4));
}
void drawHardware80(){
  spr.fillSprite(BG);drawPageHeading("HARDWARE SELF-TEST");
  const char* labels[]={"TFT / sprite","EC11 rotation","EC11 press","Pause button","Stop button","SHT41 actual","WS2812 output"};
  String vals[]={spriteReady?"320 x 240 ready":"Not ready",demoTurns80?String(demoTurns80)+" observed":String("Turn knob"),demoClicks80?String(demoClicks80)+" observed":String("Press knob"),demoPause80?String(demoPause80)+" observed":String("Press white"),demoStop80?String(demoStop80)+" observed":String("Press orange"),!testSensorSeen80?String("Waiting"):testSensorOK80?String(testTemp80,1)+" C / "+String(testRh80,0)+"%":String("Not detected"),!stripEnabled?String("Off / press EC11"):stripReady?String(stripFramesOk)+" sent":String("Waiting / failed")};
  for(int i=0;i<7;i++){
    int y=34+i*23;spr.fillRoundRect(8,y,304,21,5,CARD);
    textAt(labels[i],15,y+4,GRAY,1);rightText(fitText(vals[i],176,2),304,y+1,FG,2);
  }
  spr.fillRect(20,198,67,8,RED);spr.fillRect(91,198,67,8,0x07e0);spr.fillRect(162,198,67,8,0x001f);spr.fillRect(233,198,67,8,0xffff);
  centerText("Press: LED test   Rotate: page",160,216,GRAY,1);
  pushFrame();
}
void beginDemo80(){
  WiFi.mode(WIFI_OFF);
  // No printer configuration, analytics, Telegram, WebServer or MQTT is loaded.
  strcpy(printerName,"PrintDeck Demo");strcpy(PRINTER_IP,"SIMULATED");strcpy(SERIAL_NUMBER,"DEMO-ONLY");
  autoTheme=false;autoCycle=false;nightMode=false;nightAuto=false;autoDimMinutes=0;saverMinutes=0;
  brightnessPct=max((uint8_t)30,brightnessPct);uiSavePending=false;stripPreview=-1;
  loadAutomationSettings();loadLedStyle(); // read-only; cap temporary LED output
  stripBrightness=min(stripBrightness,(uint8_t)10);ledStyle.currentMa=min(ledStyle.currentMa,(uint16_t)100);
  beginLocalHardware();demoFilament80();demoSetPhase80(1);
  stats.done=128;stats.failed=3;stats.stopped=2;stats.seconds=1233000;
  for(int i=0;i<HISTORY_COUNT;i++){tempHistory[i]=28.6f+0.65f*sinf(i*.23f);rhHistory[i]=56.2f+3.1f*sinf(i*.13f);}
  historySize=HISTORY_COUNT;historyHead=0;
  updateDemo80();touchUi();
  Serial.println("PrintDeck DEMO: Wi-Fi off; no printer commands, no NVS writes");
}
void exitDemo80(){
  stripEnabled=false;delay(130);serviceExternalStrip();delay(130);serviceExternalStrip();
  drawMessage("PRINTDECK","Leaving offline demo","Restarting normal mode");
  delay(200);ESP.restart();
}
void loopDemo80(){
  uint32_t now=millis();int delta=readEncoder();int press=encKey.poll(now),pause=extraKey.poll(now,true),stop=stopKey.poll(now,true);
  if(press==2){exitDemo80();return;}
  if(delta){demoTurns80+=(uint32_t)abs(delta);demoPage80=(demoPage80+delta%7+7)%7;uiDirty=true;}
  if(pause){demoPause80++;if(demoPage80!=5){demoAuto80=false;demoSetPhase80(demoPhase80==2?1:2);}uiDirty=true;}
  if(stop){demoStop80++;if(demoPage80!=5){demoAuto80=false;demoSetPhase80(6);}uiDirty=true;}
  if(press==1){demoClicks80++;switch(demoPage80){
    case 0:demoAuto80=false;demoSetPhase80((demoPhase80+1)%7);break;
    case 1:demoAms80=!demoAms80;demoFilament80();break;
    case 2:demoAuto80=!demoAuto80;if(demoAuto80)demoSetPhase80(0);break;
    case 3:uiTheme=(uiTheme+1)%THEME_COUNT;applyTheme();break;
    case 4:clockStyle=(clockStyle+1)%4;break;
    case 5:stripEnabled=!stripEnabled;break;
    case 6:guide80Step=(guide80Step+1)%5;break;
  }uiDirty=true;}
  if(demoPage80==5&&now-lastSensor>=SENSOR_INTERVAL){
    sensorValid=false;serviceSensor();testSensorSeen80=true;testSensorOK80=i2cReady&&sensorValid;
    testTemp80=roomTemp;testRh80=roomHumidity;lastSensor=now;demoLast80=0;
  }
  updateDemo80();serviceExternalStrip();touchUi();serviceUiSettings();
  if(spriteReady&&now-lastDraw>=(uiDirty?65UL:demoPage80==4?250UL:1000UL)){
    lastDraw=now;uiDirty=false;
    switch(demoPage80){
      case 0:if(demoPhase80==4){alertKind=ALERT_HMS;captureAlert861(true);drawAlertScreen();alertKind=ALERT_NONE;}else drawDashboard();break;
      case 1:drawAmsScreen();break;
      case 2:drawStatusScreen();break;
      case 3:drawRoomScreen();break;
      case 4:drawScreensaver();break;
      case 5:drawHardware80();break;
      case 6:drawGuide80();break;
    }
  }
  delay(5);
}
bool validProfile80(const DisplayProfile80& v){
  if(v.magic!=PROFILE80_MAGIC||!memchr(v.name,0,sizeof(v.name))||v.theme>=THEME_COUNT||v.clock>=4||v.brightness<10||v.brightness>100||v.brightness%10||
     !validDim(v.dim)||!validDim(v.saver)||v.nightStart>23||v.nightEnd>23||v.autoTheme>1||v.night>1||v.nightAuto>1||v.cycle>1||!validPersonal(v.personalStyle))return false;
  if(!v.name[0])return false;
  for(size_t i=0;v.name[i];i++)if((uint8_t)v.name[i]<32||(uint8_t)v.name[i]>126)return false;
  return true;
}
const char* profileKey80(int slot){return slot==0?"profile80a":slot==1?"profile80b":"profile80c";}
bool readProfile80(int slot,DisplayProfile80& v){
  if(slot<0||slot>=3)return false;
  Preferences p;if(!p.begin(NVS_NAMESPACE,true))return false;
  bool ok=p.getBytesLength(profileKey80(slot))==sizeof(v)&&p.getBytes(profileKey80(slot),&v,sizeof(v))==sizeof(v);p.end();
  return ok&&validProfile80(v);
}
bool storeProfile80(int slot,const String& name){
  if(demo80||slot<0||slot>=3||!name.length()||name.length()>24)return false;
  DisplayProfile80 v{};v.magic=PROFILE80_MAGIC;name.toCharArray(v.name,sizeof(v.name));
  v.theme=uiTheme;v.clock=clockStyle;v.brightness=brightnessPct;v.dim=autoDimMinutes;v.saver=saverMinutes;v.nightStart=nightStart;v.nightEnd=nightEnd;
  v.autoTheme=autoTheme;v.night=nightMode;v.nightAuto=nightAuto;v.cycle=autoCycle;v.personalStyle=personal;
  if(!validProfile80(v))return false;
  Preferences p;if(!p.begin(NVS_NAMESPACE,false))return false;
  bool ok=p.putBytes(profileKey80(slot),&v,sizeof(v))==sizeof(v);p.end();return ok;
}
bool applyProfile80(int slot){
  if(demo80)return false;
  DisplayProfile80 v{};if(!readProfile80(slot,v)||!savePersonal(v.personalStyle))return false;
  uiTheme=v.theme;clockStyle=v.clock;brightnessPct=v.brightness;autoDimMinutes=v.dim;saverMinutes=v.saver;nightStart=v.nightStart;nightEnd=v.nightEnd;
  autoTheme=v.autoTheme;nightMode=v.night;nightAuto=v.nightAuto;autoCycle=v.cycle;
  applyTheme();markUiEdited();touchUi();slideDirection=0;return true;
}

void setup80Routes(){
  webServer.on("/product",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("PrintDeck V10.0 Alpha 1");
    h+="<section><div style='display:flex;align-items:center;gap:12px'><img src='/printdeck-192.png' width='56' height='56' alt='PrintDeck logo' style='border-radius:12px'><h2>PrintDeck V10.0 Alpha 1 &middot; Modular Foundation</h2></div><p>Firmware V10.0 Alpha 1 | Build "+String(__DATE__)+" "+String(__TIME__)+"</p><p>ESP32-S3 · 320 x 240 TFT · local MQTT</p><p>Application "+String(ESP.getSketchSize()/1024)+" KiB / OTA target "+String(otaSlotBytes()/1024)+" KiB</p><p>Boot verification: "+String(otaCheck75)+"</p><p><a href='/firmware'>Install local firmware</a> | <a href='/performance'>System health</a> | <a href='/hardware'>Hardware health</a> | <a href='/soak'>Reliability test</a> | <a href='/connection'>Connection Manager</a></p></section>";
    size_t slot90=otaSlotBytes(),app90=ESP.getSketchSize();
    h+="<section><h2>Release health</h2><table><tr><th>Check</th><th>Observation</th></tr>";
    h+="<tr><td>Display framebuffer</td><td>"+String(spriteReady?"Allocated":"Unavailable")+"</td></tr>";
    h+="<tr><td>Wi-Fi / MQTT</td><td>"+String(wifiReady85()?"Connected":"Offline")+" / "+String(printerOnline()&&stateSeen?"Live state":"Waiting for state")+"</td></tr>";
    h+="<tr><td>SHT41 / external LED</td><td>"+String(sensorValid?"Reading valid":"Reading unavailable")+" / "+String(!stripEnabled?"Disabled":stripReady?"Driver ready":"Waiting")+"</td></tr>";
    h+="<tr><td>OTA target</td><td>"+String(!slot90?"No OTA slot":app90<=slot90?"Current app fits target":"Current app exceeds target")+" ("+String(slot90/1024)+" KiB)</td></tr>";
    h+="<tr><td>Safe mode / boot verification</td><td>"+String(safeMode75?"Active":"Off")+" / "+String(otaCheck75)+"</td></tr>";
    h+="<tr><td>Dashboard responses built / errors</td><td>"+String(dashboardOk90)+" / "+String(dashboardError90)+"</td></tr>";
    h+="<tr><td>Largest dashboard JSON / worst build</td><td>"+String(dashboardPeak90)+" bytes / "+String(dashboardBuildMax901)+" ms</td></tr>";
    h+="<tr><td>Minimum internal RAM / largest block</td><td>"+(minInternal==UINT32_MAX?String("--"):String(minInternal/1024)+" KiB")+" / "+(minContiguous==UINT32_MAX?String("--"):String(minContiguous/1024)+" KiB")+"</td></tr>";
    h+="<tr><td>Reliability test</td><td>"+String(soak81.state==1?"Running":soak81.state==2?"Completed":soak81.state==3?"Stopped":"Not started")+"</td></tr></table><small>Live software observations, not a hardware or safety certification. Counters reset on reboot.</small><p><a href='/soak'>Run 1 / 24 / 72-hour test</a> | <a href='/diagnostics'>Diagnostics</a></p></section>";
    h+="<section><h2>Before daily use</h2><ol><li>Back up configuration and display preferences from Settings. Credentials are excluded; retain them separately.</li><li>Verify physical input/output using Offline Demo. Do not press the live Stop button as a hardware test.</li><li>Confirm temperature, AMS, screensaver wake, LED and network recovery. Supervise any printer movement.</li><li>Start the passive reliability test, then export its summary and CSV before rebooting.</li></ol><p><a href='/config-backup.json' download>Configuration backup</a> | <a href='/display-backup.json' download>Display backup</a> | <a href='/security'>Web password</a></p><small>Local HTTP and LAN TLS without printer certificate validation: use a trusted network. Do not expose the monitor directly to the Internet.</small></section>";
    h+="<section><h2>Quick start</h2><ol><li>Rotate EC11 to change TFT screens; press to select, hold for two seconds to return home.</li><li>In LAN policy, the white key pauses/resumes; orange stops the ACTIVE printer without confirmation. Live Dashboard supports one-click temperature and axis control, with Stop confirmation. Hybrid blocks both physical and web commands.</li><li>Open TFT Settings &gt; Web QR and scan it on a device connected to the same Wi-Fi. Or use <a href='/share'>Connect &amp; share</a> to view the address.</li><li>Change colors, screensaver, notification and LED settings from Settings.</li></ol></section>";
    h+="<section><h2>Offline demo and hardware test</h2><p>Power on while holding EC11 (not BOOT), then release. Alternatively, open TFT Settings &gt; Offline demo and confirm while the printer is idle. Demo disables Wi-Fi, MQTT, web and Telegram; all displayed print data is simulated. Rotate through seven screens. Press EC11 to change scenario, AMS layout, theme or clock. On Hardware Self-Test, test the keys, SHT41 and temporary low-power LED output. Hold EC11 for two seconds and release to restart normal mode.</p><p>Always check the printer is safe to leave unmonitored. No printer commands are generated in Demo.</p></section>";
    h+="<section><h2>Web login recovery</h2><p>Hold EC11 and the external Stop button together while powering on to reopen the setup AP. Release both buttons after the device starts; enter Wi-Fi/printer details and optionally a new web password. Does not erase history.</p><p><a href='/security'>Change web password</a> · <a href='/profiles'>Display profiles</a></p></section></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/security",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Web administrator");
    h+="<p>Username: <b>admin</b> | Password source: "+String(adminPassword80[0]?"Independent web password":"Printer access code (legacy mode)")+"</p>";
    h+="<section><form method='post' action='/security'>"+csrfField()+"<p><label>Current password <input type='password' name='current' autocomplete='current-password' maxlength='63' required></label></p><p><label>New password <input type='password' name='next' autocomplete='new-password' minlength='8' maxlength='63' required></label></p><p><label>Confirm new password <input type='password' name='confirm' autocomplete='new-password' minlength='8' maxlength='63' required></label></p><button>Change password</button></form></section><p>Use 8-63 printable ASCII characters, no spaces. Changing this password does not change the printer access code. Digest authentication is used, but password forms travel over local HTTP, not encrypted HTTPS. Only use a trusted LAN. Passwords are excluded from backups.</p><p>Forgot password? Use the physical setup recovery described in <a href='/product'>Product Center</a>.</p></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/security",HTTP_POST,[](){
    if(!v68Post())return;
    String current=webServer.arg("current"),next=webServer.arg("next"),confirm=webServer.arg("confirm");
    if(current!=adminSecret80()){webServer.send(403,"text/plain","Current password incorrect");return;}
    if(next!=confirm||!validAdmin80(next)){webServer.send(400,"text/plain","New passwords must match, 8-63 printable characters without spaces");return;}
    if(!saveAdmin80(next)){webServer.send(500,"text/plain","Password save failed; old password remains active");return;}
    webServer.send(200,"text/html; charset=utf-8","<p>Password changed. Reopen the dashboard and log in as admin with the new password.</p><p><a href='/'>Dashboard</a></p>");
  });
  webServer.on("/profiles",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Display profiles");
    h+="<p>Save three personal display presets. Includes palette, clock, effect, startup brand, brightness and display schedules. Does not include printer credentials, LED, Telegram, fleet or histories.</p>";
    for(int i=0;i<3;i++){
      DisplayProfile80 v{};bool exists=readProfile80(i,v);String k=String(i);
      h+="<section><h2>Slot "+String(i+1)+": "+(exists?htmlSafe(v.name):String("Empty"))+"</h2>";
      if(exists)h+="<p>"+String(THEME_NAME[v.theme])+" | "+CLOCK_STYLE_NAME[v.clock]+" | "+String(v.brightness)+"%</p>";
      h+="<form method='post' action='/profiles' onsubmit=\"return confirm('Save current display to this slot?')\">"+csrfField()+"<input type='hidden' name='slot' value='"+k+"'><input type='hidden' name='action' value='save'><label>Profile name <input name='name' maxlength='24' required value='"+(exists?htmlSafe(v.name):String("Profile ")+String(i+1))+"'></label><button>Save current display</button></form>";
      if(exists)h+="<form method='post' action='/profiles' onsubmit=\"return confirm('Apply this profile?')\">"+csrfField()+"<input type='hidden' name='slot' value='"+k+"'><input type='hidden' name='action' value='apply'><button>Apply profile</button></form>";
      h+="</section>";
    }
    h+="<p>Profiles are stored locally in NVS and survive normal firmware updates. They are not included in the existing configuration backup.</p></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/profiles",HTTP_POST,[](){
    if(!v68Post())return;int slot;if(!v68Number("slot",0,2,slot)){webServer.send(400,"text/plain","Invalid slot");return;}
    String action=webServer.arg("action");bool ok=false;
    if(action=="save")ok=storeProfile80(slot,webServer.arg("name"));else if(action=="apply")ok=applyProfile80(slot);else{webServer.send(400,"text/plain","Invalid action");return;}
    if(!ok){webServer.send(400,"text/plain","Profile invalid or NVS unavailable");return;}
    redirect68("/profiles");
  });
}

void noteSensor81(bool ok,uint32_t now){
  if(demo80)return;
  if(ok){++sensorReadOK81;sensorFailStreak81=0;lastSensorGood81=now;}
  else {++sensorReadFail81;if(sensorFailStreak81<UINT32_MAX)++sensorFailStreak81;}
}
// The elapsed time is clipped to the planned end. Transitions, or observations
// more than 15s apart, are unclassified instead of assuming the link stayed up.
void advanceSoak81(SoakRun81& run,uint32_t now,uint8_t flags){
  if(run.state!=1)return;
  uint32_t raw=now-run.prev,remaining=run.target-run.elapsed,dt=raw>remaining?remaining:raw;
  bool before=(run.flags&4)!=0,after=(flags&4)!=0;
  if(raw>15000||before!=after)run.unknown+=dt;
  else if(after)run.live+=dt;else run.offline+=dt;
  if(before&&!after&&dt)++run.losses;
  run.elapsed+=dt;run.prev=now;run.flags=flags;
  if(run.elapsed>=run.target)run.state=2;
}
uint8_t healthFlags81(){
  uint8_t f=0;if(WiFi.status()==WL_CONNECTED)f|=1;
  if(mqtt.connected())f|=2;
  if(printerOnline()&&stateSeen)f|=4;
  if(sensorValid)f|=8;
  if(stripEnabled)f|=16;
  if(stripEnabled&&stripReady)f|=32;
  return f;
}
void storeSoakPoint81(uint32_t freeBytes,uint32_t largest,int16_t rssi){
  SoakPoint81 pt={soak81.elapsed/1000,freeBytes,largest,soak81.maxGap,
    soak81.sensorErrors,soak81.ledErrors,rssi,soak81.flags};
  if(soak81.count&&soakPoints81[soak81.count-1].seconds==pt.seconds)
    soakPoints81[soak81.count-1]=pt;
  else if(soak81.count<SOAK81_CAP)soakPoints81[soak81.count++]=pt;
  else soakPoints81[SOAK81_CAP-1]=pt; // always retain the final observation
}
void startSoak81(uint32_t hours){
  if(demo80||(hours!=1&&hours!=24&&hours!=72))return;
  soak81=SoakRun81{};
  soak81.target=hours*3600000UL;soak81.state=1;soak81.prev=soak81.loopPrev=millis();
  soak81.flags=healthFlags81();
  soak81.sensorBase=sensorReadFail81;soak81.sensorOkBase=sensorReadOK81;
  soak81.ledBase=stripFramesFailed;soak81.ledOkBase=stripFramesOk;
  soak81.mqttBase=mqttAttempts;soak81.wifiBase=wifiAttempts;
  soak81.webErrorBase=dashboardError90;soak81.jsonErrorBase=mqttErrors75;
  soak81.startFree=soak81.endFree=soak81.minFree=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
  soak81.startBlock=soak81.endBlock=soak81.minBlock=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
  storeSoakPoint81(soak81.startFree,soak81.minBlock,(soak81.flags&1)?(int16_t)WiFi.RSSI():0);
}
void serviceSoak81(bool stop){
  if(demo80||soak81.state!=1)return;
  uint32_t now=millis(),gap=now-soak81.loopPrev;soak81.loopPrev=now;
  if(gap>soak81.maxGap)soak81.maxGap=gap;
  if(!stop&&now-soak81.prev<1000&&now-soak81.prev<soak81.target-soak81.elapsed)return;
  advanceSoak81(soak81,now,healthFlags81());
  uint32_t freeBytes=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
  uint32_t largest=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
  soak81.endFree=freeBytes;soak81.endBlock=largest;
  if(freeBytes<soak81.minFree)soak81.minFree=freeBytes;
  if(largest<soak81.minBlock)soak81.minBlock=largest;
  soak81.sensorErrors=sensorReadFail81-soak81.sensorBase;
  soak81.sensorReads=sensorReadOK81-soak81.sensorOkBase;
  soak81.ledErrors=stripFramesFailed-soak81.ledBase;soak81.ledFrames=stripFramesOk-soak81.ledOkBase;
  soak81.mqttRetries=mqttAttempts-soak81.mqttBase;soak81.wifiRetries=wifiAttempts-soak81.wifiBase;
  soak81.webErrors=dashboardError90-soak81.webErrorBase;soak81.jsonErrors=mqttErrors75-soak81.jsonErrorBase;
  if(stop&&soak81.state==1)soak81.state=3;
  // Capture at most one point per interval; do not invent data for missed intervals.
  uint32_t interval=max((uint32_t)1,(uint32_t)((soak81.target/1000+95)/96));
  if(soak81.state!=1||soak81.elapsed/1000/interval>soakPoints81[soak81.count-1].seconds/interval)
    storeSoakPoint81(freeBytes,largest,(soak81.flags&1)?(int16_t)WiFi.RSSI():0);
}

String duration81(uint32_t ms){uint32_t sec=ms/1000;return observedDuration(sec)+" "+String(sec%60)+"s";}
void setup81Routes(){
  webServer.on("/hardware",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Hardware Health");
    h+="<section><h2>Display and board</h2><p>ESP32-S3 | Reset reason: "+String(resetReasonText())+" | Uptime: "+observedDuration(uptime80Ms/1000)+"</p>";
    h+="<p>TFT: "+String(tft.width())+" x "+String(tft.height())+" | Sprite: "+String(spriteReady?"Allocated":"Unavailable")+" | "+String(visualColorDepth)+"-bit</p><small>Allocation and driver state are software observations, not confirmation of physical display output.</small></section>";
    h+="<section><h2>SHT41 sensor</h2><p>I2C: "+String(i2cReady?"Initialized":"Unavailable")+" | Sensor: "+String(sensorValid?"Valid reading":shtInitialized?"Reading unavailable":"Not initialized")+"</p>";
    h+="<p>"+roomTemperature()+" | "+roomRH()+"</p><p>Successful reads: "+String(sensorReadOK81)+" | Failed attempts: "+String(sensorReadFail81)+" | Consecutive failures: "+String(sensorFailStreak81)+"</p>";
    h+="<p>Last success: "+(sensorReadOK81?String((millis()-lastSensorGood81)/1000)+" s ago":String("None"))+"</p></section>";
    h+="<section><h2>External LED</h2><p>Driver: "+String(!stripEnabled?"Disabled":stripReady?"Ready":"Waiting / unavailable")+" | Pixels: "+String(stripCount)+"</p>";
    h+="<p>Successful / failed RMT submissions: "+String(stripFramesOk)+" / "+String(stripFramesFailed)+" | Initialization failures: "+String(stripInitFailed)+"</p><p>Estimated current: "+(stripEnabled&&stripReady?String(stripEstimatedMa)+" mA":String("--"))+"</p><small>Estimated only; the monitor has no voltage or current sensor. A ready driver does not prove that pixels light up.</small></section>";
    h+="<section><h2>Existing GPIO assignments</h2><table><tr><th>Signal</th><th>GPIO</th></tr><tr><td>EC11 A / B / switch</td><td>"+String(ENC_A_PIN)+" / "+String(ENC_B_PIN)+" / "+String(ENC_SW_PIN)+"</td></tr>";
    h+="<tr><td>Pause / Stop</td><td>"+String(EXTRA_SW_PIN)+" / "+String(STOP_SW_PIN)+"</td></tr><tr><td>SHT41 SDA / SCL</td><td>"+String(SHT_SDA_PIN)+" / "+String(SHT_SCL_PIN)+"</td></tr><tr><td>External LED data</td><td>"+String(EXTERNAL_WS2812_PIN)+"</td></tr><tr><td>Factory reset</td><td>"+String(RESET_BUTTON_PIN)+"</td></tr></table><p>TFT wiring remains in your TFT_eSPI setup.</p><p>Use Offline Demo &gt; Hardware Self-Test for physical buttons and color output. Live Pause and Stop still control the main printer.</p></section>";
    h+="<section><h2>Display stability</h2><p>Screensaver: "+String(saverActive?(manualSaver?"Manual":"Automatic"):"Off")+" | Print-start wakes this boot: "+String(saverWakeCount89)+"</p><p>UI NVS save failures: "+String(uiSaveErrors89)+" | Settings: "+String(uiSavePending?"Pending":"Saved / no pending changes")+"</p></section>";
    h+="<p><a href='/hardware'>Refresh</a> | <a href='/soak'>Reliability test</a></p></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/soak",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Reliability Test");
    const char* status=soak81.state==1?"Running":soak81.state==2?"Completed":soak81.state==3?"Stopped":"Not started";
    h+="<section><h2>"+String(status)+"</h2><p>Passive observation during normal use. No printer commands, extra LED load, or forced restart. Data is RAM-only; download before restarting or updating firmware.</p>";
    if(soak81.state){
      uint32_t classified=soak81.live+soak81.offline;
      h+="<progress max='"+String(soak81.target/1000)+"' value='"+String(soak81.elapsed/1000)+"'></progress><p>"+duration81(soak81.elapsed)+" / "+duration81(soak81.target)+"</p>";
      h+="<p>Fresh printer telemetry: "+(classified?String(100.0*soak81.live/classified,1)+"%":String("--"))+" of classified time</p><p>Live / offline / unclassified: "+duration81(soak81.live)+" / "+duration81(soak81.offline)+" / "+duration81(soak81.unknown)+"</p>";
      h+="<p>Observed telemetry losses: "+String(soak81.losses)+" | Wi-Fi / MQTT retries: "+String(soak81.wifiRetries)+" / "+String(soak81.mqttRetries)+"</p>";
      h+="<p>Initial / last / minimum internal RAM: "+String(soak81.startFree/1024)+" / "+String(soak81.endFree/1024)+" / "+String(soak81.minFree/1024)+" KiB</p>";
      h+="<p>Initial / last / minimum largest block: "+String(soak81.startBlock/1024)+" / "+String(soak81.endBlock/1024)+" / "+String(soak81.minBlock/1024)+" KiB</p>";
      h+="<p>Dashboard build errors: "+String(soak81.webErrors)+" | MQTT JSON errors: "+String(soak81.jsonErrors)+"</p>";
      h+="<p>Worst loop gap: "+String(soak81.maxGap)+" ms | Sensor successful / failed attempts: "+String(soak81.sensorReads)+" / "+String(soak81.sensorErrors)+" | LED successful / failed sends: "+String(soak81.ledFrames)+" / "+String(soak81.ledErrors)+"</p>";
      h+="<p>Recorded samples: "+String(soak81.count)+" / "+String(SOAK81_CAP)+" | <a href='/soak.csv' download>Download CSV trend</a> | <a href='/soak-summary.txt' download>Download summary</a></p>";
      if(soak81.state==1)h+="<form method='post'>"+csrfField()+"<button name='action' value='stop'>Stop test and keep data</button></form>";
    }
    if(soak81.state!=1)h+="<form method='post' onsubmit=\"return confirm('Start a new test? Previous test data will be replaced.')\">"+csrfField()+"<button name='action' value='1'>Start 1-hour check</button> <button name='action' value='24'>Start 24-hour test</button> <button name='action' value='72'>Start 72-hour test</button></form>";
    h+="<p><a href='/soak'>Refresh</a> | <a href='/hardware'>Hardware Health</a></p></section><small>Sampled observations, not a safety certification. Transition intervals and observation gaps over 15 s are unclassified. RAM is observed roughly once per second. CSV points at roughly 38 s / 15 min / 45 min for 1 / 24 / 72 h, plus start and finish. Disconnected or powered-off printers can legitimately reduce availability. A reboot resets this test; no data is persisted.</small></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/soak",HTTP_POST,[](){
    if(!v68Post())return;String action=webServer.arg("action");
    if(action=="stop"&&soak81.state==1)serviceSoak81(true);
    else if((action=="1"||action=="24"||action=="72")&&soak81.state!=1&&!otaPending75&&!otaArmed()&&!otaWriting)startSoak81(action=="1"?1:action=="24"?24:72);
    else{webServer.send(409,"text/plain","Invalid test action or test already running / OTA pending");return;}
    redirect68("/soak");
  });
  webServer.on("/soak-summary.txt",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();
    if(!soak81.state){webServer.send(404,"text/plain","No test recorded");return;}
    String report; if(!report.reserve(2048)){webServer.send(503,"text/plain","Insufficient RAM");return;}
    report="PrintDeck V10.0 Alpha 1 - Reliability test\r\n";
    report+="Status: "+String(soak81.state==1?"Running":soak81.state==2?"Completed":"Stopped")+"\r\n";
    report+="Planned milliseconds: "+String(soak81.target)+"\r\nObserved milliseconds: "+String(soak81.elapsed)+"\r\n";
    report+="Fresh / offline / unclassified ms: "+String(soak81.live)+" / "+String(soak81.offline)+" / "+String(soak81.unknown)+"\r\n";
    report+="Telemetry losses: "+String(soak81.losses)+"\r\nWi-Fi / MQTT retries: "+String(soak81.wifiRetries)+" / "+String(soak81.mqttRetries)+"\r\n";
    report+="Initial / last / minimum free internal RAM bytes: "+String(soak81.startFree)+" / "+String(soak81.endFree)+" / "+String(soak81.minFree)+"\r\n";
    report+="Initial / last / minimum largest block bytes: "+String(soak81.startBlock)+" / "+String(soak81.endBlock)+" / "+String(soak81.minBlock)+"\r\n";
    report+="Dashboard build errors: "+String(soak81.webErrors)+"\r\nMQTT JSON errors: "+String(soak81.jsonErrors)+"\r\n";
    report+="Worst loop gap ms: "+String(soak81.maxGap)+"\r\nSensor successful / failed attempts: "+String(soak81.sensorReads)+" / "+String(soak81.sensorErrors)+"\r\nLED successful / failed submissions: "+String(soak81.ledFrames)+" / "+String(soak81.ledErrors)+"\r\n";
    report+="Samples: "+String(soak81.count)+"\r\nReset reason at start of current boot: "+String(resetReasonText())+"\r\n";
    report+="RAM-only passive test: reboots erase results. Unclassified includes transitions and gaps over 15 s. LED submission is not physical output verification. No pass/fail certification.\r\n";
    webServer.sendHeader("Content-Disposition","attachment; filename=printdeck-reliability-summary.txt");webServer.send(200,"text/plain; charset=utf-8",report);
  });
  webServer.on("/soak.csv",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();
    if(!soak81.state){webServer.send(404,"text/plain","No test recorded");return;}
    // A bounded allocation avoids a long sequence of network writes in the main loop.
    String csv;if(!csv.reserve(12500)){webServer.send(503,"text/plain","Insufficient RAM; try again later");return;}
    csv="elapsed_s,wifi,mqtt,fresh_telemetry,sensor_valid,led_enabled,led_ready,rssi_dbm,internal_free_bytes,largest_free_block_bytes,worst_loop_gap_ms,sensor_failed_attempts,led_failed_sends\r\n";
    for(uint8_t i=0;i<soak81.count;i++){
      const SoakPoint81& p=soakPoints81[i];char line[150],rssi[8]="";
      if(p.flags&1)snprintf(rssi,sizeof(rssi),"%d",(int)p.rssi);
      int n=snprintf(line,sizeof(line),"%lu,%d,%d,%d,%d,%d,%d,%s,%lu,%lu,%lu,%lu,%lu\r\n",
        (unsigned long)p.seconds,!!(p.flags&1),!!(p.flags&2),!!(p.flags&4),!!(p.flags&8),!!(p.flags&16),!!(p.flags&32),rssi,
        (unsigned long)p.freeBytes,(unsigned long)p.largestBytes,(unsigned long)p.maxGap,(unsigned long)p.sensorErrors,(unsigned long)p.ledErrors);
      if(n<0||n>=(int)sizeof(line)||!csv.concat(line)){webServer.send(503,"text/plain","CSV allocation failed");return;}
    }
    webServer.sendHeader("Content-Disposition","attachment; filename=printdeck-reliability.csv");webServer.send(200,"text/csv; charset=utf-8",csv);
  });
}

// Store the selected policy separately from printer credentials and display
// backups. A configuration restore must never silently enable printer writes.
bool parseConnection82(const String& text,uint8_t& mode){
  if(text=="LAN"){mode=CONN82_LAN;return true;}
  if(text=="HYBRID"){mode=CONN82_HYBRID;return true;}
  return false;
}
bool printerWrites82(){return !demo80&&!selectionFault88&&pendingAction!=SWITCH_PRINTER88&&connectionMode82==CONN82_LAN;}
const char* connectionName82(){return demo80?"DEMO":connectionMode82==CONN82_LAN?"LAN Only":"Hybrid";}
bool saveConnection82(uint8_t mode){
  if(demo80||(mode!=CONN82_LAN&&mode!=CONN82_HYBRID))return false;
  if(active88){FleetStore88 f=fleet88;f.mode[active88-1]=mode;if(!saveFleet88(f))return false;connectionMode82=mode;return true;}
  Preferences p;if(!p.begin(NVS_NAMESPACE,false))return false;
  bool ok=p.getUChar("conn82",255)==mode;
  if(!ok)ok=p.putUChar("conn82",mode)==1&&p.getUChar("conn82",255)==mode;
  p.end();if(ok)connectionMode82=mode;return ok;
}
void loadConnection82(bool legacyConfig){
  connectionMode82=CONN82_HYBRID;
  Preferences p;if(!p.begin(NVS_NAMESPACE,true))return;
  bool present=p.isKey("conn82");uint8_t stored=p.getUChar("conn82",255);p.end();
  if(stored==CONN82_LAN||stored==CONN82_HYBRID){connectionMode82=stored;return;}
  // A valid older V8.1 config used LAN controls. Preserve it unless storage
  // is corrupt/unavailable. Fresh installs start in monitoring-only mode.
  if(!present&&legacyConfig)saveConnection82(CONN82_LAN);
}
bool changeConnection82(uint8_t mode){
  if(demo80||otaPending75||otaArmed()||otaWriting||pendingAction!=NO_ACTION||inFlight!=PRINT_NONE)return false;
  if(mode!=CONN82_LAN&&mode!=CONN82_HYBRID)return false;
  if(mode==connectionMode82)return true;
  if(!saveConnection82(mode))return false;
  // No reconnect: same endpoint / credentials. Do not reset job history.
  // Discard held buttons and unfinished control editors at the policy boundary.
  readEncoder();encKey.begin();extraKey.begin();stopKey.begin();
  printerEditing=false;settingsEditing=false;revealCode=false;
  if(screenPage==PAGE_TEMPERATURE||screenPage==PAGE_CONTROL)screenPage=PAGE_PRINTER;
  slideDirection=0;uiDirty=true;
  showFeedback(mode==CONN82_HYBRID?"Hybrid: monitoring only":"LAN policy: controls enabled");
  return true;
}
void setup82Routes(){
  webServer.on("/connection",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Connection Manager");
    bool lan=printerWrites82(),link=wifiReady85(),connected=mqtt.connected(),fresh=printerOnline();
    h+="<section><h2>"+String(connectionName82())+"</h2><p><b>"+String(lan?"Printer commands permitted by client policy":"Monitoring only - printer commands blocked")+"</b></p><p>Both policies connect to the printer IP over local MQTT TLS on port 8883. This is a manual selection, not detection of the printer's actual LAN/Cloud mode.</p>";
    h+="<form method='post' action='/connection'>"+csrfField()+"<label><input type='radio' name='mode' value='LAN' "+String(lan?"checked":"")+"> LAN Only / Developer Mode</label><small>Choose only if the printer allows third-party commands. The white Pause/Resume and orange Stop keys can act immediately, without confirmation.</small>";
    h+="<label><input type='radio' name='mode' value='HYBRID' "+String(lan?"":"checked")+"> Hybrid (printer remains in Bambu Cloud)</label><small>Read-only telemetry, local LED, alerts and thumbnail when available. All printer control writes, including light and temperature, are blocked. Use the printer or Bambu Handy to control printing.</small>";
    h+="<label><input type='checkbox' name='confirmLan' value='1'> I confirm my printer permits LAN control and understand physical keys and authenticated web controls send commands.</label><small>Required only when changing from Hybrid to LAN.</small><p><button name='action' value='save'>Save connection policy</button></p></form></section>";
    h+="<section><h2>Local link diagnostics</h2><table><tr><th>Check</th><th>Observed status</th></tr>";
    h+="<tr><td>Wi-Fi</td><td>"+String(link?"Connected":"Offline")+(link?" / "+String(WiFi.RSSI())+" dBm":String(""))+"</td></tr>";
    h+="<tr><td>Monitor IP</td><td>"+(link?WiFi.localIP().toString():String("--"))+"</td></tr>";
    h+="<tr><td>MQTT endpoint</td><td>"+String(PRINTER_IP)+":8883</td></tr>";
    h+="<tr><td>MQTT session</td><td>"+String(connected?"Connected":"Disconnected")+"</td></tr>";
    h+="<tr><td>Last connection attempt</td><td>"+(lastMqttResult82==-101?String("Not attempted"):lastMqttResult82==-100?String("Subscription failed"):lastMqttResult82==0?String("Connected and subscribed"):String("MQTT result ")+String(lastMqttResult82))+"</td></tr>";
    h+="<tr><td>Fresh telemetry</td><td>"+(fresh?String("Received ")+String((millis()-lastReport)/1000)+" s ago":String("None / stale"))+"</td></tr>";
    h+="<tr><td>Printer state report</td><td>"+(fresh&&stateSeen?htmlSafe(printer.state)+" / "+String((millis()-lastStateReport)/1000)+" s ago":String("Waiting for state"))+"</td></tr>";
    h+="<tr><td>Telemetry messages / JSON errors</td><td>"+String(mqttReports75)+" / "+String(mqttErrors75)+"</td></tr>";
    h+="<tr><td>Status queries sent / attempts</td><td>"+String(statusPublished82)+" / "+String(statusRequests82)+"</td></tr>";
    h+="<tr><td>Blocked control dispatches</td><td>"+String(blockedCommands82)+"</td></tr></table>";
    h+="<form method='post' action='/connection'>"+csrfField()+"<button name='action' value='status'>Request status only</button></form><small>This sends the fixed read-only pushall request; MQTT publish success does not prove the printer responded. Counters are since startup.</small><p><a href='/connection'>Refresh diagnostics</a> | <a href='/device'>Configure base printer / Wi-Fi</a></p></section>";
    h+="<section><h2>Smart recovery</h2><p><b>"+String(networkStage85())+"</b> | "+String(networkCause85)+"</p>";
    h+="<table><tr><th>Session counters</th><th>Value</th></tr><tr><td>Wi-Fi losses / IP changes</td><td>"+String(wifiLosses85)+" / "+String(ipChanges85)+"</td></tr>";
    h+="<tr><td>MQTT losses / silent resets</td><td>"+String(mqttLosses85)+" / "+String(silentResets85)+"</td></tr><tr><td>Manual reconnects</td><td>"+String(manualReconnects85)+"</td></tr>";
    h+="<tr><td>Next reconnect (when disconnected)</td><td>"+((!wifiUp85||!mainSession85)?String(retryRemaining85())+" s":String("--"))+"</td></tr></table>";
    h+="<form method='post' action='/connection'>"+csrfField()+"<p><button name='action' value='reconnect'>Reconnect MQTT</button></p></form><small>Disconnects only PrintDeck's monitoring session; it does not pause, resume or stop the printer. Reconnects are rate-limited and blocked while a command, OTA or background transfer is pending.</small>";
    h+="<p>With saved credentials, the TFT and room sensor work while Wi-Fi is unavailable. To change Wi-Fi while offline, hold EC11 and external Stop during power-on to open setup AP. The AP does not open automatically after a normal network loss.</p></section>";
    h+="<section><h2>Test Hybrid</h2><ol><li>Choose Hybrid and save before enabling Cloud on the printer.</li><li>Keep printer and PrintDeck on a reachable local network, with correct printer IP, serial and LAN access code.</li><li>Check MQTT session, telemetry and state. If MQTT connects but there is no report, request status and check printer firmware/network.</li><li>Use the printer or Bambu Handy for all print commands. Thumbnail requires local file access. No automatic policy fallback and no direct cloud login.</li></ol><small>Connection uses existing local TLS without printer-certificate verification, and local HTTP administration. Use a trusted LAN; do not expose the dashboard to the Internet.</small></section></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/connection",HTTP_POST,[](){
    if(!v68Post())return;String action=webServer.arg("action");
    if(action=="reconnect"){
      if(!queueReconnect85()){webServer.send(409,"text/plain","Reconnect unavailable, busy or rate limited");return;}
      redirect68("/connection");return;
    }
    if(action=="status"){
      if(demo80||otaPending75||pendingAction!=NO_ACTION||!mqtt.connected()||millis()-lastRequest<3000){webServer.send(409,"text/plain","MQTT offline, busy, or status request throttled; retry shortly");return;}
      requestStatus();redirect68("/connection");return;
    }
    uint8_t mode;
    if(action!="save"||!parseConnection82(webServer.arg("mode"),mode)){webServer.send(400,"text/plain","Invalid connection policy");return;}
    if(mode==CONN82_LAN&&connectionMode82!=CONN82_LAN&&webServer.arg("confirmLan")!="1"){webServer.send(400,"text/plain","Confirm LAN control before enabling it");return;}
    if(!changeConnection82(mode)){webServer.send(409,"text/plain","Policy not changed: command/OTA pending or NVS unavailable");return;}
    redirect68("/connection");
  });
}

bool validCompanion83(const Companion83& v){
  if(v.magic!=COMPANION83_MAGIC||v.finishSeconds>600||v.reserved)return false;
  for(int i=0;i<3;i++){if(v.favorites[i]>7)return false;for(int j=0;j<i;j++)if(v.favorites[i]==v.favorites[j])return false;}
  return true;
}
void loadCompanion83(){
  Preferences p;Companion83 v{};
  if(p.begin(NVS_NAMESPACE,true)){if(p.getBytesLength("companion83")==sizeof(v))p.getBytes("companion83",&v,sizeof(v));p.end();}
  if(validCompanion83(v))companion83=v;
}
bool saveCompanion83(const Companion83& v){
  if(demo80||!validCompanion83(v))return false;
  Preferences p;if(!p.begin(NVS_NAMESPACE,false))return false;
  bool ok=p.putBytes("companion83",&v,sizeof(v))==sizeof(v);p.end();
  if(ok)companion83=v;return ok;
}
void exportCompanion83(JsonObject o,const Companion83& v){
  o["finishSeconds"]=v.finishSeconds;JsonArray a=o["favorites"].to<JsonArray>();for(int i=0;i<3;i++)a.add(v.favorites[i]);
}
bool parseCompanion83(JsonObjectConst o,Companion83& v){
  if(!cfgInt(o,"finishSeconds",0,600)||!o["favorites"].is<JsonArrayConst>())return false;
  JsonArrayConst a=o["favorites"].as<JsonArrayConst>();if(a.size()!=3)return false;
  Companion83 next={COMPANION83_MAGIC,(uint16_t)o["finishSeconds"].as<int>(),{},0};
  for(int i=0;i<3;i++){if(!a[i].is<int>()||a[i].as<int>()<0||a[i].as<int>()>7)return false;next.favorites[i]=(uint8_t)a[i].as<int>();}
  if(!validCompanion83(next))return false;v=next;return true;
}
void serviceFinish83(){
  if(demo80)return;
  if(recordedOutcomeThisLoop&&stats.count&&stats.history[(stats.head+PRINT_HISTORY_MAX-1)%PRINT_HISTORY_MAX].outcome==1){
    finishAt83=millis();finishActive83=companion83.finishSeconds>0;
  }
  if(!printerOnline()||hmsActive()||printer.state=="FAILED"||printer.state=="STOPPED"||
     printerPreparingVisual()||printer.state=="RUNNING"||printer.state=="PAUSE")finishActive83=false;
  if(!companion83.finishSeconds)finishActive83=false;
  if(finishActive83&&companion83.finishSeconds&&millis()-finishAt83>=(uint32_t)companion83.finishSeconds*1000UL)finishActive83=false;
}
bool timedFinish83(uint32_t now){
  return finishActive83&&companion83.finishSeconds&&now-finishAt83<(uint32_t)companion83.finishSeconds*1000UL;
}

// Fixed QR Model 2, version 2-M, byte encoding, one RS block (28+16),
// mask 0. Enough for http:// plus any IPv4 address. No library or network.
uint8_t qrMul83(uint8_t a,uint8_t b){
  uint8_t z=0;while(b){if(b&1)z^=a;bool high=a&128;a<<=1;if(high)a^=0x1d;b>>=1;}return z;
}
void qrCell83(uint8_t (&m)[25][25],int x,int y,bool dark){
  if(x>=0&&x<25&&y>=0&&y<25)m[y][x]=2|(dark?1:0);
}
bool encodeQr83(const char* text,uint8_t (&matrix)[25][25]){
  size_t n=strlen(text);if(n>26)return false;
  uint8_t data[44]={},gen[16]={};gen[15]=1;uint8_t root=1;
  // RS generator coefficients, excluding the leading 1.
  for(int i=0;i<16;i++){
    for(int j=0;j<16;j++){gen[j]=qrMul83(gen[j],root);if(j<15)gen[j]^=gen[j+1];}
    root=qrMul83(root,2);
  }
  int pos=0;
  auto append=[&](uint32_t v,int bits){for(int i=bits-1;i>=0;i--){if((v>>i)&1)data[pos/8]|=(uint8_t)(0x80>>(pos%8));++pos;}};
  append(4,4);append((uint32_t)n,8);for(size_t i=0;i<n;i++)append((uint8_t)text[i],8);
  append(0,min(4,224-pos));while(pos%8)append(0,1);bool pad=true;while(pos<224){append(pad?0xec:0x11,8);pad=!pad;}
  for(int i=0;i<28;i++){
    uint8_t factor=data[i]^data[28];for(int j=0;j<16;j++)data[28+j]=(j<15?data[29+j]:0)^qrMul83(gen[j],factor);
  }
  memset(matrix,0,sizeof(matrix));
  for(int i=0;i<25;i++){qrCell83(matrix,6,i,i%2==0);qrCell83(matrix,i,6,i%2==0);}
  const int centers[3][2]={{3,3},{21,3},{3,21}};
  for(int k=0;k<3;k++)for(int dy=-4;dy<=4;dy++)for(int dx=-4;dx<=4;dx++){
    int d=max(abs(dx),abs(dy));qrCell83(matrix,centers[k][0]+dx,centers[k][1]+dy,d!=2&&d!=4);
  }
  for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++)qrCell83(matrix,18+dx,18+dy,max(abs(dx),abs(dy))!=1);
  constexpr uint16_t format=0x5412; // M, mask 0, BCH + XOR
  // Arduino defines bit(n) as a macro; never use that name for format extraction.
  auto qrFormatBit=[&](int i){return ((format>>i)&1u)!=0;};
  for(int i=0;i<=5;i++)qrCell83(matrix,8,i,qrFormatBit(i));
  qrCell83(matrix,8,7,qrFormatBit(6));qrCell83(matrix,8,8,qrFormatBit(7));qrCell83(matrix,7,8,qrFormatBit(8));
  for(int i=9;i<15;i++)qrCell83(matrix,14-i,8,qrFormatBit(i));
  for(int i=0;i<8;i++)qrCell83(matrix,24-i,8,qrFormatBit(i));
  for(int i=8;i<15;i++)qrCell83(matrix,8,10+i,qrFormatBit(i));
  qrCell83(matrix,8,17,true);
  int idx=0;
  for(int right=24;right>=1;right-=2){if(right==6)right=5;
    bool up=((right+1)&2)==0;
    for(int vert=0;vert<25;vert++)for(int col=0;col<2;col++){
      int x=right-col,y=up?24-vert:vert;if(matrix[y][x]&2)continue;
      bool b=idx<352&&((data[idx/8]>>(7-idx%8))&1);++idx;
      matrix[y][x]=(uint8_t)(b^((x+y)%2==0));
    }
  }
  return idx==359; // 44 codewords and 7 remainder modules
}
// V8.6: production Web Access page. Keep the exact QR version 2-M and
// six-pixel modules verified on the real ST7789 in V8.3.3.
void drawQr83(){
  if(WiFi.status()!=WL_CONNECTED||WiFi.localIP()==IPAddress(0,0,0,0)){
    spr.fillSprite(BG);
    textAt("WEB ACCESS",10,5,FG,2);
    spr.drawFastHLine(8,29,304,TRACK);
    spr.fillRoundRect(8,45,304,137,10,CARD);
    centerText("Wi-Fi disconnected",160,87,ORANGE,2);
    centerText("Connect Wi-Fi to show the QR",160,115,FG,2);
    centerText("The printer monitor keeps retrying",160,146,GRAY,1);
    centerText("Press EC11: back",160,225,GRAY,1);pushFrame();return;
  }
  IPAddress ip=WiFi.localIP();
  uint16_t palette[]={BG,CARD,FG,GRAY,ACCENT,TRACK};
  uint32_t key=visualHash((const uint8_t*)palette,sizeof(palette))^
               visualHash((const uint8_t*)personal.brand,strlen(personal.brand))^
               visualHash((const uint8_t*)printerName,strlen(printerName));
  if(qrDirectValid831&&qrDirectIp831==ip&&qrVisualKey84==key)return;
  String url=String("http://")+ip.toString();
  uint8_t matrix[25][25];
  if(!encodeQr83(url.c_str(),matrix)){
    spr.fillSprite(BG);textAt("WEB ACCESS",10,5,FG,2);
    centerText("QR unavailable",160,85,ORANGE,2);
    centerText(url,160,125,FG,2);centerText("Press EC11: back",160,225,GRAY,1);
    pushFrame();return;
  }
  // White QR tile: 25 modules + 4-module quiet zone on each side.
  // Left 198 x 198 tile, clear right column, no decoration inside quiet zone.
  constexpr int scale=6,side=33*scale,tileX=8,tileY=24;
  constexpr int x=tileX+4*scale,y=tileY+4*scale;
  spr.fillSprite(BG);
  textAt(fitText(String(personal.brand)+" / WEB",224,2),9,3,FG,2);
  spr.fillRoundRect(249,2,63,19,6,mix565(ACCENT,CARD,3));
  centerText("LOCAL",280,11,ACCENT,1);
  spr.fillRect(tileX,tileY,side,side,TFT_WHITE);
  spr.fillRoundRect(214,24,98,198,9,CARD);
  textAt("SCAN TO",222,36,GRAY,1);
  textAt("CONNECT",222,51,FG,2);
  spr.drawFastHLine(222,76,82,TRACK);
  textAt("PRINTER",222,87,GRAY,1);
  textAt(fitText(String(printerName),82,1),222,104,FG,1);
  textAt("NETWORK",222,128,GRAY,1);
  spr.fillCircle(226,151,3,ACCENT);
  textAt("Wi-Fi ready",234,145,FG,1);
  textAt("Same Wi-Fi",222,170,FG,1);
  textAt("Login: admin",222,189,GRAY,1);
  centerText(fitText(url,198,1),107,231,FG,1);
  centerText("EC11: back",263,231,GRAY,1);
  // Sprite only for surrounding UI; paint optical black/white directly over it.
  slideDirection=0;stripesValid=false;spr.pushSprite(0,0);
  tft.startWrite();tft.fillRect(tileX,tileY,side,side,TFT_WHITE);
  for(int row=0;row<25;row++)for(int col=0;col<25;){
    if(!(matrix[row][col]&1)){++col;continue;}
    int end=col+1;while(end<25&&(matrix[row][end]&1))++end;
    tft.fillRect(x+col*scale,y+row*scale,(end-col)*scale,scale,TFT_BLACK);col=end;
  }
  tft.endWrite();
  qrDirectIp831=ip;qrVisualKey84=key;qrDirectValid831=true;fullPush75++;
}
void drawFocus83(){
  spr.fillSprite(BG);drawPageHeading("PRINT FOCUS");
  bool online=printerOnline(),active=online&&isPreviewJob(printer.state);int pct=(active||(online&&printer.state=="FINISH"))&&printer.progress>=0?constrain(printer.progress,0,100):-1;
  centerText(fitText(active?printer.filename:online?displayState():String("Waiting for MQTT"),300,2),160,45,FG,2);
  centerText(pct<0?String("--%"):String(pct)+"%",160,90,ACCENT,5);
  drawProgressBar(18,121,284,8,pct<0?0:pct*10,ACCENT);
  centerText("TIME LEFT",87,147,GRAY,1);centerText(active?formatTime(printer.remaining):String("--"),87,165,FG,2);
  centerText("ETA",235,147,GRAY,1);centerText(active&&printer.state=="RUNNING"&&printer.remaining>=0&&clockReady()?timeText(time(nullptr)+(time_t)printer.remaining*60,"%H:%M"):String("--"),235,165,FG,2);
  centerText(String("NOZZLE ")+temperatureText(visualTemp901(true,false,online,millis()))+" C",85,192,NOZZLE_COLOR,2);
  centerText(String("BED ")+temperatureText(visualTemp901(false,false,online,millis()))+" C",235,192,BED_COLOR,2);
  centerText(!printerWrites82()?"HYBRID / MONITOR ONLY":"LAN / physical keys active",160,214,!printerWrites82()?ORANGE:GRAY,1);
  centerText("Press or rotate EC11: return",160,231,GRAY,1);pushFrame();
}
const char* favoriteName83(uint8_t n){
  const char* names[]={"External LED","Night manual","Brightness","Clock now","Refresh status","Web QR","Print focus","Diagnostics"};return n<8?names[n]:"Back";
}
void favoriteAction83(){
  if(favoriteIndex83>=3){screenPage=PAGE_SETTINGS;settingsEditing=true;settingsIndex=22;return;}
  if(otaArmed()||otaWriting){showFeedback("OTA active - try later");return;}
  uint8_t a=companion83.favorites[favoriteIndex83];
  if(a<=4){quickIndex=a;quickAction();}
  else if(a==5){qrFromFavorites84=true;screenPage=PAGE_QR83;}
  else if(a==6)screenPage=PAGE_FOCUS83;
  else{diagnosticsPage=0;screenPage=PAGE_DIAGNOSTICS;}
  uiDirty=true;
}
void drawFavorites83(){
  spr.fillSprite(BG);drawPageHeading("FAVORITES");
  for(int i=0;i<4;i++){int y=40+i*40;bool focus=favoriteIndex83==i;uint8_t a=i<3?companion83.favorites[i]:255;
    spr.fillRoundRect(8,y,304,34,7,focus?mix565(ACCENT,CARD,2):CARD);focusOutline(8,y,304,34,focus);
    textAt(favoriteName83(a),18,y+8,FG,2);
    String value=a==0?String(stripEnabled?"On":"Off"):a==1?String(nightMode?"On":"Off"):a==2?String(brightnessPct)+"%":a==4?String("Request"):a==255?String(""):String("Open");
    rightText(value,303,y+8,ACCENT,2);
  }
  centerText(commandFeedback.length()?fitText(commandFeedback,304,1):String("Configure favorites in Web Settings"),160,217,GRAY,1);
  centerText("Rotate / press   Hold: home",160,231,GRAY,1);pushFrame();
}

// Read announcements only. Untrusted SSDP strings are never used as credentials
// or endpoints, and no discovered printer is selected automatically.
bool parseDiscovery83(char* packet,Discovery83& out){
  if(strncmp(packet,"NOTIFY * HTTP/1.1",17)&&strncmp(packet,"HTTP/1.1 200 OK",15))return false;
  bool bambu=false;char serial[64]={},model[32]={};
  char* line=packet;
  while(line&&*line){
    char* next=strchr(line,'\n');if(next)*next++=0;
    size_t len=strlen(line);while(len&&(line[len-1]=='\r'||line[len-1]==' '||line[len-1]=='\t'))line[--len]=0;
    char* colon=strchr(line,':');
    if(colon){*colon++=0;while(*colon==' '||*colon=='\t')++colon;
      if((!strcasecmp(line,"NT")||!strcasecmp(line,"ST"))&&!strncasecmp(colon,"urn:bambulab-com:device:",24))bambu=true;
      else if(!strcasecmp(line,"USN")){
        if(!strncasecmp(colon,"uuid:",5))colon+=5;size_t n=strcspn(colon,":");
        if(n>=8&&n<sizeof(serial)){bool valid=true;for(size_t i=0;i<n;i++)if(!isalnum((unsigned char)colon[i]))valid=false;if(valid){memcpy(serial,colon,n);serial[n]=0;}}
      }else if(!strcasecmp(line,"DevModel.bambu.com")){
        size_t n=strlen(colon);if(n&&n<sizeof(model)){bool valid=true;for(size_t i=0;i<n;i++)if(!isalnum((unsigned char)colon[i])&&colon[i]!='-'&&colon[i]!='_')valid=false;if(valid)strcpy(model,colon);}
      }
    }
    line=next;
  }
  if(!bambu||!serial[0])return false;
  strcpy(out.serial,serial);strcpy(out.model,model[0]?model:"Unknown");return true;
}
bool startDiscovery83(){
  if(demo80||WiFi.status()!=WL_CONNECTED||otaPending75||otaArmed()||otaWriting||pendingAction!=NO_ACTION||safeMode75||heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<24000||heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<8000)return false;
  if(discoveryState83==1)return false;
  discoveryUdp83.stop();discoveryCount83=0;
  if(!discoveryUdp83.beginMulticast(IPAddress(239,255,255,250),2021)){discoveryState83=3;return false;}
  discoveryAt83=millis();discoveryState83=1;return true;
}
void serviceDiscovery83(){
  if(discoveryState83!=1)return;
  if(demo80||WiFi.status()!=WL_CONNECTED||otaPending75||otaArmed()||otaWriting||safeMode75||heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<16000||millis()-discoveryAt83>=20000UL){
    discoveryUdp83.stop();discoveryState83=2;return;
  }
  // Limit work per main-loop pass. Only same-subnet senders, packet <= 1023 bytes.
  for(int i=0;i<2;i++){
    int size=discoveryUdp83.parsePacket();if(size<=0)break;
    IPAddress src=discoveryUdp83.remoteIP(),local=WiFi.localIP(),mask=WiFi.subnetMask();
    char packet[1024];int n=discoveryUdp83.read((uint8_t*)packet,sizeof(packet)-1);
    if(size>1023){discoveryUdp83.read((uint8_t*)packet,sizeof(packet)-1);continue;}
    if(n!=size||src==local||src[0]==0||src[0]>=224||((uint32_t)src&(uint32_t)mask)!=((uint32_t)local&(uint32_t)mask))continue;
    packet[n]=0;Discovery83 item{};if(!parseDiscovery83(packet,item))continue;
    for(int j=0;j<4;j++)item.ip[j]=src[j];
    int slot=-1;for(int j=0;j<discoveryCount83;j++)if(!strcmp(discovered83[j].serial,item.serial)){slot=j;break;}
    if(slot<0&&discoveryCount83<DISCOVERY83_MAX)slot=discoveryCount83++;
    if(slot>=0)discovered83[slot]=item;
  }
}

void setup83Routes(){
  webServer.on("/share",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();
    String h=v68Page("Connect & share");
    IPAddress ip=WiFi.localIP();
    if(WiFi.status()!=WL_CONNECTED||ip==IPAddress(0,0,0,0)){
      h+="<section><h2>Wi-Fi unavailable</h2><p>Reconnect to the local network and reload this page.</p></section></body></html>";
      webServer.send(503,"text/html; charset=utf-8",h);return;
    }
    String url=String("http://")+ip.toString();
    uint8_t matrix[25][25];
    h.reserve(h.length()+5500);
    h+="<section><h2>"+htmlSafe(String(printerName))+"</h2><p>Scan from another device on the same Wi-Fi. Web authentication is still required.</p>";
    if(encodeQr83(url.c_str(),matrix)){
      h+="<div style='display:flex;justify-content:center'><svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 33 33' width='264' height='264' style='max-width:100%;height:auto' role='img' aria-label='Dashboard QR code' shape-rendering='crispEdges'><rect width='33' height='33' fill='white'/><path fill='black' d='";
      char run[32];
      for(int row=0;row<25;row++)for(int col=0;col<25;){
        if(!(matrix[row][col]&1)){++col;continue;}
        int end=col+1;while(end<25&&(matrix[row][end]&1))++end;
        snprintf(run,sizeof(run),"M%d %dh%dv1h-%dz",col+4,row+4,end-col,end-col);
        h+=run;col=end;
      }
      h+="'/></svg></div>";
    }else h+="<p>QR unavailable. Use the address below.</p>";
    h+="<p><label for='shareUrl'>Dashboard address</label></p><input id='shareUrl' readonly style='width:100%;font-family:monospace' value='"+url+"'><p><button type='button' id='copyUrl'>Copy address</button> <a href='"+url+"' target='_blank' rel='noopener'>Open dashboard</a></p><p id='copyStatus' role='status'></p>";
    h+="<p><small>The address may change when the router assigns a new IP. QR contains only the local HTTP address, never your password or printer access code. Do not expose the dashboard to the Internet.</small></p></section>";
    h+=R"HTML(<script>
document.getElementById('copyUrl').onclick=async()=>{
 const f=document.getElementById('shareUrl'),s=document.getElementById('copyStatus');
 try{if(navigator.clipboard&&window.isSecureContext){await navigator.clipboard.writeText(f.value);s.textContent='Address copied';return;}}catch(e){}
 f.focus();f.select();f.setSelectionRange(0,f.value.length);
 try{if(document.execCommand('copy')){s.textContent='Address copied';return;}}catch(e){}
 s.textContent='Address selected. Use the browser Copy action.';
};
</script></body></html>)HTML";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/discovery",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Discover printers");
    h+="<section><h2>"+String(discoveryState83==1?"Listening for 20 seconds":discoveryState83==2?"Scan complete":discoveryState83==3?"UDP unavailable":"Ready")+"</h2><p>Listens for Bambu SSDP announcements on the local network. Results are unverified hints; no credentials, no automatic pairing or IP change.</p><form method='post'>"+csrfField()+"<button>Start discovery</button></form><p><a href='/discovery'>Refresh results</a></p></section>";
    h+="<section><h2>Found "+String(discoveryCount83)+" printers</h2><table><tr><th>IP / Model code</th><th>Serial</th></tr>";
    for(int i=0;i<discoveryCount83;i++){const Discovery83& r=discovered83[i];IPAddress ip(r.ip[0],r.ip[1],r.ip[2],r.ip[3]);
      h+="<tr><td>"+ip.toString()+" / "+htmlSafe(String(r.model))+"</td><td>"+htmlSafe(String(r.serial))+(strcmp(r.serial,SERIAL_NUMBER)==0?" (configured serial)":"")+"</td></tr>";}
    h+="</table><p>Verify the address and serial on the printer, then use <a href='/device'>Device &amp; network</a> to configure it manually. Access Code is still required.</p><small>Some printer firmware or Wi-Fi networks do not deliver discovery packets. If no results, use manual IP.</small></section></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/discovery",HTTP_POST,[](){
    if(!v68Post())return;if(!startDiscovery83()){webServer.send(409,"text/plain","Discovery already running, unavailable or temporarily blocked");return;}redirect68("/discovery");
  });
  webServer.on("/companion",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Smart Companion");
    h+="<section><h2>Favorites &amp; completion LED</h2><form method='post'>"+csrfField();
    for(int i=0;i<3;i++){h+="<label>Favorite "+String(i+1)+" <select name='f"+String(i)+"'>";
      for(int j=0;j<8;j++)h+="<option value='"+String(j)+"' "+String(companion83.favorites[i]==j?"selected":"")+">"+favoriteName83(j)+"</option>";
      h+="</select></label>";}
    h+="<label>Finish LED duration (seconds) <input type='number' name='finish' min='0' max='600' value='"+String(companion83.finishSeconds)+"' required></label><small>0 keeps the previous FINISH behavior. 1-600 seconds celebrates a locally observed completed job, then returns to idle LED. Warnings, OTA and new print states override it. Choose animation and color in LED Studio.</small><p><button>Save companion</button></p></form></section>";
    h+="<section><h2>On the TFT</h2><p>Settings &gt; Web QR, Print Focus or Favorites. Press/rotate EC11 to leave Focus; dedicated physical controls retain the selected LAN/Hybrid policy. The normal dashboard and screensaver remain unchanged.</p><p>Web QR uses a single verified black-and-white code and returns home after two minutes of inactivity. <a href='/share'>Share the dashboard address</a> from another screen. Normal web login still applies.</p></section></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/companion",HTTP_POST,[](){
    if(!v68Post())return;int duration;Companion83 next=companion83;
    if(!v68Number("finish",0,600,duration)){webServer.send(400,"text/plain","Invalid duration");return;}next.finishSeconds=duration;
    for(int i=0;i<3;i++){int f;if(!v68Number("f"+String(i),0,7,f)){webServer.send(400,"text/plain","Invalid favorite");return;}next.favorites[i]=f;}
    if(!validCompanion83(next)){webServer.send(400,"text/plain","Choose three distinct favorites");return;}
    if(!saveCompanion83(next)){webServer.send(500,"text/plain","NVS write failed");return;}uiDirty=true;redirect68("/companion");
  });
}

void setupWebServer() {
  webServer.on("/device", HTTP_GET, []() {
    if (!webAuthenticated()) return;
    webHeaders();
    String html = R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>PrintDeck V10.0 Alpha 1</title><style>
*{box-sizing:border-box}body{margin:0;background:#101719;color:#eef4f3;font:16px system-ui,sans-serif}
main{max-width:520px;margin:32px auto;padding:20px}h1{font-size:26px;color:#00d68f}
section{background:#192329;border:1px solid #303e42;border-radius:12px;padding:20px;margin:16px 0}
h2{font-size:17px;margin:0 0 14px}p{line-height:1.5;color:#c5d0d3}
button{width:100%;padding:13px;border:0;border-radius:8px;font:600 16px system-ui;cursor:pointer;background:#00b777;color:#062419}
.danger{background:#a83636;color:white}small{color:#93a6ab}form{margin:12px 0}</style></head><body><main>
<a href='/#settings' style='color:#37e3a1'>Back to settings</a><h1>Device &amp; network</h1><section><h2>Device information</h2>)HTML";
    html += "<p>ESP32 IP: " + WiFi.localIP().toString() + "</p>";
    html += "<p>Printer IP: " + String(PRINTER_IP) + "</p>";
    html += "<p>Serial: " + String(SERIAL_NUMBER) + "</p>";
    html += "<p>Policy: "+String(connectionName82())+" | <a href='/connection'>Connection Manager</a></p>";
    html += "<p>MQTT: " + String(printerOnline() ? "Online" : (mqtt.connected() ? "Waiting for data" : "Disconnected")) + "</p>";
    html += "</section><section><h2>Configuration</h2><p>Open setup Wi-Fi to change network or base printer (slot 1) settings. This returns selection to printer 1. Edit other printers in Fleet.</p>";
    html += "<form method='post' action='/configure' onsubmit=\"return confirm('Restart into setup Wi-Fi?')\"><input type='hidden' name='token' value='" +
            String(csrfToken) + "'><button>Reconfigure device</button></form>";
    html += "<form method='post' action='/reset' onsubmit=\"return confirm('Erase all settings?')\">"
            "<input type='hidden' name='token' value='" + String(csrfToken) +
            "'><button class='danger'>Factory reset</button></form></section>"
            "<small>Local network only. Printer controls are available only on the physical device.</small></main></body></html>";
    webServer.send(200, "text/html; charset=utf-8", html);
  });
  webServer.on("/configure", HTTP_POST, []() { handleAction(RECONFIGURE); });
  webServer.on("/reset", HTTP_POST, []() { handleAction(FACTORY_RESET); });
  setupOtaRoutes();
  setupUiWebRoutes();
  setupConnectedRoutes();
  setupAutomationRoutes();
  setupV68Routes();
  setupV69Routes();setupIntelligence87();setupPersonalRoutes();setup75Routes();setup80Routes();setup81Routes();setup82Routes();setup83Routes();
  webServer.onNotFound([]() { webServer.send(404, "text/plain", "Not found"); });
  webServer.begin();
  Serial.print("Management: http://");
  Serial.println(WiFi.localIP());
}

