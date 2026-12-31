// V7.5: one optional, bounded worker at a time; no secondary control topic commands.
void exportAutoJson86(JsonObject o,const Auto86& v){
  o["schedule"]=v.schedule!=0;o["startMin"]=v.startMin;o["endMin"]=v.endMin;
  o["quietPct"]=v.quietPct;o["idleOffMin"]=v.idleOffMin;o["keepAwake"]=v.keepAwake!=0;
  o["envHoldSec"]=v.envHoldSec;o["envRepeatMin"]=v.envRepeatMin;
}
bool parseAutoJson86(JsonObjectConst o,Auto86& v){
  if(!o["schedule"].is<bool>()||!o["keepAwake"].is<bool>()||
     !cfgInt(o,"startMin",0,1439)||!cfgInt(o,"endMin",0,1439)||!cfgInt(o,"quietPct",0,50)||
     !cfgInt(o,"idleOffMin",0,120)||!cfgInt(o,"envHoldSec",15,300)||!cfgInt(o,"envRepeatMin",0,240))return false;
  Auto86 next={AUTO86_MAGIC,(uint16_t)o["startMin"].as<int>(),(uint16_t)o["endMin"].as<int>(),
    (uint16_t)o["idleOffMin"].as<int>(),(uint16_t)o["envHoldSec"].as<int>(),(uint16_t)o["envRepeatMin"].as<int>(),
    (uint8_t)o["schedule"].as<bool>(),(uint8_t)o["quietPct"].as<int>(),(uint8_t)o["keepAwake"].as<bool>(),0};
  if(!validAuto86(next))return false;v=next;return true;
}
bool validPerf75(const Perf75& v){
  return v.magic==PERF75_MAGIC&&v.mode<=2&&v.autoIdle<=1&&v.idleTft>=10&&v.idleTft<=100&&v.idleLed>=5&&v.idleLed<=50&&v.pollSeconds>=20&&v.pollSeconds<=120&&v.textOnly<=1;
}
const FleetConfig75& config88(uint8_t slot){return slot&&slot<FLEET_N88?fleet88.slots[slot-1]:base88;}
bool validFleet75(const FleetConfig75& v){
  if(v.enabled>1||!memchr(v.name,0,sizeof(v.name))||!memchr(v.ip,0,sizeof(v.ip))||!memchr(v.code,0,sizeof(v.code))||!memchr(v.serial,0,sizeof(v.serial)))return false;
  if(!v.enabled)return true;
  IPAddress ip,mainIp;
  return validName(v.name)&&validConfig(v.ip,v.code,v.serial)&&ip.fromString(v.ip)&&ip.toString()==String(v.ip)&&
    mainIp.fromString(base88.ip)&&strcmp(v.serial,base88.serial)!=0&&ip.toString()!=mainIp.toString();
}
bool validFleetStore88(const FleetStore88& f){
  if(f.magic!=FLEET_MAGIC88)return false;
  for(uint8_t i=0;i<3;i++){
    if(f.mode[i]>1||!validFleet75(f.slots[i]))return false;
    if(!f.slots[i].enabled)continue;
    for(uint8_t j=0;j<i;j++)if(f.slots[j].enabled&&(!strcmp(f.slots[i].serial,f.slots[j].serial)||!strcmp(f.slots[i].ip,f.slots[j].ip)))return false;
  }
  return true;
}
bool saveFleet88(const FleetStore88& f){
  if(!validFleetStore88(f))return false;
  Preferences p;if(!p.begin(NVS_NAMESPACE,false))return false;
  bool ok=p.putBytes("fleet88",&f,sizeof(f))==sizeof(f);p.end();if(ok)fleet88=f;return ok;
}
void loadFleet88(bool forceBase){
  base88.enabled=1;strlcpy(base88.ip,PRINTER_IP,sizeof(base88.ip));strlcpy(base88.code,ACCESS_CODE,sizeof(base88.code));
  strlcpy(base88.serial,SERIAL_NUMBER,sizeof(base88.serial));strlcpy(base88.name,"Bambu Lab A1",sizeof(base88.name));
  Preferences p;FleetSelection88 selection{};FleetStore88 saved{};FleetStore75 old{};bool hasNew=false,hasSelection=false,selectionReadable=false,storageOK=false;
  if(p.begin(NVS_NAMESPACE,true)){
    storageOK=true;
    p.getString("printer_name","Bambu Lab A1").toCharArray(base88.name,sizeof(base88.name));
    hasNew=p.getBytesLength("fleet88")==sizeof(saved);
    if(hasNew)p.getBytes("fleet88",&saved,sizeof(saved));
    else if(p.getBytesLength("fleet75")==sizeof(old))p.getBytes("fleet75",&old,sizeof(old));
    size_t n=p.getBytesLength("select88");hasSelection=n!=0;
    if(n==sizeof(selection))selectionReadable=p.getBytes("select88",&selection,sizeof(selection))==sizeof(selection);p.end();
  }
  if(hasNew&&validFleetStore88(saved))fleet88=saved;
  else if(!hasNew&&old.magic==FLEET75_MAGIC){
    FleetStore88 migrated=fleet88;
    for(uint8_t i=0;i<2;i++)if(validFleet75(old.slots[i])){
      migrated.slots[i]=old.slots[i];if(!validFleetStore88(migrated))migrated.slots[i]=FleetConfig75{};
    }
    fleet88=migrated;saveFleet88(migrated); // old slots were read-only, preserve Hybrid
  }
  active88=0;selectionFault88=false;
  bool validSelection=selectionReadable&&selection.magic==FLEET_MAGIC88&&selection.slot<FLEET_N88&&config88(selection.slot).enabled&&
      memchr(selection.serial,0,sizeof(selection.serial))&&!strcmp(selection.serial,config88(selection.slot).serial);
  if(!forceBase&&validSelection)active88=selection.slot;
  else if(!forceBase&&(!storageOK||(hasSelection&&!validSelection)))selectionFault88=true;
  else if(forceBase&&hasSelection){bool ok=p.begin(NVS_NAMESPACE,false);if(ok){ok=p.remove("select88");p.end();}selectionFault88=!ok;}
  if(active88){const FleetConfig75& c=config88(active88);applyConfig(c.ip,c.code,c.serial);connectionMode82=fleet88.mode[active88-1];}
  fleetFocus88=active88;
}
bool selectPrinter88(uint8_t slot){
  if(demo80||slot>=FLEET_N88||(slot==active88&&!selectionFault88)||!config88(slot).enabled||pendingAction!=NO_ACTION||
    inFlight!=PRINT_NONE||otaArmed()||otaWriting||otaPending75||fleetBusy75||telegramBusy||previewBusy||uiSavePending)return false;
  FleetSelection88 sel{};sel.magic=FLEET_MAGIC88;sel.slot=slot;strlcpy(sel.serial,config88(slot).serial,sizeof(sel.serial));
  Preferences p;if(!p.begin(NVS_NAMESPACE,false))return false;
  bool ok=p.putBytes("select88",&sel,sizeof(sel))==sizeof(sel);p.end();
  if(ok){pendingAction=SWITCH_PRINTER88;printerEditing=settingsEditing=false;revealCode=false;}
  return ok;
}
void loadPerformance75(){
  Preferences p;if(!p.begin(NVS_NAMESPACE,true))return;
  Perf75 v{};if(p.getBytesLength("perf75")==sizeof(v)){p.getBytes("perf75",&v,sizeof(v));if(validPerf75(v))perf75=v;}
  p.end();
}
bool optionalMemory75(){
  return heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)>=100000&&heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)>=40000;
}
bool fleetNetworkWindow75(){
  if(WiFi.status()!=WL_CONNECTED)return false;
  // When the main printer is offline, fit a secondary poll into its backoff window.
  if(mqtt.connected())return true;
  uint32_t elapsed=millis()-lastMQTT;
  return mqttRetryDelay>=20000UL&&elapsed<mqttRetryDelay-12000UL;
}
bool idleScene75(){
  return stateSeen&&printerOnline()&&!hmsActive()&&(printer.state=="IDLE"||printer.state=="FINISH");
}
#if defined(CONFIG_APP_ROLLBACK_ENABLE) && CONFIG_APP_ROLLBACK_ENABLE
// Override Arduino's weak C hook only when the platform enables rollback.
extern "C" bool verifyRollbackLater(){return true;}
#endif
void beginRecovery75(){
  esp_reset_reason_t reason=esp_reset_reason();
  bool unexpected=reason==ESP_RST_PANIC||reason==ESP_RST_INT_WDT||reason==ESP_RST_TASK_WDT||reason==ESP_RST_WDT;
  if(recovery75.magic!=RECOVERY75_MAGIC||!unexpected){recovery75.magic=RECOVERY75_MAGIC;recovery75.earlyCrashes=0;}
  else if(recovery75.stable)recovery75.earlyCrashes=1;
  else if(recovery75.earlyCrashes<255)recovery75.earlyCrashes++;
  recovery75.stable=0;safeMode75=recovery75.earlyCrashes>=2;
  esp_ota_img_states_t state;
  const esp_partition_t* app=esp_ota_get_running_partition();
  otaPending75=app&&esp_ota_get_state_partition(app,&state)==ESP_OK&&state==ESP_OTA_IMG_PENDING_VERIFY;
  otaCheck75=otaPending75?"Pending boot verification":"No pending verification";
  if(safeMode75)Serial.println("V7.5 safe mode: optional network workers suspended");
}
void serviceRecovery75(){
  if(!readyAt75)return;
  if(!recovery75.stable&&millis()-readyAt75>=60000UL){recovery75.stable=1;recovery75.earlyCrashes=0;}
  if(otaPending75&&!otaVerifyTried75&&millis()-readyAt75>=45000UL&&loopCount75>=100){
    if(!wifiReady85()){otaCheck75="Waiting for Wi-Fi before verification";return;}
    otaVerifyTried75=true;
    if(safeMode75||!spriteReady||heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<30000){
      otaCheck75="Self-check incomplete; image not confirmed";return;
    }
    esp_err_t rc=esp_ota_mark_app_valid_cancel_rollback();
    if(rc==ESP_OK){otaPending75=false;otaCheck75="Boot verified";}
    else otaCheck75="Boot verification API failed";
  }
}
uint32_t refreshInterval75(bool dirty,bool motion,bool saver,bool staticSaver,bool alarm){
  const uint32_t quick[]={65,45,110},normal[]={1500,1000,2000};
  const uint8_t mode=perf75.mode<=2?perf75.mode:0;
  if(alarm)return dirty?45:250;
  if(dirty||slideDirection)return quick[mode];
  if(motion)return mode==2?110:45;
  if(saver&&!staticSaver){uint32_t tick=personal.speed==1?500:personal.speed==3?125:250;return mode==2?max(tick,(uint32_t)250):tick;}
  if(saver)return 1000; // clock stays legible even when the effect is disabled
  return normal[mode];
}
const char* perfName75(){return perf75.mode==1?"Smooth":perf75.mode==2?"Eco":"Balanced";}
FleetSample75* workerSample75=nullptr; // only accessed by the single fleet worker
const char* workerTopic75=nullptr;
void fleetCallback75(char* topic,byte* payload,unsigned int length){
  if(!workerSample75||!workerTopic75||!topic||strcmp(topic,workerTopic75))return;
  JsonDocument filter;auto f=filter["print"].to<JsonObject>();
  for(const char* key:{"gcode_state","mc_percent","mc_remaining_time","nozzle_temper","bed_temper","stg_cur","print_error"})f[key]=true;
  f["hms"][0]["code"]=true;
  JsonDocument d;if(deserializeJson(d,payload,length,DeserializationOption::Filter(filter)))return;
  JsonObjectConst p=d["print"].as<JsonObjectConst>();if(p.isNull())return;
  FleetSample75& r=*workerSample75;
  if(p["gcode_state"].is<const char*>()){
    const char* val=p["gcode_state"].as<const char*>();
    if(val&&strlen(val)<sizeof(r.state)){strcpy(r.state,val);r.seen=true;}
  }
  if(p["mc_percent"].is<int>()){int v=p["mc_percent"];r.progress=v>=0&&v<=100?v:-1;}
  if(p["mc_remaining_time"].is<int>()){int v=p["mc_remaining_time"];r.remaining=v>=0&&v<=100000?v:-1;}
  if(p["nozzle_temper"].is<float>()||p["nozzle_temper"].is<int>()){float v=p["nozzle_temper"];r.nozzle=isfinite(v)&&v>=0&&v<=350?v:-1;}
  if(p["bed_temper"].is<float>()||p["bed_temper"].is<int>()){float v=p["bed_temper"];r.bed=isfinite(v)&&v>=0&&v<=150?v:-1;}
  if(p["stg_cur"].is<int>()){int v=p["stg_cur"];r.stage=v>=-1&&v<=255?v:-1;}
  if(p["print_error"].is<uint32_t>())r.error=p["print_error"].as<uint32_t>()!=0;
  if(p["hms"].is<JsonArrayConst>())r.hms=p["hms"].size()>0;
}
void fleetWorker75(void* arg){
  FleetJob75* j=(FleetJob75*)arg;FleetSample75 result{};result.slot=j->slot;result.status=2;
  {
    WiFiClientSecure secure;secure.setInsecure();secure.setHandshakeTimeout(5);
    PubSubClient c(secure);c.setSocketTimeout(2);c.setKeepAlive(15);
    c.setServer(j->cfg.ip,MQTT_PORT);c.setCallback(fleetCallback75);
    char clientId[32];snprintf(clientId,sizeof(clientId),"M75-%08lX-%u",(unsigned long)(ESP.getEfuseMac()&0xffffffff),j->slot);
    char report[80],request[80];snprintf(report,sizeof(report),"device/%s/report",j->cfg.serial);snprintf(request,sizeof(request),"device/%s/request",j->cfg.serial);
    workerSample75=&result;workerTopic75=report;
    if(c.setBufferSize(32768)&&WiFi.status()==WL_CONNECTED&&c.connect(clientId,"bblp",j->cfg.code)&&c.subscribe(report)){
      result.status=3;
      if(c.publish(request,"{\"pushing\":{\"sequence_id\":\"75\",\"command\":\"pushall\"}}")){
        uint32_t started=millis();while(c.connected()&&WiFi.status()==WL_CONNECTED&&millis()-started<4500UL){
          c.loop();if(result.seen&&result.progress>=0&&result.nozzle>=0&&result.bed>=0&&millis()-started>=900)break;
          delay(20);
        }
        if(result.seen)result.status=1;
      }
    }
    c.disconnect();secure.stop();workerSample75=nullptr;workerTopic75=nullptr;
  }
  result.at=millis();memset(j->cfg.code,0,sizeof(j->cfg.code));delete j;
  xQueueSend(fleetQueue75,&result,portMAX_DELAY);vTaskDelete(nullptr);
}
bool fleetFresh75(int i){
  return i>=0&&i<FLEET_N88&&i!=active88&&config88(i).enabled&&WiFi.status()==WL_CONNECTED&&fleetSamples75[i].status==1&&fleetSamples75[i].seen&&
    millis()-fleetSamples75[i].at<=max((uint32_t)120000,(uint32_t)(perf75.pollSeconds*3000UL));
}
const char* fleetStatus75(int i){
  if(i<0||i>=FLEET_N88||!config88(i).enabled)return "Disabled";
  if(i==active88)return printerOnline()&&stateSeen?printer.state.c_str():"Offline";
  const FleetSample75& r=fleetSamples75[i];
  if(fleetFresh75(i))return (!strcmp(r.state,"FAILED")||!strcmp(r.state,"STOPPED"))?r.state:(r.error||r.hms)?"WARNING":r.state;
  if(safeMode75)return "Safe mode";
  if(WiFi.status()!=WL_CONNECTED)return "Wi-Fi offline";
  if(fleetBusy75&&fleetSlot75==i)return "Polling";
  if(r.status==1)return "Stale";
  if(r.status==2)return "Link failed";
  if(r.status==3)return "No state";
  return "Waiting";
}
void serviceFleet75(){
  FleetSample75 r;
  if(fleetQueue75&&xQueueReceive(fleetQueue75,&r,0)==pdTRUE){
    fleetBusy75=false;if(r.slot<FLEET_N88&&r.slot!=active88&&config88(r.slot).enabled){passiveNotice88(r.slot,r);fleetSamples75[r.slot]=r;fleetLast75[r.slot]=millis();if(r.status==1)fleetSuccess75++;else fleetFailure75++;if(screenPage==PAGE_FLEET)uiDirty=true;}
  }
  if(fleetBusy75||safeMode75||otaPending75||otaArmed()||otaWriting||pendingAction!=NO_ACTION||inFlight!=PRINT_NONE||
     !fleetNetworkWindow75()||previewBusy||telegramBusy||!optionalMemory75())return;
  uint32_t now=millis();if(now-readyAt75<15000UL||now-fleetLaunch75<5000UL)return;
  for(int n=0;n<FLEET_N88;n++){
    int i=(fleetNext75+n)%FLEET_N88;
    if(i==active88||!config88(i).enabled||(fleetLast75[i]&&now-fleetLast75[i]<uint32_t(perf75.pollSeconds)*1000UL))continue;
    if(!fleetQueue75)fleetQueue75=xQueueCreate(1,sizeof(FleetSample75));if(!fleetQueue75)return;
    FleetJob75* j=new(std::nothrow) FleetJob75();if(!j)return;
    j->cfg=config88(i);j->slot=i;fleetSlot75=i;fleetNext75=(i+1)%FLEET_N88;fleetLaunch75=now;fleetLast75[i]=now;
    fleetBusy75=true;
    if(xTaskCreate(fleetWorker75,"fleet75",10240,j,1,nullptr)!=pdPASS){fleetBusy75=false;memset(j->cfg.code,0,sizeof(j->cfg.code));delete j;fleetFailure75++;}
    return;
  }
}
void passiveNotice88(uint8_t slot,const FleetSample75& sample){
  if(sample.status!=1||!sample.seen||slot==active88||!telegramEnabled||!telegramToken[0]||!telegramChat[0]||safeMode75)return;
  const FleetSample75& prev=fleetSamples75[slot];
  // A first snapshot, lost interval or already-terminal job is not a new event.
  if(prev.status!=1||!prev.seen||sample.at-prev.at>max(180000UL,(unsigned long)perf75.pollSeconds*4000UL))return;
  const char* event=nullptr;
  bool wasActive=!strcmp(prev.state,"RUNNING")||!strcmp(prev.state,"PREPARE")||!strcmp(prev.state,"PREPARING")||!strcmp(prev.state,"PAUSE")||!strcmp(prev.state,"SLICING");
  if(wasActive&&strcmp(sample.state,prev.state)){
    if(!strcmp(sample.state,"FINISH"))event="Print completed";
    else if(!strcmp(sample.state,"FAILED"))event="Print failed";
    else if(!strcmp(sample.state,"STOPPED"))event="Print stopped";
  }
  if(!event&&(sample.error||sample.hms)&&!(prev.error||prev.hms))event="Printer warning";
  if(!event)return;
  if(!noticeQueue)noticeQueue=xQueueCreate(3,sizeof(Notice));if(!noticeQueue)return;
  Notice n{};n.queuedAt=millis();snprintf(n.text,sizeof(n.text),"%s\n%s\nFleet snapshot / read-only\nProgress: %s",config88(slot).name,event,sample.progress>=0?(String(sample.progress)+"%").c_str():"--");enqueueNotice(n,false);
}
void drawFleet75(){
  spr.fillSprite(BG);drawPageHeading("PRINTER FLEET");
  if(confirmFleet88&&millis()-confirmAt88>=10000)confirmFleet88=false;
  for(uint8_t n=0;n<FLEET_N88;n++){
    int y=32+n*42;bool main=n==active88,enabled=config88(n).enabled;
    bool fresh=main?printerOnline()&&stateSeen:fleetFresh75(n);
    String name=main?String(printerName):enabled?String(config88(n).name):String("Printer ")+String(n+1);
    String state=main?(fresh?displayState():String("Offline")):String(fleetStatus75(n));
    bool warn=main?hmsActive()||printer.state=="FAILED":fresh&&(fleetSamples75[n].hms||fleetSamples75[n].error||state=="FAILED"||state=="STOPPED");
    int progress=fresh?(main?printer.progress:fleetSamples75[n].progress):-1;
    float noz=fresh?(main?printer.nozzle:fleetSamples75[n].nozzle):-1,bed=fresh?(main?printer.bed:fleetSamples75[n].bed):-1;
    spr.fillRoundRect(8,y,304,39,6,main?mix565(ACCENT,CARD,2):CARD);
    if(n==fleetFocus88)spr.drawRoundRect(8,y,304,39,6,ACCENT);
    textAt(fitText(name,160,2),15,y+2,main?ACCENT:FG,2);rightText(fitText(state,123,1),303,y+4,warn?RED:fresh?ACCENT:GRAY,1);
    textAt(String(main?"ACTIVE  ":enabled?"VIEW  ":"DISABLED  ")+temperatureText(noz)+" / "+temperatureText(bed)+" C",15,y+22,GRAY,1);
    rightText(progress>=0?String(progress)+"%":String("--"),302,y+19,ACCENT,2);
  }
  if(confirmFleet88)centerText(fitText(String("Switch to ")+config88(fleetFocus88).name+"?",300,2),160,207,ORANGE,2);
  else centerText(commandFeedback.length()?fitText(commandFeedback,300,1):selectionFault88?String("Confirm printer to unlock target"):String("Controls locked in fleet selector"),160,207,selectionFault88?ORANGE:GRAY,1);
  centerText(confirmFleet88?"Press again to confirm / turn to cancel":"Turn: select / press: open / hold: home",160,225,GRAY,1);pushFrame();
}
void exportFleet75(JsonArray out){
  for(uint8_t i=0;i<FLEET_N88;i++)if(i!=active88&&config88(i).enabled){
    bool live=fleetFresh75(i);const FleetSample75& r=fleetSamples75[i];JsonObject o=out.add<JsonObject>();
    o["name"]=config88(i).name;o["state"]=fleetStatus75(i);o["live"]=live;
    o["age"]=live?(int)((millis()-r.at)/1000):-1;o["progress"]=live?r.progress:-1;o["remaining"]=live?r.remaining:-1;
    o["nozzle"]=live?r.nozzle:-1;o["bed"]=live?r.bed:-1;o["warning"]=live&&(r.error||r.hms);
  }
}
void exportPerf75(JsonObject o,const Perf75& v){
  o["mode"]=v.mode;o["autoIdle"]=v.autoIdle!=0;o["idleTft"]=v.idleTft;o["idleLed"]=v.idleLed;o["pollSeconds"]=v.pollSeconds;o["textOnly"]=v.textOnly!=0;
}
bool parsePerf75(JsonObjectConst o,Perf75& v){
  if(!cfgInt(o,"mode",0,2)||!o["autoIdle"].is<bool>()||!cfgInt(o,"idleTft",10,100)||!cfgInt(o,"idleLed",5,50)||
     !cfgInt(o,"pollSeconds",20,120)||!o["textOnly"].is<bool>())return false;
  v={PERF75_MAGIC,(uint8_t)o["mode"].as<int>(),(uint8_t)o["autoIdle"].as<bool>(),(uint8_t)o["idleTft"].as<int>(),(uint8_t)o["idleLed"].as<int>(),(uint8_t)o["pollSeconds"].as<int>(),(uint8_t)o["textOnly"].as<bool>()};
  return validPerf75(v);
}
const char* fleetGate75(){
  if(safeMode75)return "Safe mode";if(otaPending75||otaArmed()||otaWriting)return "OTA";
  if(fleetBusy75)return "Polling";if(!fleetNetworkWindow75())return "Waiting for main reconnect window";
  if(previewBusy||telegramBusy||inFlight!=PRINT_NONE)return "Main task busy";
  if(!optionalMemory75())return "Waiting for RAM";
  return "Ready";
}

