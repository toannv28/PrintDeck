// ---- Connected Edition: authenticated local dashboard and allowlisted control ----
String htmlSafe(const String& in){String out;out.reserve(in.length()+12);for(size_t i=0;i<in.length();i++){char c=in[i];switch(c){case '&':out+="&amp;";break;case '<':out+="&lt;";break;case '>':out+="&gt;";break;case '"':out+="&quot;";break;case '\'':out+="&#39;";break;default:out+=c;}}return out;}
bool safeToken(const String& s){if(s.length()<10||s.length()>=sizeof(telegramToken))return false;int col=s.indexOf(':');if(col<1||col==(int)s.length()-1)return false;
  for(size_t i=0;i<s.length();i++){char c=s[i];if((int)i==col)continue;if((int)i<col){if(c<'0'||c>'9')return false;}else if(!isalnum((unsigned char)c)&&c!='_'&&c!='-')return false;}return true;}
bool safeChat(const String& s){if(s.length()==0||s.length()>=sizeof(telegramChat))return false;size_t i=s[0]=='-'?1:0;if(i==s.length())return false;for(;i<s.length();i++)if(s[i]<'0'||s[i]>'9')return false;return true;}
bool validName(const String& name){if(!name.length()||name.length()>32)return false;for(size_t i=0;i<name.length();i++)if((uint8_t)name[i]<32||(uint8_t)name[i]==127)return false;return true;}
String csvField(const char* name){String out="\"";if(name[0]=='='||name[0]=='+'||name[0]=='-'||name[0]=='@'||name[0]=='\t'||name[0]=='\r')out+="'";
  for(size_t i=0;name[i]&&i<64;i++){char c=name[i];if(c=='"')out+='"';out+=(c=='\n'||c=='\r')?' ':c;}out+='"';return out;}

// V8.9.1 web command protection: digest + CSRF, current slot, short-lived snapshot,
// live revalidation and the shared MQTT publisher. A changed job/session/target
// or intervening command invalidates a browser snapshot; no command retries.
bool webControlReady891(){
  return printerWrites82()&&!safeMode75&&!otaPending75&&pendingAction==NO_ACTION&&
    !otaArmed()&&!otaWriting&&controlFresh();
}
const char* webControlReason891(){
  if(!printerWrites82())return "Monitor only / select LAN printer";
  if(safeMode75)return "Safe mode";
  if(otaPending75||otaArmed()||otaWriting)return "Firmware update / verification";
  if(pendingAction!=NO_ACTION)return "Device restart pending";
  if(!controlFresh())return "Waiting for fresh printer state";
  return inFlight==PRINT_NONE?"LAN controls ready":"Waiting for printer report";
}
uint32_t webHashField891(uint32_t h,const String& value){
  for(size_t i=0;i<value.length();++i)h=(h^(uint8_t)value[i])*16777619u;
  return (h^255u)*16777619u;
}
uint32_t webContext891(){
  uint32_t h=2166136261u;
  for(uint32_t n:{(uint32_t)active88,previewGeneration,sequenceNumber,(uint32_t)inFlight,
                  (uint32_t)(printer.light+1),(uint32_t)(printer.speedLevel+1),(uint32_t)motionHomeCurrent892()})h=(h^n)*16777619u;
  h=webHashField891(h,printer.state);h=webHashField891(h,printer.filename);
  h=webHashField891(h,previewTask);h=webHashField891(h,previewSubtask);
  h=webHashField891(h,String(printer.nozzleTarget,2));h=webHashField891(h,String(printer.bedTarget,2));
  return h;
}
bool parseU32891(const String& raw,uint32_t& value){
  if(!raw.length()||raw.length()>10)return false;
  value=0;
  for(size_t i=0;i<raw.length();i++){
    char c=raw[i];if(c<'0'||c>'9')return false;
    uint32_t digit=c-'0';if(value>(UINT32_MAX-digit)/10u)return false;
    value=value*10u+digit;
  }
  return true;
}
PrintAction webAction891(const String& action){
  if(action=="pause")return PRINT_PAUSE;
  if(action=="resume")return PRINT_RESUME;
  if(action=="stop")return PRINT_STOP;
  if(action=="light-on")return LIGHT_ON;
  if(action=="light-off")return LIGHT_OFF;
  if(action=="silent")return SPEED_SILENT;
  if(action=="standard")return SPEED_STANDARD;
  if(action=="sport")return SPEED_SPORT;
  if(action=="ludicrous")return SPEED_LUDICROUS;
  if(action=="nozzle")return SET_NOZZLE;
  if(action=="bed")return SET_BED;
  return PRINT_NONE;
}
bool webTemperatureAllowed891(bool nozzle,int target){
  if(!temperatureAvailable(nozzle))return false;
  bool active=printer.state=="RUNNING"||printer.state=="PAUSE";
  float live=nozzle?printer.nozzleTarget:printer.bedTarget;
  return validTemperature(nozzle,target,active)&&fabsf(live-target)>=0.6f;
}

