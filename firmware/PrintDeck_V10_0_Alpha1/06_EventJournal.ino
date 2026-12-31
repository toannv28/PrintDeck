// ---- V6.9 bounded persistent event journal ----
constexpr uint32_t EVENT_MAGIC=0x69394531;
constexpr uint8_t EVENT_MAX=32;
struct EventRecord { uint32_t epoch,uptime; uint8_t type; int8_t progress; char detail[48]; };
struct EventJournal {uint32_t magic,serialHash;uint8_t head,count;EventRecord items[EVENT_MAX];};
EventJournal events{};
bool eventDirty=false;
uint32_t eventLastWrite=0,eventFirstDirty=0,eventSaveErrors=0;
const char* eventName(uint8_t type){
  static const char* names[]={"Monitor restarted","Printer online","Printer offline","Printer state","Printer warning","Warning cleared","Room out of range","Room back in range","Command sent","Command confirmed","Command unconfirmed","Command send failed","Print milestone"};
  return type<EV_COUNT?names[type]:"Unknown";
}
void recordEvent(EventType type,const char* detail,int progress){
  if(type>=EV_COUNT)return;
  EventRecord& e=events.items[events.head];memset(&e,0,sizeof(e));
  e.type=type;e.progress=progress>=0&&progress<=100?progress:-1;
  e.epoch=clockReady()?(uint32_t)time(nullptr):0;e.uptime=millis()/1000;
  if(detail){
    size_t n=strnlen(detail,sizeof(e.detail)-1);
    // If the byte limit cuts a UTF-8 character, omit that last partial character.
    while(n&&((uint8_t)detail[n]&0xc0)==0x80)n--;
    for(size_t i=0;i<n;i++){unsigned char c=detail[i];e.detail[i]=(c<32||c==127)?' ':c;}
  }
  events.head=(events.head+1)%EVENT_MAX;if(events.count<EVENT_MAX)events.count++;
  if(!eventDirty)eventFirstDirty=millis();eventDirty=true;uiDirty=true;
}
const EventRecord& eventAt(uint8_t index);
const EventRecord& eventAt(uint8_t index){return events.items[(events.head+EVENT_MAX-1-index)%EVENT_MAX];}
void loadEventLog(){
  if(active88){events=EventJournal{};events.magic=EVENT_MAGIC;events.serialHash=hashSerial();recordEvent(EV_BOOT,resetReasonText(),-1);return;}
  Preferences p;EventJournal saved{};
  if(p.begin(NVS_NAMESPACE,true)){if(p.getBytesLength("events69")==sizeof(saved))p.getBytes("events69",&saved,sizeof(saved));p.end();}
  bool valid=saved.magic==EVENT_MAGIC&&saved.serialHash==hashSerial()&&saved.head<EVENT_MAX&&saved.count<=EVENT_MAX;
  if(valid){for(int i=0;i<saved.count;i++){const EventRecord& e=saved.items[(saved.head+EVENT_MAX-1-i)%EVENT_MAX];if(e.type>=EV_COUNT||e.detail[sizeof(e.detail)-1]!=0||e.progress< -1||e.progress>100){valid=false;break;}}}
  if(valid)events=saved;else {events=EventJournal{};events.magic=EVENT_MAGIC;events.serialHash=hashSerial();}
  recordEvent(EV_BOOT,resetReasonText(),-1);
}
void serviceEventSave(){
  if(active88){eventDirty=false;return;}
  uint32_t now=millis();
  if(!eventDirty||now-eventFirstDirty<15000||now-eventLastWrite<30000||otaArmed()||otaWriting||telegramBusy||previewBusy||inFlight!=PRINT_NONE)return;
  eventLastWrite=now;Preferences p;
  bool ok=p.begin(NVS_NAMESPACE,false);
  if(ok){ok=p.putBytes("events69",&events,sizeof(events))==sizeof(events);p.end();}
  if(ok)eventDirty=false;else {eventSaveErrors++;Serial.println("Event journal NVS write failed");}
}
String eventTime(const EventRecord& r);
String eventTime(const EventRecord& r){return r.epoch?timeText(r.epoch,"%d/%m %H:%M"):String("Boot +")+String(r.uptime/60)+"m";}
void recordCommand(EventType type,PrintAction action){
  const char* name=action==SET_NOZZLE?"SET NOZZLE":action==SET_BED?"SET BED":actionLabel(action);
  recordEvent(type,name,printerOnline()?printer.progress:-1);
}
void serviceEventLog(){
  static bool live=false;static uint32_t lastWarning=0;
  static String state;
  bool online=printerOnline()&&stateSeen;
  if(online&&!live){recordEvent(EV_ONLINE,printer.state.c_str(),printer.progress);}
  else if(!online&&live)recordEvent(EV_OFFLINE,"MQTT telemetry unavailable",-1);
  if(online){
    if(live&&state!=printer.state){String detail=printer.state;if(printer.filename!="--"&&printer.filename.length())detail+=" | "+printer.filename;recordEvent(EV_STATE,detail.c_str(),printer.progress);}
    uint32_t warning=hmsSignature();
    if(warning&&warning!=lastWarning){recordEvent(EV_WARNING,"Check printer",printer.progress);captureError87();}
    if(!warning&&lastWarning&&live)recordEvent(EV_CLEARED,"HMS no longer reported",printer.progress);
    lastWarning=warning;state=printer.state;
  }
  live=online;
}
// Session metrics: only count short intervals with the same observed connection state.
struct LinkHealth {uint64_t liveMs,offlineMs,gapMs;uint32_t prev,losses;bool ready,live;};
LinkHealth linkHealth{};
void sampleLink(LinkHealth& h,uint32_t now,bool live);
void sampleLink(LinkHealth& h,uint32_t now,bool live){
  if(h.ready){
    uint32_t dt=now-h.prev;
    if(dt>15000||live!=h.live)h.gapMs+=dt;
    else if(live)h.liveMs+=dt;else h.offlineMs+=dt;
    if(h.live&&!live)h.losses++;
  }
  h.ready=true;h.prev=now;h.live=live;
}
uint32_t healthLastSample=0;
int8_t rssiSamples[60]={};uint16_t heapSamples[60]={};
uint8_t healthHead=0,healthCount=0;
void serviceReliability(){
  uint32_t now=millis();sampleLink(linkHealth,now,printerOnline()&&stateSeen);
  if(healthCount&&now-healthLastSample<60000)return;
  healthLastSample=now;
  int rssi=WiFi.status()==WL_CONNECTED?WiFi.RSSI():0;
  rssiSamples[healthHead]=rssi<0&&rssi>=-127?rssi:0;
  heapSamples[healthHead]=(uint16_t)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024);
  healthHead=(healthHead+1)%60;if(healthCount<60)healthCount++;
}
String availabilityText(){
  uint64_t total=linkHealth.liveMs+linkHealth.offlineMs;
  return total?String((float)(100.0*linkHealth.liveMs/total),1)+"%":String("--");
}
void loadNoticeOptions(){
  Preferences p;if(!p.begin(NVS_NAMESPACE,true))return;
  tgMilestones=p.getBool("tg_step69",false);tgRecovery=p.getBool("tg_recover69",false);tgResume=p.getBool("tg_resume69",false);p.end();
}