void setup75Routes(){
  webServer.on("/fleet",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Printer fleet");
    h+="<p>Active printer: <b>"+htmlSafe(printerName)+"</b> (slot "+String(active88+1)+"). TFT, keys, LED, thumbnails and detailed history follow this printer. To switch, use TFT Settings &gt; Printer fleet; turn, press twice. The monitor restarts locally; it does not send a print command.</p>";
    h+="<p>Base printer: "+htmlSafe(active88?String(base88.name):String(printerName))+" / "+htmlSafe(base88.ip)+" | Worker: "+String(fleetGate75())+"</p>";
    if(selectionFault88)h+="<p>Stored selection invalid: controls locked. Confirm target on TFT Fleet.</p>";
    if(active88)h+="<p>To edit fleet credentials, select printer 1 on the TFT first. Connection policy of the active printer is edited in Connection Manager.</p>";
    h+="<section><form method='post' action='/fleet'>"+csrfField();
    if(active88)h+="<fieldset disabled>";
    for(uint8_t i=0;i<3;i++){
      const FleetConfig75& c=fleet88.slots[i];String k=String(i);h+="<fieldset><legend>Printer "+String(i+2)+"</legend><p>Status: "+htmlSafe(String(fleetStatus75(i+1)))+"</p>";
      h+="<label><input type='checkbox' name='enable"+k+"' value='1' "+(c.enabled?"checked":"")+"> Enable printer</label><p><label>Name <input name='name"+k+"' maxlength='32' value='"+htmlSafe(c.name)+"'></label></p>";
      h+="<p><label>IPv4 <input name='ip"+k+"' maxlength='15' value='"+htmlSafe(c.ip)+"'></label></p>";
      h+="<p><label>Serial <input name='serial"+k+"' maxlength='63' value='"+htmlSafe(c.serial)+"'></label></p>";
      h+="<p><label>LAN access code <input type='password' autocomplete='new-password' name='code"+k+"' maxlength='31' placeholder='Blank keeps same IP and serial code'></label></p>";
      h+="<label>Policy <select name='mode"+k+"'><option value='HYBRID' "+String(fleet88.mode[i]==CONN82_HYBRID?"selected":"")+">Hybrid (read-only)</option><option value='LAN' "+String(fleet88.mode[i]==CONN82_LAN?"selected":"")+">LAN Only</option></select></label>";
      h+="<label><input type='checkbox' name='lan"+k+"' value='1'> Confirm this printer allows LAN control</label></fieldset>";
    }
    h+="<button>Save fleet</button>";if(active88)h+="</fieldset>";
    h+="</form></section><p>Other printers are staggered read-only snapshots. Text alerts use their own name; no thumbnail from another printer. Detailed history is recorded while selected. Polls may be delayed by memory or active tasks. All connections require local MQTT TLS access; certificate verification remains unchanged.</p></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/fleet",HTTP_POST,[](){
    if(!v68Post())return;if(active88||fleetBusy75||pendingAction!=NO_ACTION){webServer.send(409,"text/plain","Select printer 1 and wait for poll to finish");return;}
    FleetStore88 next={FLEET_MAGIC88,{}, {CONN82_HYBRID,CONN82_HYBRID,CONN82_HYBRID}};
    for(uint8_t i=0;i<3;i++){
      String k=String(i);if(webServer.arg("enable"+k)!="1")continue;
      String name=webServer.arg("name"+k),ip=webServer.arg("ip"+k),serial=webServer.arg("serial"+k),code=webServer.arg("code"+k);
      bool same=ip==fleet88.slots[i].ip&&serial==fleet88.slots[i].serial;
      if(!code.length()&&same)code=fleet88.slots[i].code;
      uint8_t mode;
      if(!parseConnection82(webServer.arg("mode"+k),mode)||!validName(name)||!validConfig(ip,code,serial)||ip.length()>15||
        (mode==CONN82_LAN&&(!same||fleet88.mode[i]!=CONN82_LAN)&&webServer.arg("lan"+k)!="1")){
        webServer.send(400,"text/plain","Invalid values or missing explicit LAN confirmation");return;}
      FleetConfig75& c=next.slots[i];c.enabled=1;name.toCharArray(c.name,sizeof(c.name));ip.toCharArray(c.ip,sizeof(c.ip));serial.toCharArray(c.serial,sizeof(c.serial));code.toCharArray(c.code,sizeof(c.code));next.mode[i]=mode;
    }
    if(!validFleetStore88(next)){webServer.send(400,"text/plain","Invalid or duplicate IP / serial; use canonical IPv4");return;}
    if(!saveFleet88(next)){webServer.send(500,"text/plain","Fleet save failed");return;}
    for(uint8_t i=0;i<FLEET_N88;i++){fleetSamples75[i]=FleetSample75{};fleetLast75[i]=0;}confirmFleet88=false;uiDirty=true;redirect68("/fleet");
  });
  webServer.on("/performance",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Performance & system health");
    uint32_t free=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),largest=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    h+="<section><h2>Runtime</h2><p>Profile: "+String(perfName75())+" | Safe mode: "+String(safeMode75?"Active":"Off")+" | Reset: "+String(resetReasonText())+"</p>";
    h+="<p>Internal free / largest block: "+String(free/1024)+" / "+String(largest/1024)+" KiB | Estimated fragmentation: "+String(free?100-(100UL*largest/free):0)+"%</p>";
    h+="<p>Observed minimum internal / largest: "+String(minInternal/1024)+" / "+String(minContiguous/1024)+" KiB | PSRAM: "+String(ESP.getFreePsram()/1024)+" KiB</p>";
    h+="<p>Frames: "+String(renderCount75)+" | Full pushes: "+String(fullPush75)+" | Partial batches: "+String(partialPush75)+" | Unchanged skipped: "+String(skipPush75)+" | Worst render: "+String(worstRender75)+" ms</p>";
    h+="<p>MQTT valid / parse failures: "+String(mqttReports75)+" / "+String(mqttErrors75)+" | Worst loop gap: "+String(worstLoopGap)+" ms | Fleet: "+String(fleetGate75())+"</p>";
    h+="<p>OTA boot check: "+String(otaCheck75)+"</p><small>Boot validation uses ESP-IDF pending-image state when the bootloader supports rollback. It is not a guarantee of rollback on every Arduino partition.</small><p><a href='/performance'>Refresh system health</a></p></section>";
    h+="<section><form method='post'>"+csrfField()+"<label>Rendering profile <select name='mode'>";
    for(int i=0;i<3;i++)h+="<option value='"+String(i)+"' "+(perf75.mode==i?"selected":"")+">"+(i==0?"Balanced":i==1?"Smooth":"Eco")+"</option>";
    h+="</select></label><p><label><input type='checkbox' name='autoIdle' value='1' "+String(perf75.autoIdle?"checked":"")+"> Idle scene automation</label></p>";
    h+="<p><label>Idle TFT cap (%) <input type='number' min='10' max='100' name='idleTft' value='"+String(perf75.idleTft)+"' required></label></p>";
    h+="<p><label>Idle external LED cap (%) <input type='number' min='5' max='50' name='idleLed' value='"+String(perf75.idleLed)+"' required></label></p>";
    h+="<p><label>Secondary snapshot interval per printer (seconds) <input type='number' min='20' max='120' name='pollSeconds' value='"+String(perf75.pollSeconds)+"' required></label></p>";
    h+="<p><label><input type='checkbox' name='textOnly' value='1' "+String(perf75.textOnly?"checked":"")+"> Use text-only Telegram for lower RAM usage</label></p><button>Save performance</button></form></section>";
    if(safeMode75)h+="<section><p>Optional workers paused after repeated early crashes. Primary monitoring and physical controls remain available.</p><form method='post' action='/performance-resume'>"+csrfField()+"<button>Resume optional services</button></form></section>";
    h+="<p>Idle caps apply only to confirmed IDLE / FINISH, after inactivity for TFT. Warnings, preparing, printing and OTA retain existing settings. No automatic printer commands.</p></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/performance",HTTP_POST,[](){
    if(!v68Post())return;int mode,tftCap,ledCap,poll;
    if(!v68Number("mode",0,2,mode)||!v68Number("idleTft",10,100,tftCap)||!v68Number("idleLed",5,50,ledCap)||!v68Number("pollSeconds",20,120,poll)){
      webServer.send(400,"text/plain","Invalid performance settings");return;}
    Perf75 next={PERF75_MAGIC,(uint8_t)mode,(uint8_t)(webServer.arg("autoIdle")=="1"),(uint8_t)tftCap,(uint8_t)ledCap,(uint8_t)poll,(uint8_t)(webServer.arg("textOnly")=="1")};
    Preferences p;if(!p.begin(NVS_NAMESPACE,false)){webServer.send(500,"text/plain","NVS unavailable");return;}
    bool ok=p.putBytes("perf75",&next,sizeof(next))==sizeof(next);p.end();
    if(!ok){webServer.send(500,"text/plain","Performance save failed");return;}perf75=next;touchUi();uiDirty=true;redirect68("/performance");
  });
  webServer.on("/performance-resume",HTTP_POST,[](){
    if(!v68Post())return;safeMode75=false;otaVerifyTried75=false;uiDirty=true;redirect68("/performance");
  });
}