// Allowlisted single-step motion. Never send raw input as G-code or change endstop settings.
// The A1's existing gcode_line path is reused; no physical position or completion is inferred.
bool motionAllowed892(){
  return motionIdle892()&&motionStageIdle892()&&inFlight==PRINT_NONE&&
    millis()-lastStateReport<10000UL&&millis()-lastReport<10000UL;
}
uint32_t motionWait894(){
  return inFlight==WEB_HOME892?HOME_WAIT894:JOG_WAIT894;
}
bool motionJogSpec892(const String& action,uint32_t step,char& axis,int& signedStep){
  if(action!="x-"&&action!="x+"&&action!="y-"&&action!="y+"&&action!="z-"&&action!="z+")return false;
  axis=action[0]-'a'+'A';
  if(step!=1&&step!=5&&step!=10)return false;
  if(axis=='Z'&&step>5)return false;
  signedStep=action[1]=='-'?-(int)step:(int)step;
  return true;
}
bool publishMotion892(const String& action,uint32_t step){
  if(!motionAllowed892())return false;
  bool home=action=="home";
  char axis=0;int delta=0;
  if(!home&&(!motionHomeCurrent892()||!motionJogSpec892(action,step,axis,delta)))return false;
  char payload[220];
  unsigned long seq=(unsigned long)++sequenceNumber;
  int n;
  if(home)n=snprintf(payload,sizeof(payload),"{\"print\":{\"command\":\"gcode_line\",\"sequence_id\":\"%lu\",\"param\":\"G28\\nM400\\n\"}}",seq);
  else n=snprintf(payload,sizeof(payload),"{\"print\":{\"command\":\"gcode_line\",\"sequence_id\":\"%lu\",\"param\":\"M1002 push_ref_mode\\nG91\\nG1 %c%d F%d\\nM400\\nM1002 pop_ref_mode\\n\"}}",seq,axis,delta,axis=='Z'?300:1200);
  PrintAction kind=home?WEB_HOME892:WEB_JOG892;
  motionHomeSent894=false;
  if(n<0||n>=(int)sizeof(payload)||!mqtt.publish(requestTopic.c_str(),payload,false)){
    recordCommand(EV_COMMAND_FAILED,kind);lastControlReport891="Motion send failed - inspect printer";showFeedback(lastControlReport891);return false;
  }
  recordCommand(EV_COMMAND_SENT,kind);inFlight=kind;commandSent=millis();motionGeneration892=previewGeneration;
  commandFile=printer.filename;commandTask=previewTask;askedCommandStatus=false;
  lastControlReport891=home?"Home sent - waiting 45 s":"Jog sent - waiting 3 s";
  showFeedback(lastControlReport891);return true;
}
void sendWebControl891(){
  if(!webAuthenticated())return;
  webHeaders();
  if(!csrfToken[0]||webServer.arg("token")!=csrfToken){webServer.send(403,"text/plain","Invalid token; refresh dashboard");return;}
  if(!webControlReady891()){webServer.send(409,"text/plain",webControlReason891());return;}
  uint32_t slot=0,stamp=0,context=0;
  if(!parseU32891(webServer.arg("slot"),slot)||!parseU32891(webServer.arg("stamp"),stamp)||
     !parseU32891(webServer.arg("context"),context)){
    webServer.send(400,"text/plain","Invalid control context");return;
  }
  if(slot!=active88+1u||millis()-stamp>=15000UL||context!=webContext891()){
    webServer.send(409,"text/plain","Printer / job / data changed. Refresh and review.");return;
  }
  String rawAction=webServer.arg("action");
  if(rawAction=="home"||rawAction=="x-"||rawAction=="x+"||rawAction=="y-"||rawAction=="y+"||rawAction=="z-"||rawAction=="z+"){
    if(!motionAllowed892()){webServer.send(409,"text/plain","Motion requires idle printer and fresh telemetry");return;}
    bool home=rawAction=="home";uint32_t step=0;char axis=0;int delta=0;
    if(!home&&(!parseU32891(webServer.arg("value"),step)||!motionJogSpec892(rawAction,step,axis,delta))){
      webServer.send(400,"text/plain","Invalid jog step");return;
    }
    if(!home&&!motionHomeCurrent892()){webServer.send(409,"text/plain","Home first and wait for idle status");return;}
    if(!publishMotion892(rawAction,step)){webServer.send(503,"text/plain","Motion send failed; inspect printer");return;}
    webServer.send(202,"text/plain","Motion sent; wait and supervise printer");return;
  }
  PrintAction action=webAction891(rawAction);
  if(action==PRINT_NONE){webServer.send(400,"text/plain","Unknown action");return;}
  if(action==PRINT_STOP&&webServer.arg("confirm")!="1"){
    webServer.send(400,"text/plain","Explicit confirmation required");return;
  }
  int target=-1;
  if(isTemperatureAction(action)){
    uint32_t raw=0;
    if(!parseU32891(webServer.arg("value"),raw)||raw>(uint32_t)(action==SET_NOZZLE?NOZZLE_MAX_C:BED_MAX_C)){
      webServer.send(400,"text/plain","Invalid temperature");return;
    }
    target=(int)raw;
    if(!webTemperatureAllowed891(action==SET_NOZZLE,target)){
      webServer.send(409,"text/plain","Temperature unavailable / unchanged / outside configured range");return;
    }
  }else if(!canSend(action)){
    webServer.send(409,"text/plain","Action unavailable / state changed");return;
  }
  // No TFT editor state is changed; both interfaces share inFlight.
  if(!publishValidatedAction891(action,target)){webServer.send(503,"text/plain","MQTT send failed");return;}
  webServer.send(202,"text/plain","Sent - waiting for printer report");
}
void exportWebControl891(JsonObject c){
  bool ready=webControlReady891();
  webControlSeen891=true;webControlViewAt891=millis();
  c["ready"]=ready;c["reason"]=webControlReason891();
  c["token"]=csrfToken;c["context"]=webContext891();c["stamp"]=millis();c["slot"]=active88+1;
  c["pending"]=inFlight!=PRINT_NONE;c["result"]=lastControlReport891;
  c["pause"]=ready&&canSend(PRINT_PAUSE);c["resume"]=ready&&canSend(PRINT_RESUME);
  c["stop"]=ready&&canSend(PRINT_STOP);c["light-on"]=ready&&canSend(LIGHT_ON);c["light-off"]=ready&&canSend(LIGHT_OFF);
  c["silent"]=ready&&canSend(SPEED_SILENT);c["standard"]=ready&&canSend(SPEED_STANDARD);
  c["sport"]=ready&&canSend(SPEED_SPORT);c["ludicrous"]=ready&&canSend(SPEED_LUDICROUS);
  c["nozzle"]=ready&&temperatureAvailable(true);c["bed"]=ready&&temperatureAvailable(false);
  c["active"]=printer.state=="RUNNING"||printer.state=="PAUSE";
  c["nozzleMin"]=NOZZLE_MIN_C;c["nozzleMax"]=NOZZLE_MAX_C;c["bedMin"]=BED_MIN_C;c["bedMax"]=BED_MAX_C;
  c["home"]=ready&&motionAllowed892();
  c["jog"]=ready&&motionAllowed892()&&motionHomeCurrent892();
  uint32_t age894=millis()-commandSent,wait894=motionWait894();
  c["motionWait"]=isMotion892(inFlight)&&age894<wait894?(wait894-age894+999)/1000:0;
  c["motionPending"]=isMotion892(inFlight);
  c["motionHomed"]=motionHomeCurrent892();
}

void sendDashboardData(){
  if(!webAuthenticated())return;webHeaders();uint32_t buildAt901=millis();JsonDocument d;bool online=printerOnline();
  d["stateFresh"]=visualStateFresh901(online,buildAt901);
  d["stateAge"]=online&&stateSeen?(int)((buildAt901-lastStateReport)/1000):-1;
  d["name"]=printerName;d["activeSlot"]=active88+1;d["selectionFault"]=selectionFault88;d["connectionPolicy"]=connectionName82();d["printerWrites"]=printerWrites82();d["online"]=online;d["state"]=online?displayState():String("OFFLINE");
  exportWebControl891(d["controls"].to<JsonObject>());
  d["rawState"]=online?printer.state:String("--");d["stage"]=online?printer.stage:-1;
  d["stageLabel"]=online&&printerPreparingVisual()&&preparingStageLabel(printer.stage)?preparingStageLabel(printer.stage):"";
  d["theme"]=activeTheme;d["themeLight"]=themeLight;d["autoTheme"]=autoTheme;d["layer"]=online?printer.layer:-1;d["totalLayer"]=online?printer.totalLayer:-1;
  d["linkStage"]=networkStage85();d["retrySeconds"]=retryRemaining85();
  d["reportAge"]=online?(int)((millis()-lastReport)/1000):-1;
  d["eta"]=online&&printer.state=="RUNNING"&&printer.remaining>=0&&clockReady()?timeText(time(nullptr)+(time_t)printer.remaining*60,"%H:%M"):String("--");
  d["file"]=online?printer.filename:String("--");d["progress"]=online?printer.progress:-1;
  d["remaining"]=online?formatTime(printer.remaining):String("--");
  d["nozzle"]=visualTemp901(true,false,online,buildAt901);d["bed"]=visualTemp901(false,false,online,buildAt901);
  d["nozzleTarget"]=visualTemp901(true,true,online,buildAt901);d["bedTarget"]=visualTemp901(false,true,online,buildAt901);d["fan"]=online?printer.partFan:-1;d["heatbreak"]=online?printer.hotendFan:-1;
  d["speed"]=online?speedName(printer.speedLevel):String("--");d["light"]=online?printer.light:-1;
  d["room"]=roomTemperature();d["humidity"]=roomRH();d["preview"]=previewReady();d["generation"]=previewGeneration;
  d["done"]=stats.done;d["failed"]=stats.failed;d["stopped"]=stats.stopped;d["seconds"]=stats.seconds;d["freeHeap"]=ESP.getFreeHeap();d["psram"]=ESP.getFreePsram();
  d["hms"]=hmsActive();d["uptime"]=uptime80Ms/1000;d["rssi"]=WiFi.status()==WL_CONNECTED?WiFi.RSSI():0;
  d["stripEnabled"]=stripEnabled;d["stripReady"]=stripReady;d["stripCurrent"]=stripEstimatedMa;
  d["stripFailures"]=stripFramesFailed;d["stripRule"]=stripRule86;d["keepAwakeActive"]=keepAwake86();d["envAlarm"]=envAlarm;d["envPending"]=envCandidate;d["envEnabled"]=envEnabled;d["envSensorValid"]=sensorValid;
  d["saverActive"]=saverActive;d["saverWakeCount"]=saverWakeCount89;d["uiSaveErrors"]=uiSaveErrors89;
  d["profile"]=perfName75();d["safeMode"]=safeMode75;d["fleetGate"]=fleetGate75();
  uint32_t ram75=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),block75=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
  d["internalHeap"]=ram75;d["largestBlock"]=block75;d["fragmentation"]=ram75?100UL-(100UL*block75/ram75):0;
  d["minHeap"]=minInternal;d["renderMs"]=worstRender75;d["mqttErrors"]=mqttErrors75;d["bootCheck"]=otaCheck75;
  d["pollMs"]=safeMode75?6000:(perf75.mode==2?6000:online&&(isPreviewJob(printer.state)||printer.state=="PREPARING")?2500:5000);
  exportFleet75(d["fleet"].to<JsonArray>());
  JsonArray slots=d["filament"].to<JsonArray>();int layout=filamentLayout(online,amsPresent,externalTray.known,activeTray);
  d["filamentLayout"]=layout;
  if(layout>=0)for(int i=0;i<(layout==1?4:1);i++){
    const TrayView& t=layout==1?trays[i]:externalTray;
    bool empty=layout==1&&t.present==0,loaded=activeTray==(layout==1?i:254)&&!empty;
    const char* status=layout==1?(loaded?"LOADED":empty?"EMPTY":t.present==1?"AVAILABLE":"UNKNOWN"):
      (loaded?"LOADED":activeTray==255?"UNLOADED":activeTray>=0&&activeTray<4?"NOT ACTIVE":"UNKNOWN");
    JsonObject o=slots.add<JsonObject>();o["slot"]=layout==1?String("A")+String(i+1):String("External");
    o["material"]=empty?String(""):t.kind;o["loaded"]=loaded;o["status"]=status;
    o["present"]=layout==1?t.present:-1;
    if(t.hasColor&&!empty){char b[8];snprintf(b,sizeof(b),"#%06lX",(unsigned long)(t.rgb&0xffffffUL));o["color"]=b;}
  }
  JsonArray hist=d["history"].to<JsonArray>();
  for(int i=0;i<stats.count;i++){const PrintRecord& r=stats.history[(stats.head+PRINT_HISTORY_MAX-1-i)%PRINT_HISTORY_MAX];
    JsonObject o=hist.add<JsonObject>();o["name"]=r.name;o["seconds"]=r.seconds;o["result"]=outcomeName(r.outcome);o["ended"]=r.ended;}
  JsonArray ns=d["nozzleHistory"].to<JsonArray>(),bs=d["bedHistory"].to<JsonArray>();
  for(int i=0;i<machineSeriesCount;i++){int at=(machineSeriesHead+60-machineSeriesCount+i)%60;ns.add(nozzleSeries[at]);bs.add(bedSeries[at]);}
  d["firmware"]="10.0.0-alpha.1";d["dashboardOk"]=dashboardOk90;d["dashboardErrors"]=dashboardError90;
  d["dashboardPeakBytes"]=dashboardPeak90;d["dashboardBuildMaxMs"]=dashboardBuildMax901;
  if(d.overflowed()){
    ++dashboardError90;d.clear();webServer.send(503,"text/plain","Dashboard memory busy");return;
  }
  size_t expected=measureJson(d);
  String body;
  if(!expected||!body.reserve(expected)||serializeJson(d,body)!=expected||body.length()!=expected){
    ++dashboardError90;d.clear();webServer.send(503,"text/plain","Dashboard serialization failed");return;
  }
  d.clear(); // release document allocations before sending a potentially slow HTTP response
  dashboardPeak90=max(dashboardPeak90,(uint32_t)expected);dashboardBuildMax901=max(dashboardBuildMax901,(uint32_t)(millis()-buildAt901));++dashboardOk90;
  webServer.send(200,"application/json",body);
}
void sendPreviewWeb(){
  if(!webAuthenticated())return;webHeaders();
  if(!previewReady()||telegramBusy||previewBusy||!psramFound()){webServer.send(404,"text/plain","No preview");return;}
  uint8_t* png=(uint8_t*)heap_caps_malloc(TG_PNG,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if(!png){webServer.send(503,"text/plain","Memory busy");return;}
  size_t n=encodeNoticePng(png,previewPixels);
  webServer.setContentLength(n);webServer.send(200,"image/png","");
  webServer.sendContent((const char*)png,n);free(png);
}
void exportPersonalJson(JsonObject o,const PersonalStyle& p){
  o["version"]=1;JsonArray colors=o["colors"].to<JsonArray>();for(uint32_t c:p.colors)colors.add(c);
  o["bubbleA"]=p.bubbleA;o["bubbleB"]=p.bubbleB;o["effect"]=p.effect;o["count"]=p.count;
  o["speed"]=p.speed;o["strength"]=p.strength;o["customBubbles"]=p.customBubbles!=0;
  o["showFlags"]=p.showFlags;o["bootStyle"]=p.bootStyle;o["brand"]=p.brand;
}
bool readPersonalJson(JsonObjectConst o,PersonalStyle& v){
  if(!o["version"].is<int>()||o["version"].as<int>()!=1||!o["colors"].is<JsonArrayConst>()||
    !o["bubbleA"].is<uint32_t>()||!o["bubbleB"].is<uint32_t>()||!o["customBubbles"].is<bool>()||!o["brand"].is<const char*>())return false;
  const char* keys[]={"effect","count","speed","strength","showFlags","bootStyle"};
  const int lo[]={0,4,1,25,0,0},hi[]={SAVER_EFFECT_COUNT-1,14,3,100,15,2};
  for(int i=0;i<6;i++)if(!o[keys[i]].is<int>()||o[keys[i]].as<int>()<lo[i]||o[keys[i]].as<int>()>hi[i])return false;
  JsonArrayConst a=o["colors"].as<JsonArrayConst>();if(a.size()!=5)return false;
  v=defaultPersonal;
  for(int i=0;i<5;i++){if(!a[i].is<uint32_t>())return false;v.colors[i]=a[i].as<uint32_t>();}
  v.bubbleA=o["bubbleA"].as<uint32_t>();v.bubbleB=o["bubbleB"].as<uint32_t>();
  v.effect=o["effect"].as<int>();v.count=o["count"].as<int>();v.speed=o["speed"].as<int>();v.strength=o["strength"].as<int>();
  v.customBubbles=o["customBubbles"].as<bool>();v.showFlags=o["showFlags"].as<int>();v.bootStyle=o["bootStyle"].as<int>();
  String brand=o["brand"].as<String>();if(!brand.length()||brand.length()>24)return false;
  brand.toCharArray(v.brand,sizeof(v.brand));return validPersonal(v);
}
#include "src/assets/WebIcons.h"
void setupConnectedRoutes(){
  // Public static assets, no printer data or credentials. Dashboard remains authenticated.
  webServer.on("/printdeck-180.png",HTTP_GET,[](){webServer.sendHeader("Cache-Control","public, max-age=86400");webServer.send_P(200,"image/png",(PGM_P)icon894_180,sizeof(icon894_180));});
  webServer.on("/printdeck-192.png",HTTP_GET,[](){webServer.sendHeader("Cache-Control","public, max-age=86400");webServer.send_P(200,"image/png",(PGM_P)icon894_192,sizeof(icon894_192));});
  webServer.on("/printdeck-512.png",HTTP_GET,[](){webServer.sendHeader("Cache-Control","public, max-age=86400");webServer.send_P(200,"image/png",(PGM_P)icon894_512,sizeof(icon894_512));});
  webServer.on("/favicon.ico",HTTP_GET,[](){webServer.sendHeader("Cache-Control","public, max-age=86400");webServer.send_P(200,"image/png",(PGM_P)icon894_192,sizeof(icon894_192));});
  webServer.on("/printdeck.webmanifest",HTTP_GET,[](){webServer.sendHeader("Cache-Control","public, max-age=86400");webServer.send_P(200,"application/manifest+json",manifest894);});

  webServer.on("/data",HTTP_GET,sendDashboardData);
  webServer.on("/printer-command",HTTP_POST,sendWebControl891);
  webServer.on("/display-backup.json",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();JsonDocument d;
    d["schema"]=2;d["clockStyle"]=clockStyle;d["name"]=printerName;d["theme"]=uiTheme;d["autoTheme"]=autoTheme;d["brightness"]=brightnessPct;d["dim"]=autoDimMinutes;d["night"]=nightMode;d["nightAuto"]=nightAuto;
    d["nightStart"]=nightStart;d["nightEnd"]=nightEnd;d["saver"]=saverMinutes;d["cycle"]=autoCycle;d["rgb"]=false; // legacy field, ignored by current firmware
    exportPersonalJson(d["personal"].to<JsonObject>(),personal);
    String b;serializeJsonPretty(d,b);webServer.sendHeader("Content-Disposition","attachment; filename=display-backup.json");webServer.send(200,"application/json",b);
  });
  webServer.on("/display-restore",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String h="<html><meta name='viewport' content='width=device-width,initial-scale=1'><body><h2>Restore display settings</h2><p>Paste display-backup.json. No credentials included.</p><form method='post'><textarea name='backup' maxlength='2048' rows='14' cols='32' required></textarea><input type='hidden' name='token' value='"+String(csrfToken)+"'><br><button>Restore</button></form><a href='/#settings'>Back</a></body></html>";webServer.send(200,"text/html",h);
  });
  webServer.on("/display-restore",HTTP_POST,[](){
    if(!webAuthenticated())return;webHeaders();if(webServer.arg("token")!=csrfToken){webServer.send(403,"text/plain","Invalid token");return;}
    String raw=webServer.arg("backup");JsonDocument d;
    if(raw.length()>2048||deserializeJson(d,raw)||(d["schema"].as<int>()!=1&&d["schema"].as<int>()!=2)||!d["name"].is<const char*>()||
      !d["theme"].is<int>()||!d["brightness"].is<int>()||!d["dim"].is<int>()||!d["nightStart"].is<int>()||!d["nightEnd"].is<int>()||!d["saver"].is<int>()||
      !d["night"].is<bool>()||!d["nightAuto"].is<bool>()||!d["cycle"].is<bool>()){webServer.send(400,"text/plain","Invalid backup");return;}
    String name=d["name"].as<String>();int theme=d["theme"],bright=d["brightness"],dim=d["dim"],start=d["nightStart"],end=d["nightEnd"],saver=d["saver"];
    int style=d["schema"].as<int>()==1?0:(d["clockStyle"].is<int>()?d["clockStyle"].as<int>():-1);
    if(!validName(name)||style<0||style>3||theme<0||theme>=(d["schema"].as<int>()==1?4:THEME_COUNT)||bright<10||bright>100||bright%10||dim<0||dim>10||!validDim(dim)||start<0||start>23||end<0||end>23||saver<0||saver>10||!validDim(saver)){webServer.send(400,"text/plain","Invalid display values");return;}
    bool hasPersonal=d.containsKey("personal");PersonalStyle restored=personal;
    if(hasPersonal&&!readPersonalJson(d["personal"].as<JsonObjectConst>(),restored)){webServer.send(400,"text/plain","Invalid personalization");return;}
    Preferences p;if(!p.begin(NVS_NAMESPACE,false)){webServer.send(500,"text/plain","NVS unavailable");return;}
    bool ok=active88||p.putString("printer_name",name)>0;
    if(ok&&hasPersonal)ok=p.putBytes("personal72",&restored,sizeof(restored))==sizeof(restored);p.end();if(!ok){webServer.send(500,"text/plain","Display preferences save failed; reload settings");return;}
    if(hasPersonal)personal=restored;
    const int legacyThemes[]={0,3,1,2};if(d["schema"].as<int>()==1)theme=legacyThemes[theme];
    if(!active88)name.toCharArray(printerName,sizeof(printerName));autoTheme=d["autoTheme"].is<bool>()&&d["autoTheme"].as<bool>();uiTheme=theme;clockStyle=style;brightnessPct=bright;autoDimMinutes=dim;nightStart=start;nightEnd=end;saverMinutes=saver;
    nightMode=d["night"].as<bool>();nightAuto=d["nightAuto"].as<bool>();autoCycle=d["cycle"].as<bool>();
    applyTheme();markUiEdited();touchUi();webServer.sendHeader("Location","/ui",true);webServer.send(303,"text/plain","Restored");
  });

  webServer.on("/preview.png",HTTP_GET,sendPreviewWeb);
  webServer.on("/history.csv",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();String csv="name,result,observed_seconds,finished_epoch\r\n";
    for(int i=0;i<stats.count;i++){const PrintRecord& r=stats.history[(stats.head+PRINT_HISTORY_MAX-1-i)%PRINT_HISTORY_MAX];csv+=csvField(r.name)+","+outcomeName(r.outcome)+","+String(r.seconds)+","+String(r.ended)+"\r\n";}
    webServer.sendHeader("Content-Disposition","attachment; filename=print-history.csv");webServer.send(200,"text/csv; charset=utf-8",csv);
  });
  auto serveDashboard=[](){
    if(!webAuthenticated())return;webHeaders();
#include "src/web/generated/dashboard.h"
    webServer.send_P(200,"text/html; charset=utf-8",DASHBOARD_HTML);
  };
  webServer.on("/",HTTP_GET,serveDashboard);
  webServer.on("/dashboard",HTTP_GET,serveDashboard);
  webServer.on("/connected",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();
    String h=R"HTML(<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1"><title>Connected settings</title><style>body{max-width:550px;margin:24px auto;padding:16px;background:#101822;color:#e4f4f5;font:16px system-ui}input,textarea,button{box-sizing:border-box;padding:10px;margin:8px 0;width:100%}input[type=checkbox]{width:auto}a{color:#54ddbe}label{display:block}button{background:#54ddbe;border:0;border-radius:8px}</style></head><body><a href="/#settings">Back</a><h1>Printer and Telegram</h1><form method="post"><label>Printer display name</label>)HTML";
    h+="<input name='name' maxlength='32' required value='"+htmlSafe(printerName)+"'><label><input type='checkbox' name='enabled' value='1' "+String(telegramEnabled?"checked":"")+"> Telegram notifications</label>";
    h+="<label>Bot token (leave blank to keep)</label><input name='bot' type='password' maxlength='127' autocomplete='new-password'><label>Chat ID</label><input name='chat' maxlength='31' value='"+htmlSafe(telegramChat)+"'>";
    h+="<label><input type='checkbox' name='photo' value='1' "+String(telegramPhoto?"checked":"")+"> Include model thumbnail (not camera)</label>";
    h+="<label>Custom trusted root CA PEM (blank keeps current)</label><textarea name='ca' maxlength='4096' rows='5'></textarea><label><input type='checkbox' name='default_ca' value='1'> Use built-in trust roots</label>";
    h+="<input name='token' type='hidden' value='"+String(csrfToken)+"'><button>Save</button></form><p>Last: "+htmlSafe(telegramLast)+"</p>";
    h+="<form method='post' action='/telegram-test'><input name='token' type='hidden' value='"+String(csrfToken)+"'><button>Send test notification</button></form><p>Internet and NTP are required. Use controls only on a trusted local network; Hybrid remains monitor-only.</p></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/connected",HTTP_POST,[](){
    if(!webAuthenticated())return;webHeaders();
    if(webServer.arg("token")!=csrfToken){webServer.send(403,"text/plain","Invalid token");return;}
    if(telegramBusy){webServer.send(409,"text/plain","Telegram busy; try again");return;}
    String name=webServer.arg("name"),bot=webServer.arg("bot"),chat=webServer.arg("chat"),ca=webServer.arg("ca");name.trim();bot.trim();chat.trim();ca.trim();
    bool enabled=webServer.arg("enabled")=="1",photo=webServer.arg("photo")=="1";
    if(!bot.length())bot=telegramToken;
    if(active88&&name!=printerName){webServer.send(400,"text/plain","Change secondary name from Fleet while printer 1 is selected");return;}
    if(!validName(name)||(bot.length()&&!safeToken(bot))||(chat.length()&&!safeChat(chat))||(enabled&&(!safeToken(bot)||!safeChat(chat)))||ca.length()>4096||
      (ca.length()&&(!ca.startsWith("-----BEGIN CERTIFICATE-----")||ca.indexOf("-----END CERTIFICATE-----")<0))){
      webServer.send(400,"text/plain","Invalid name / Telegram fields / CA");return;}
    if(webServer.arg("default_ca")=="1")ca="";else if(!ca.length())ca=telegramCA;
    Preferences p;bool ok=p.begin(NVS_NAMESPACE,false);
    if(ok){
      if(!active88)p.putString("printer_name",name);p.putString("tg_token",bot);p.putString("tg_chat",chat);p.putString("tg_ca",ca);
      p.putBool("tg_enabled",enabled);p.putBool("tg_photo",photo);
      ok=(active88||p.getString("printer_name","")==name)&&p.getString("tg_token","")==bot&&p.getString("tg_chat","")==chat&&p.getString("tg_ca","")==ca&&p.getBool("tg_enabled",!enabled)==enabled&&p.getBool("tg_photo",!photo)==photo;p.end();
    }
    if(!ok){webServer.send(500,"text/plain","NVS save failed");return;}
    // Drop events from prior credentials - never send queued history to a changed destination.
    if(noticeQueue){Notice old;while(xQueueReceive(noticeQueue,&old,0)==pdTRUE){free(old.pixels);noticeDropped++;}}
    name.toCharArray(printerName,sizeof(printerName));bot.toCharArray(telegramToken,sizeof(telegramToken));chat.toCharArray(telegramChat,sizeof(telegramChat));
    telegramCA=ca;telegramEnabled=enabled;telegramPhoto=photo;uiDirty=true;
    webServer.sendHeader("Location","/connected",true);webServer.send(303,"text/plain","Saved");
  });
  webServer.on("/telegram-test",HTTP_POST,[](){
    if(!webAuthenticated())return;webHeaders();if(webServer.arg("token")!=csrfToken){webServer.send(403,"text/plain","Invalid token");return;}
    if(!telegramEnabled||!telegramToken[0]||!telegramChat[0]){webServer.send(400,"text/plain","Enable Telegram first");return;}
    if(!queueNotice("Test notification",false)){webServer.send(503,"text/plain","Queue unavailable / full");return;}webServer.sendHeader("Location","/connected",true);webServer.send(303,"text/plain","Queued");
  });
}