void setupPersonalRoutes(){
  webServer.on("/personal-data",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();JsonDocument d;
    exportPersonalJson(d["style"].to<JsonObject>(),personal);
    exportPersonalJson(d["defaults"].to<JsonObject>(),defaultPersonal);
    d["clock"]=clockStyle;d["theme"]=uiTheme;d["activeTheme"]=activeTheme;d["autoTheme"]=autoTheme;d["token"]=csrfToken;
    String body;serializeJson(d,body);webServer.send(200,"application/json",body);
  });
  webServer.on("/personal",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();
#include "src/web/generated/personalization.h"
    webServer.send_P(200,"text/html; charset=utf-8",PERSONAL_HTML);
  });
  webServer.on("/personal",HTTP_POST,[](){
    if(!v68Post())return;PersonalStyle v=defaultPersonal;
    for(int i=0;i<5;i++)if(!parseRgb(webServer.arg("c"+String(i)),v.colors[i])){webServer.send(400,"text/plain","Invalid palette");return;}
    if(!parseRgb(webServer.arg("bubbleA"),v.bubbleA)||!parseRgb(webServer.arg("bubbleB"),v.bubbleB)){webServer.send(400,"text/plain","Invalid bubble color");return;}
    int effect,count,speed,strength,boot,clock;
    if(!v68Number("effect",0,SAVER_EFFECT_COUNT-1,effect)||!v68Number("count",4,14,count)||!v68Number("speed",1,3,speed)||
      !v68Number("strength",25,100,strength)||!v68Number("bootStyle",0,2,boot)||!v68Number("clock",0,3,clock)){
      webServer.send(400,"text/plain","Invalid personalization controls");return;}
    v.effect=effect;v.count=count;v.speed=speed;v.strength=strength;v.bootStyle=boot;v.customBubbles=webServer.arg("customBubbles")=="1";
    v.showFlags=(webServer.arg("seconds")=="1"?SHOW_SECONDS:0)|(webServer.arg("date")=="1"?SHOW_DATE:0)|
      (webServer.arg("print")=="1"?SHOW_PRINT:0)|(webServer.arg("room")=="1"?SHOW_ROOM:0);
    String brand=webServer.arg("brand");if(!brand.length()||brand.length()>24){webServer.send(400,"text/plain","Brand must be 1-24 printable ASCII characters");return;}
    brand.toCharArray(v.brand,sizeof(v.brand));
    String action=webServer.arg("action");if(action!="save"&&action!="apply"){webServer.send(400,"text/plain","Invalid action");return;}
    if(!validPersonal(v)){webServer.send(400,"text/plain","Invalid style: text and metric colors must contrast with both background and cards (4.5:1 RGB565).");return;}
    if(!savePersonal(v)){webServer.send(500,"text/plain","Personalization NVS save failed");return;}
    clockStyle=clock;if(action=="apply"){uiTheme=THEME_CUSTOM;autoTheme=false;}
    applyTheme();markUiEdited();touchUi();slideDirection=0;redirect68("/personal?saved=1");
  });
}