void setupAutomationRoutes(){
  webServer.on("/automation",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();
    String h=R"HTML(<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1"><title>Automation</title><style>body{max-width:520px;margin:25px auto;padding:16px;background:#101822;color:#eef4f3;font:16px system-ui}input,button{box-sizing:border-box;padding:10px;margin:8px 0;width:100%}input[type=checkbox]{width:auto}a{color:#34d6ad}fieldset{border:1px solid #38515a;border-radius:8px;margin:16px 0}button{background:#34d6ad;border:0;border-radius:8px}</style></head><body><a href="/#settings">Back</a><h1>Smart Automation</h1><form method="post"><fieldset><legend>External WS2812B</legend>)HTML";
    h+="<label><input type='checkbox' name='strip' value='1' "+String(stripEnabled?"checked":"")+"> Enable external strip</label><p>Data GPIO "+String(EXTERNAL_WS2812_PIN)+"; level shifter required. Onboard RGB unused.</p><p>Driver: "+String(stripReady?"Ready":stripEnabled?"Waiting / unavailable":"Disabled")+"</p>";
    h+="<label>LED count (4-"+String(STRIP_MAX)+")</label><input type='number' name='count' min='4' max='"+String(STRIP_MAX)+"' value='"+String(stripCount)+"' required><p>Set the actual physical pixel count. Use a suitable external 5 V supply for longer strips, with shared ground. Do not power a long strip through the ESP32 board.</p>";
    h+="<label>Brightness (5-50%)</label><input type='number' name='led_bright' min='5' max='50' value='"+String(stripBrightness)+"' required></fieldset>";
    h+="<fieldset><legend>Room alerts</legend><label><input type='checkbox' name='env' value='1' "+String(envEnabled?"checked":"")+"> Enable SHT41 range alerts</label>";
    h+="<label>Minimum temperature C</label><input name='tmin' type='number' min='0' max='60' value='"+String(envTMin)+"' required><label>Maximum temperature C</label><input name='tmax' type='number' min='0' max='60' value='"+String(envTMax)+"' required>";
    h+="<label>Minimum humidity %</label><input name='hmin' type='number' min='0' max='100' value='"+String(envHMin)+"' required><label>Maximum humidity %</label><input name='hmax' type='number' min='0' max='100' value='"+String(envHMax)+"' required><p>Minimum gap: 2 C / 4% RH. Set the confirmation and optional reminder interval below. Telegram must be enabled.</p></fieldset>";
    h+="<fieldset><legend>Telegram quiet hours</legend><label><input type='checkbox' name='quiet' value='1' "+String(quietEnabled?"checked":"")+"> Suppress routine Telegram messages</label><label>Start hour</label><input name='qstart' type='number' min='0' max='23' value='"+String(quietStart)+"' required><label>End hour</label><input name='qend' type='number' min='0' max='23' value='"+String(quietEnd)+"' required><p>Local NTP time. Equal start/end disables quiet hours. Finish, pause, error, offline and room alerts are not suppressed. Optional milestone, recovery and resume notices are quiet-hour aware.</p></fieldset><input type='hidden' name='token' value='"+String(csrfToken)+"'><button>Save basic automation</button></form>";
    h+="<h2>Advanced automation</h2><p>Current LED rule: <b>"+String(stripRule86)+"</b> | Display: "+String(keepAwake86()?"Active-job awake":"Normal")+"</p>";
    h+="<form method='post' action='/automation-advanced'><input type='hidden' name='token' value='"+String(csrfToken)+"'><fieldset><legend>LED power &amp; schedule</legend>";
    h+="<label><input type='checkbox' name='schedule' value='1' "+String(auto86.schedule?"checked":"")+"> Enable LED quiet schedule</label>";
    h+="<label>Start <input type='time' name='start' value='"+timeField86(auto86.startMin)+"' required></label><label>End <input type='time' name='end' value='"+timeField86(auto86.endMin)+"' required></label>";
    h+="<label>Scheduled brightness cap (0-50%) <input type='number' name='cap' min='0' max='50' value='"+String(auto86.quietPct)+"' required></label><p>0 turns routine LED scenes off. Pause, warning, offline and OTA bypass these new caps. Preview bypasses them too; existing Night mode and current limit still apply. Equal times disable the window; unsynced clock leaves schedule off.</p>";
    h+="<label>Idle LED off after (0-120 minutes) <input type='number' name='idle' min='0' max='120' value='"+String(auto86.idleOffMin)+"' required></label><p>0 disables. Counts verified idle time and time since knob/key activity. The strip wakes when a new job starts or you use the controls.</p></fieldset>";
    h+="<fieldset><legend>Display behavior</legend><label><input type='checkbox' name='awake' value='1' "+String(auto86.keepAwake?"checked":"")+"> Keep display awake during active print or pause</label><p>A new active print always exits the clock (including a manually opened clock). Keep Awake controls automatic dim and saver during the same job. You can reopen the clock during a job; theme and Night mode remain available.</p></fieldset>";
    h+="<fieldset><legend>Environmental alert timing</legend><label>Confirm abnormal or recovery state (15-300 seconds) <input type='number' name='hold' min='15' max='300' value='"+String(auto86.envHoldSec)+"' required></label>";
    h+="<label>Repeat active alert (0 or 15-240 minutes) <input type='number' name='repeat' min='0' max='240' value='"+String(auto86.envRepeatMin)+"' required></label><p>0 disables reminders. Valid range setting and Telegram must be enabled. No repeated alerts while offline. Reminder attempts this session: "+String(envReminders86)+".</p></fieldset><button>Save advanced rules</button></form></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/automation",HTTP_POST,[](){
    if(!webAuthenticated())return;webHeaders();
    if(webServer.arg("token")!=csrfToken){webServer.send(403,"text/plain","Invalid token");return;}
    const char* keys[]={"count","led_bright","tmin","tmax","hmin","hmax","qstart","qend"};
    int v[8];for(int i=0;i<8;i++){String raw=webServer.arg(keys[i]);v[i]=raw.toInt();if(raw!=String(v[i])){webServer.send(400,"text/plain","Invalid number");return;}}
    if(v[0]<4||v[0]>STRIP_MAX||v[1]<5||v[1]>50||v[2]<0||v[3]>60||v[2]+2>v[3]||v[4]<0||v[5]>100||v[4]+4>v[5]||v[6]<0||v[6]>23||v[7]<0||v[7]>23){webServer.send(400,"text/plain","Invalid ranges");return;}
    bool led=webServer.arg("strip")=="1",env=webServer.arg("env")=="1",quiet=webServer.arg("quiet")=="1";
    Preferences p;if(!p.begin(NVS_NAMESPACE,false)){webServer.send(500,"text/plain","NVS unavailable");return;}
    bool ok=p.putBool("strip_on",led)&&p.putUChar("strip_n",v[0])&&p.putUChar("strip_pct",v[1])&&p.putBool("env_on",env)&&p.putInt("env_tmin",v[2])&&p.putInt("env_tmax",v[3])&&p.putInt("env_hmin",v[4])&&p.putInt("env_hmax",v[5])&&p.putBool("quiet_on",quiet)&&p.putUChar("quiet_start",v[6])&&p.putUChar("quiet_end",v[7]);p.end();
    if(!ok){webServer.send(500,"text/plain","NVS save incomplete; check settings");return;}
    loadAutomationSettings();envAlarm=envCandidate=0;envCandidateAt=envLastNotice86=millis();idleTracked86=false;uiDirty=true;
    webServer.sendHeader("Location","/automation",true);webServer.send(303,"text/plain","Saved");
  });
  webServer.on("/automation-advanced",HTTP_POST,[](){
    if(!webAuthenticated())return;webHeaders();
    if(webServer.arg("token")!=csrfToken){webServer.send(403,"text/plain","Invalid token");return;}
    const char* keys[]={"cap","idle","hold","repeat"};
    int low[]={0,0,15,0},high[]={50,120,300,240},v[4];
    for(int i=0;i<4;i++){
      String raw=webServer.arg(keys[i]);v[i]=raw.toInt();
      if(raw!=String(v[i])||v[i]<low[i]||v[i]>high[i]){webServer.send(400,"text/plain","Invalid advanced rule");return;}
    }
    Auto86 next=defaultAuto86;
    String start=webServer.arg("start"),end=webServer.arg("end");
    if(!parseTime86(start.c_str(),next.startMin)||!parseTime86(end.c_str(),next.endMin)){
      webServer.send(400,"text/plain","Invalid time");return;
    }
    next.schedule=webServer.arg("schedule")=="1";next.keepAwake=webServer.arg("awake")=="1";
    next.quietPct=v[0];next.idleOffMin=v[1];next.envHoldSec=v[2];next.envRepeatMin=v[3];
    if(!validAuto86(next)){webServer.send(400,"text/plain","Invalid reminder interval");return;}
    if(!saveAuto86(next)){webServer.send(500,"text/plain","NVS write failed");return;}
    webServer.sendHeader("Location","/automation",true);webServer.send(303,"text/plain","Saved");
  });
}
// V6.9 local web extensions - same authentication + CSRF as V6.7.
String v68Page(const char* title){
  String h=R"HTML(<!doctype html><html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><style>
*{box-sizing:border-box}body{max-width:690px;margin:20px auto;padding:16px;font:15px system-ui;background:#101822;color:#eaf3f5}a{color:#54dbb5}section{background:#1a2938;padding:16px;border-radius:12px;margin:12px 0}h1,h2{margin:10px 0}input,select,textarea,button{font:inherit;background:#11202c;color:#eef4f5;border:1px solid #48616d;border-radius:6px;padding:8px}button{background:#34d6ad;color:#082a22;font-weight:600;cursor:pointer}input[type=color]{width:56px;height:38px;padding:3px}input[type=number]{width:100px}label{display:block;margin:10px 0}table{width:100%;border-collapse:collapse}td,th{border-bottom:1px solid #344b58;text-align:left;padding:8px 4px}small{color:#a9bdc8}textarea{width:100%;min-height:220px}progress{width:100%;accent-color:#34d6ad}</style><body><a href="/#settings">Back to settings</a><h1>)HTML";
  h+=title;h+="</h1>";return h;
}
String csrfField(){return "<input type='hidden' name='token' value='"+String(csrfToken)+"'>";}
bool v68Post(){
  if(!webAuthenticated())return false;webHeaders();
  if(webServer.arg("token")!=csrfToken){webServer.send(403,"text/plain","Invalid token");return false;}
  if(otaArmed()||otaWriting){webServer.send(409,"text/plain","OTA armed or active");return false;}
  return true;
}
String rgbHex(uint32_t value){char b[8];snprintf(b,sizeof(b),"#%06lX",(unsigned long)(value&0xffffffUL));return String(b);}
bool parseRgb(const String& raw,uint32_t& color){
  if(raw.length()!=7||raw[0]!='#')return false;uint32_t v=0;
  for(int i=1;i<7;i++){
    char c=raw[i];int digit=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;
    if(digit<0)return false;v=(v<<4)|digit;
  }color=v;return true;
}
bool v68Number(const String& key,int lo,int hi,int& val){
  String raw=webServer.arg(key);val=raw.toInt();return raw==String(val)&&val>=lo&&val<=hi;
}
void redirect68(const char* path){webServer.sendHeader("Location",path,true);webServer.send(303,"text/plain","Saved");}
void exportLedJson(JsonObject o){
  o["interval"]=ledStyle.interval;o["currentMa"]=ledStyle.currentMa;o["reverse"]=ledStyle.reverse!=0;
  JsonArray colors=o["colors"].to<JsonArray>(),effects=o["effects"].to<JsonArray>();
  for(int i=0;i<LED_SCENES;i++){colors.add(ledStyle.colors[i]);effects.add(ledStyle.effects[i]);}
}
bool readLedJson(JsonObjectConst o,LedStyle& v);
bool readLedJson(JsonObjectConst o,LedStyle& v){
  if(!o["interval"].is<int>()||!o["currentMa"].is<int>()||!o["reverse"].is<bool>()||
     !o["colors"].is<JsonArrayConst>()||!o["effects"].is<JsonArrayConst>())return false;
  int interval=o["interval"],ma=o["currentMa"];
  if(interval<100||interval>1000||ma<100||ma>600)return false;
  JsonArrayConst colors=o["colors"].as<JsonArrayConst>(),effects=o["effects"].as<JsonArrayConst>();
  if(colors.size()!=LED_SCENES||effects.size()!=LED_SCENES)return false;
  v=defaultLedStyle;v.interval=interval;v.currentMa=ma;v.reverse=o["reverse"].as<bool>();
  for(int i=0;i<LED_SCENES;i++){
    if(!colors[i].is<uint32_t>()||!effects[i].is<int>())return false;
    uint32_t color=colors[i];int effect=effects[i];
    if(color>0xffffffUL||effect<0||effect>=LED_EFFECTS)return false;v.colors[i]=color;v.effects[i]=effect;
  }
  return validLedStyle(v);
}
bool cfgInt(JsonObjectConst o,const char* key,int lo,int hi){
  return o[key].is<int>()&&o[key].as<int>()>=lo&&o[key].as<int>()<=hi;
}