void setupV68Routes(){
  webServer.on("/led",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Smart LED Studio");
    h+="<p>GPIO "+String(EXTERNAL_WS2812_PIN)+" | "+String(stripCount)+" pixels | "+String(stripBrightness)+"% | "+String(stripReady?String(stripEstimatedMa)+" mA estimated":String("Driver off / waiting"))+"</p><p><a href='/automation'>Enable strip, configure count and brightness</a></p>";
    h+="<section><h2>Live LED diagnostics</h2><p>Raw MQTT: "+htmlSafe(printer.state)+" | stg_cur: "+String(printer.stage)+" | layer: "+String(printer.layer)+" | progress: "+String(printer.progress)+"%</p>";
    h+="<p>Live scene: "+String(LED_SCENE_NAMES[stripShownScene])+" | "+LED_EFFECT_NAMES[ledStyle.effects[stripShownScene]]+" | "+String(stripEnabled?"Enabled":"Disabled")+" | "+String(nightActive()?"Night":"Normal")+"</p>";
    h+="<p>Calculated lit pixels: "+String(stripPixelsLit)+"/"+String(stripCount)+" | Level: "+String(stripOutputLevel)+"/255 | "+String(stripRule86)+"</p><p>RMT successful / failed: "+String(stripFramesOk)+" / "+String(stripFramesFailed)+" | Init failed: "+String(stripInitFailed)+"</p><small>Refresh this page to sample latest values. Successful RMT write is not physical LED feedback.</small></section>";
    h+="<section><form method='post'><table><tr><th>Printer state</th><th>Color</th><th>Effect</th></tr>";
    for(int i=0;i<LED_SCENES;i++){
      h+="<tr><td>"+String(LED_SCENE_NAMES[i])+"</td><td><input type='color' name='c"+String(i)+"' value='"+rgbHex(ledStyle.colors[i])+"'></td><td><select name='e"+String(i)+"'>";
      for(int j=0;j<LED_EFFECTS;j++)h+="<option value='"+String(j)+"'"+String(j==ledStyle.effects[i]?" selected":"")+">"+LED_EFFECT_NAMES[j]+"</option>";
      h+="</select></td></tr>";
    }
    h+="</table><p><small>Rainbow Chase cycles through the full RGB palette and ignores the single color picker. Animation step and reverse direction still apply.</small></p><label>Animation step (100-1000 ms) <input type='number' name='interval' min='100' max='1000' value='"+String(ledStyle.interval)+"' required></label>";
    h+="<label>Estimated current cap (100-600 mA) <input type='number' name='ma' min='100' max='600' value='"+String(ledStyle.currentMa)+"' required></label>";
    h+="<label><input type='checkbox' name='reverse' value='1' "+String(ledStyle.reverse?"checked":"")+"> Reverse pixel direction</label><p><small>Current estimate covers the configured pixel count, not a measurement or hardware protection. The 100-600 mA cap is unchanged; longer strips may be dimmer. Night mode limits output automatically.</small></p>"+csrfField()+"<button>Save LED style</button></form></section>";
    h+="<section><h2>Preview saved style</h2><p>Four seconds, only when the connected printer is idle/finished and no warning/OTA is active. Printing preview uses 65%.</p><form method='post' action='/led-preview'><select name='scene'>";
    for(int i=0;i<LED_SCENES;i++)h+="<option value='"+String(i)+"'>"+LED_SCENE_NAMES[i]+"</option>";
    h+="</select> "+csrfField()+"<button>Preview</button></form></section></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/led",HTTP_POST,[](){
    if(!v68Post())return;LedStyle v=defaultLedStyle;int interval,ma;
    if(!v68Number("interval",100,1000,interval)||!v68Number("ma",100,600,ma)){webServer.send(400,"text/plain","Invalid range");return;}
    v.interval=interval;v.currentMa=ma;v.reverse=webServer.arg("reverse")=="1";
    for(int i=0;i<LED_SCENES;i++){int effect;
      if(!parseRgb(webServer.arg("c"+String(i)),v.colors[i])||!v68Number("e"+String(i),0,LED_EFFECTS-1,effect)){webServer.send(400,"text/plain","Invalid LED style");return;}v.effects[i]=effect;
    }
    Preferences p;if(!p.begin(NVS_NAMESPACE,false)){webServer.send(500,"text/plain","NVS unavailable");return;}
    bool ok=p.putBytes("led_style",&v,sizeof(v))==sizeof(v);p.end();
    if(!ok){webServer.send(500,"text/plain","LED style not saved");return;}
    ledStyle=v;stripPreview=-1;redirect68("/led");
  });
  webServer.on("/led-preview",HTTP_POST,[](){
    if(!v68Post())return;int scene;
    if(!v68Number("scene",0,LED_SCENES-1,scene)){webServer.send(400,"text/plain","Invalid scene");return;}
    if(!canPreviewStrip()){webServer.send(409,"text/plain","Preview requires an enabled strip and a live idle/finished printer without warnings.");return;}
    stripPreview=scene;stripPreviewAt=millis();redirect68("/led");
  });
  webServer.on("/analytics",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Print Analytics");
    if(active88)h+="<p>Secondary printer: all-time totals are retained, daily bins are reconstructed from the latest 5 retained jobs after restart.</p>";
    h+="<p><a href='/history.csv'>Download latest 20 jobs CSV</a> | <a href='/analytics.csv'>Download daily totals CSV</a></p><p>Observed running time only. Includes known outcomes while connected. V6.7 migration imports the latest retained 20 jobs; older daily history is unavailable.</p>";
    const char* labels[]={"Last 7 calendar days","Last 30 calendar days","All tracked jobs"};
    for(int i=0;i<3;i++){
      h+="<section><h2>"+String(labels[i])+"</h2>";
      if(i<2&&!clockReady()){h+="<p>Awaiting NTP synchronization.</p></section>";continue;}
      PeriodMetrics m=periodMetrics(i);
      h+="<p>Completed: <b>"+String(m.done)+"</b> &nbsp; Failed: <b>"+String(m.failed)+"</b> &nbsp; Stopped: <b>"+String(m.stopped)+"</b></p><p>Success rate: "+successRate(m)+" | Running: "+observedDuration(m.seconds)+" | Longest known: "+(m.longest?observedDuration(m.longest):String("--"))+"</p></section>";
    }
    if(clockReady()){
      uint32_t today=localDay((uint32_t)time(nullptr));uint32_t peak=1;
      for(int i=0;i<7;i++){uint32_t day=today-i;const DailyBin& b=daily.bins[day%DAILY_SLOTS];if(b.day==day)peak=max(peak,b.done+b.failed+b.stopped);}
      h+="<section><h2>Last 7 days</h2><table><tr><th>Date (UTC+7)</th><th>Observed jobs</th><th>Done / failed / stopped</th></tr>";
      for(int i=6;i>=0;i--){
        uint32_t day=today-i;const DailyBin& b=daily.bins[day%DAILY_SLOTS];bool known=b.day==day;
        uint32_t total=known?b.done+b.failed+b.stopped:0;
        h+="<tr><td>"+timeText((time_t)day*86400-7*3600,"%d/%m")+"</td><td><progress value='"+String(total)+"' max='"+String(peak)+"'></progress></td><td>"+(known?String(b.done)+" / "+String(b.failed)+" / "+String(b.stopped):String("0 / 0 / 0"))+"</td></tr>";
      }h+="</table></section>";
    }
    h+="</body></html>";webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/analytics.csv",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();
    String csv="local_date_utc7,completed,failed,stopped,observed_seconds,longest_known_seconds\r\n";
    if(clockReady()){
      uint32_t today=localDay((uint32_t)time(nullptr));
      for(int i=29;i>=0;i--){uint32_t day=today-i;const DailyBin& b=daily.bins[day%DAILY_SLOTS];if(b.day!=day)continue;
        csv+=timeText((time_t)day*86400-7*3600,"%Y-%m-%d")+","+String(b.done)+","+String(b.failed)+","+String(b.stopped)+","+String(b.seconds)+","+String(b.longest)+"\r\n";}
    }
    webServer.sendHeader("Content-Disposition","attachment; filename=analytics.csv");webServer.send(200,"text/csv; charset=utf-8",csv);
  });
  webServer.on("/diagnostics",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Diagnostics");
    h+="<section><p>Reset reason: "+String(resetReasonText())+"</p><p>Internal free / min: "+String(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024)+" / "+String(minInternal/1024)+" KB</p>";
    h+="<p>Largest internal block / min: "+String(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024)+" / "+String(minContiguous/1024)+" KB</p><p>PSRAM free / min: "+String(ESP.getFreePsram()/1024)+" / "+String(minPsram/1024)+" KB</p>";
    h+="<p>Worst loop gap: "+String(worstLoopGap)+" ms | Worst MQTT connect: "+String(worstMqttConnect)+" ms</p><p>Wi-Fi / MQTT retries: "+String(wifiAttempts)+" / "+String(mqttAttempts)+"</p><p>WS2812 estimated current: "+String(stripEstimatedMa)+" mA</p><p>Firmware / OTA slot: "+String(ESP.getSketchSize()/1024)+" / "+String(otaSlotBytes()/1024)+" KB</p><small>Minima sampled once per second since boot, not exact hardware watermarks. Loop gap includes web requests, TLS and OTA.</small></section></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/config-backup.json",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();JsonDocument d;d["schema"]=1;d["kind"]="bambu-monitor-config";
    JsonObject u=d["display"].to<JsonObject>();u["name"]=printerName;u["theme"]=uiTheme;u["autoTheme"]=autoTheme;u["clockStyle"]=clockStyle;u["brightness"]=brightnessPct;u["dim"]=autoDimMinutes;u["night"]=nightMode;u["nightAuto"]=nightAuto;u["nightStart"]=nightStart;u["nightEnd"]=nightEnd;u["saver"]=saverMinutes;u["cycle"]=autoCycle;u["rgb"]=false; // legacy field, ignored
    JsonObject a=d["automation"].to<JsonObject>();a["strip"]=stripEnabled;a["count"]=stripCount;a["brightness"]=stripBrightness;a["env"]=envEnabled;a["tmin"]=envTMin;a["tmax"]=envTMax;a["hmin"]=envHMin;a["hmax"]=envHMax;a["quiet"]=quietEnabled;a["qstart"]=quietStart;a["qend"]=quietEnd;
    exportPersonalJson(d["personal"].to<JsonObject>(),personal);
    exportPerf75(d["performance75"].to<JsonObject>(),perf75);
    exportCompanion83(d["companion83"].to<JsonObject>(),companion83);
    exportAutoJson86(d["advanced86"].to<JsonObject>(),auto86);
    exportLedJson(d["ledStyle"].to<JsonObject>());d["telegramThumbnail"]=telegramPhoto;JsonObject nt=d["notificationOptions"].to<JsonObject>();nt["milestones"]=tgMilestones;nt["recovery"]=tgRecovery;nt["resume"]=tgResume;
    String json;serializeJsonPretty(d,json);webServer.sendHeader("Content-Disposition","attachment; filename=printdeck-config-v86.json");webServer.send(200,"application/json",json);
  });
  webServer.on("/config-restore",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h=v68Page("Restore monitor configuration");
    h+="<p>Imports display, printer display name, automation, advanced rules, LED style, personalization, performance profile, Companion favorites and completion LED duration, Telegram thumbnail preference and notification options. No network/printer credentials, connection policy, Telegram token/chat/CA, history or Telegram enable setting. External strip is disabled on restore until you enable it manually.</p><section><form method='post' onsubmit=\"return confirm('Restore saved preferences?')\"><label>Choose backup file <input type='file' accept='.json,application/json' id='backup83'></label><p id='file83Status' role='status'></p><textarea id='backup83Text' name='backup' maxlength='5120' required></textarea>"+csrfField()+"<button>Restore configuration</button></form></section><script>document.getElementById('backup83').addEventListener('change',async function(){const f=this.files[0],s=document.getElementById('file83Status'),t=document.getElementById('backup83Text');if(!f)return;if(f.size>5120){s.textContent='File too large';return;}try{const v=await f.text();JSON.parse(v);t.value=v;s.textContent='Loaded locally; review and submit to restore.'}catch(e){s.textContent='Invalid JSON file'}});</script></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/config-restore",HTTP_POST,[](){
    if(!v68Post())return;String raw=webServer.arg("backup");JsonDocument d;LedStyle style{};
    if(raw.length()>5120||deserializeJson(d,raw)||!d["schema"].is<int>()||d["schema"].as<int>()!=1||d["kind"].as<String>()!="bambu-monitor-config"||!d["telegramThumbnail"].is<bool>()){
      webServer.send(400,"text/plain","Invalid backup");return;
    }
    JsonObjectConst u=d["display"].as<JsonObjectConst>(),a=d["automation"].as<JsonObjectConst>();
    String name=u["name"].as<String>();
    bool valid=u["name"].is<const char*>()&&validName(name)&&cfgInt(u,"theme",0,THEME_COUNT-1)&&cfgInt(u,"clockStyle",0,3)&&cfgInt(u,"brightness",10,100)&&u["brightness"].as<int>()%10==0&&cfgInt(u,"dim",0,10)&&validDim(u["dim"].as<int>())&&cfgInt(u,"saver",0,10)&&validDim(u["saver"].as<int>())&&cfgInt(u,"nightStart",0,23)&&cfgInt(u,"nightEnd",0,23);
    for(const char* key:{"night","nightAuto","cycle"})valid=valid&&u[key].is<bool>();
    for(const char* key:{"strip","env","quiet"})valid=valid&&a[key].is<bool>();
    valid=valid&&cfgInt(a,"count",4,STRIP_MAX)&&cfgInt(a,"brightness",5,50)&&cfgInt(a,"tmin",0,60)&&cfgInt(a,"tmax",0,60)&&a["tmin"].as<int>()+2<=a["tmax"].as<int>()&&cfgInt(a,"hmin",0,100)&&cfgInt(a,"hmax",0,100)&&a["hmin"].as<int>()+4<=a["hmax"].as<int>()&&cfgInt(a,"qstart",0,23)&&cfgInt(a,"qend",0,23)&&readLedJson(d["ledStyle"].as<JsonObjectConst>(),style);
    bool hasPersonal=d.containsKey("personal");PersonalStyle restored=personal;
    if(hasPersonal)valid=valid&&readPersonalJson(d["personal"].as<JsonObjectConst>(),restored);
    bool hasNotice=d.containsKey("notificationOptions");
    JsonObjectConst nt=d["notificationOptions"].as<JsonObjectConst>();
    if(hasNotice)valid=valid&&nt["milestones"].is<bool>()&&nt["recovery"].is<bool>()&&nt["resume"].is<bool>();
    bool hasPerf=d.containsKey("performance75");Perf75 restoredPerf=perf75;
    if(hasPerf)valid=valid&&parsePerf75(d["performance75"].as<JsonObjectConst>(),restoredPerf);
    bool hasCompanion=d.containsKey("companion83");Companion83 restoredCompanion=companion83;
    if(hasCompanion)valid=valid&&parseCompanion83(d["companion83"].as<JsonObjectConst>(),restoredCompanion);
    bool hasAuto=d.containsKey("advanced86");Auto86 restoredAuto=auto86;
    if(hasAuto)valid=valid&&parseAutoJson86(d["advanced86"].as<JsonObjectConst>(),restoredAuto);
    if(!valid){webServer.send(400,"text/plain","Invalid backup values; nothing written");return;}
    Preferences p;if(!p.begin(NVS_NAMESPACE,false)){webServer.send(500,"text/plain","NVS unavailable");return;}
    bool ok=p.putBool("strip_on",false)&&(active88||p.putString("printer_name",name)>0)&&p.putUChar("ui_theme65",u["theme"].as<int>())&&p.putBool("ui_autotheme",u["autoTheme"].is<bool>()&&u["autoTheme"].as<bool>())&&p.putUChar("ui_clock",u["clockStyle"].as<int>())&&p.putUChar("ui_bright",u["brightness"].as<int>())&&p.putUChar("ui_dim",u["dim"].as<int>())&&p.putBool("ui_night",u["night"].as<bool>())&&p.putBool("ui_nauto",u["nightAuto"].as<bool>())&&p.putUChar("ui_nstart",u["nightStart"].as<int>())&&p.putUChar("ui_nend",u["nightEnd"].as<int>())&&p.putUChar("ui_saver",u["saver"].as<int>())&&p.putBool("ui_cycle",u["cycle"].as<bool>())&&p.putUChar("strip_n",a["count"].as<int>())&&p.putUChar("strip_pct",a["brightness"].as<int>())&&p.putBool("env_on",a["env"].as<bool>())&&p.putInt("env_tmin",a["tmin"].as<int>())&&p.putInt("env_tmax",a["tmax"].as<int>())&&p.putInt("env_hmin",a["hmin"].as<int>())&&p.putInt("env_hmax",a["hmax"].as<int>())&&p.putBool("quiet_on",a["quiet"].as<bool>())&&p.putUChar("quiet_start",a["qstart"].as<int>())&&p.putUChar("quiet_end",a["qend"].as<int>())&&p.putBytes("led_style",&style,sizeof(style))==sizeof(style)&&p.putBool("tg_photo",d["telegramThumbnail"].as<bool>());
    if(ok&&hasPersonal)ok=p.putBytes("personal72",&restored,sizeof(restored))==sizeof(restored);
    if(ok&&hasPerf)ok=p.putBytes("perf75",&restoredPerf,sizeof(restoredPerf))==sizeof(restoredPerf);
    if(ok&&hasCompanion)ok=p.putBytes("companion83",&restoredCompanion,sizeof(restoredCompanion))==sizeof(restoredCompanion);
    if(ok&&hasNotice)ok=p.putBool("tg_step69",nt["milestones"].as<bool>())&&p.putBool("tg_recover69",nt["recovery"].as<bool>())&&p.putBool("tg_resume69",nt["resume"].as<bool>());
    if(ok&&hasAuto)ok=p.putBytes("auto86",&restoredAuto,sizeof(restoredAuto))==sizeof(restoredAuto);
    p.end();idleTracked86=false;envLastNotice86=millis();if(ok&&hasPerf)perf75=restoredPerf;loadCompanion83();uiSavePending=false;loadUiSettings();loadAutomationSettings();loadLedStyle();loadNoticeOptions();stripPreview=-1;
    // Reload just these two preferences; leave worker credentials and queue untouched.
    Preferences read;if(read.begin(NVS_NAMESPACE,true)){if(!active88)read.getString("printer_name","Bambu Lab A1").toCharArray(printerName,sizeof(printerName));telegramPhoto=read.getBool("tg_photo",true);read.end();}
    envAlarm=envCandidate=0;envCandidateAt=envLastNotice86=millis();touchUi();uiDirty=true;
    if(!ok){webServer.send(500,"text/plain","Partial NVS write; inspect settings before using the device.");return;}
    webServer.send(200,"text/html; charset=utf-8","<p>Restored. External strip is disabled; enable it in <a href='/automation'>Automation</a> if correct.</p><a href='/#settings'>Back</a>");
  });
}

