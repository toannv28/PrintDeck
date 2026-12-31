// Present changed 16-row stripes from the existing framebuffer. Crop pushSprite
// is supported by TFT_eSPI. A periodic full refresh bounds the rare hash collision.
constexpr int VISUAL_STRIPE=16,VISUAL_STRIPES=(SCREEN_H+VISUAL_STRIPE-1)/VISUAL_STRIPE;
uint32_t stripeHash[VISUAL_STRIPES]={},lastFullPresent=0;
bool stripesValid=false;
// QR is drawn directly to the TFT; invalidate both display caches on a normal frame.
bool qrDirectValid831=false;
IPAddress qrDirectIp831;
uint32_t qrVisualKey84=0;
bool qrFromFavorites84=false;
uint32_t visualHash(const uint8_t* data,size_t n){
  uint32_t h=2166136261u;for(size_t i=0;i<n;i++)h=(h^data[i])*16777619u;return h;
}
void pushFrame(){
  if(!spriteReady)return;
  if(qrDirectValid831){qrDirectValid831=false;stripesValid=false;}
  if(demo80){spr.fillRoundRect(3,227,61,13,3,CARD);textAt("DEMO",9,228,ORANGE,1);}

  uint32_t now=millis();
  if(slideDirection){
    uint32_t elapsed=now-slideStarted;
    if(elapsed<SLIDE_MS){
      int w=constrain((int)((uint32_t)SCREEN_W*elapsed/SLIDE_MS),1,SCREEN_W);
      int x=slideDirection>0?SCREEN_W-w:0;
      if(!spr.pushSprite(x,0,x,0,w,SCREEN_H)){spr.pushSprite(0,0);fullPush75++;}else partialPush75++;
      stripesValid=false;return;
    }
    slideDirection=0;stripesValid=false;
  }
#if VISUAL_PARTIAL_REDRAW
  if(!visualFramebuffer){spr.pushSprite(0,0);fullPush75++;stripesValid=false;return;}
  size_t stride=SCREEN_W*(visualColorDepth/8);uint32_t next[VISUAL_STRIPES];bool changed[VISUAL_STRIPES];
  const uint8_t* bytes=(const uint8_t*)visualFramebuffer;
  int count=0;
  for(int i=0;i<VISUAL_STRIPES;i++){
    int y=i*VISUAL_STRIPE,h=min(VISUAL_STRIPE,SCREEN_H-y);
    next[i]=visualHash(bytes+y*stride,h*stride);
    changed[i]=!stripesValid||next[i]!=stripeHash[i];count+=changed[i];
  }
  if(!stripesValid||now-lastFullPresent>=30000||count>=VISUAL_STRIPES*2/3){
    spr.pushSprite(0,0);fullPush75++;lastFullPresent=now;
  }else if(!count){skipPush75++;}
  else for(int i=0;i<VISUAL_STRIPES;){
    if(!changed[i]){i++;continue;}
    int j=i+1;while(j<VISUAL_STRIPES&&changed[j])j++;
    int y=i*VISUAL_STRIPE,h=min(SCREEN_H,j*VISUAL_STRIPE)-y;
    if(!spr.pushSprite(0,y,0,y,SCREEN_W,h)){spr.pushSprite(0,0);fullPush75++;lastFullPresent=now;break;}
    partialPush75++;
    i=j;
  }
  memcpy(stripeHash,next,sizeof(next));stripesValid=true;
#else
  spr.pushSprite(0,0);fullPush75++;
#endif
}

// Control is only enabled for known, fresh state, live connection and no command pending.
bool controlFresh() {
  uint32_t now = millis();
  return printerOnline() && stateSeen && now - lastReport < CONTROL_FRESH_MS &&
         now - lastStateReport < CONTROL_FRESH_MS;
}
const char* actionLabel(PrintAction a) {
  switch(a){
    case PRINT_PAUSE:return "PAUSE PRINT"; case PRINT_RESUME:return "RESUME PRINT";case PRINT_STOP:return "STOP PRINT";
    case LIGHT_ON:return "LIGHT ON"; case LIGHT_OFF:return "LIGHT OFF";
    case SPEED_SILENT:return "SILENT (1)"; case SPEED_STANDARD:return "STANDARD (2)";
    case SPEED_SPORT:return "SPORT (3)"; case SPEED_LUDICROUS:return "LUDICROUS (4)";
    case WEB_HOME892:return "HOME AXES";case WEB_JOG892:return "JOG AXIS";
    default:return "BACK";
  }
}
int speedTarget(PrintAction a) { return a>=SPEED_SILENT&&a<=SPEED_LUDICROUS ? (int)a-(int)SPEED_SILENT+1 : -1; }
bool isLightAction(PrintAction a){return a==LIGHT_ON||a==LIGHT_OFF;}
bool isTemperatureAction(PrintAction a){return a==SET_NOZZLE||a==SET_BED;}
bool temperatureAvailable(bool nozzle){
  if(!printerWrites82()||!controlFresh()||otaArmed()||otaWriting||pendingAction!=NO_ACTION||inFlight!=PRINT_NONE||hmsActive())return false;
  if(printer.state!="IDLE"&&printer.state!="FINISH"&&printer.state!="RUNNING"&&printer.state!="PAUSE")return false;
  float target=nozzle?printer.nozzleTarget:printer.bedTarget;
  uint32_t at=nozzle?printer.nozzleTargetAt:printer.bedTargetAt;
  return isfinite(target)&&target>=0&&target<=(nozzle?NOZZLE_MAX_C:BED_MAX_C)&&millis()-at<CONTROL_FRESH_MS;
}
bool temperatureContextValid(){
  if(!temperatureAvailable(editNozzle))return false;
  float live=editNozzle?printer.nozzleTarget:printer.bedTarget;
  return printer.state==temperatureState&&printer.filename==temperatureFile&&previewTask==temperatureTask&&fabsf(live-temperatureBase)<0.6f;
}
bool validTemperature(bool nozzle,int value,bool active){
  int minC=nozzle?NOZZLE_MIN_C:BED_MIN_C,maxC=nozzle?NOZZLE_MAX_C:BED_MAX_C;
  return (!active&&value==0)||(value>=minC&&value<=maxC);
}
int stepTemperature(int value,int delta,bool nozzle,bool active){
  int lo=nozzle?NOZZLE_MIN_C:BED_MIN_C,hi=nozzle?NOZZLE_MAX_C:BED_MAX_C;
  if(!delta)return value;
  int steps=constrain(delta,-30,30);
  while(steps>0){if(value<lo)value=lo;else value=min(value+5,hi);--steps;}
  while(steps<0){if(value>lo)value=max(lo,value-5);else if(!active)value=0;++steps;}
  return value;
}
void openTemperature(bool nozzle){
  if(!printerWrites82()){showFeedback("Hybrid: temperature control locked");return;}
  if(!temperatureAvailable(nozzle)){showFeedback("Temperature unavailable - refresh status");if(mqtt.connected()&&millis()-lastRequest>=3000)requestStatus();return;}
  editNozzle=nozzle;
  temperatureBase=(int)lroundf(nozzle?printer.nozzleTarget:printer.bedTarget);
  temperatureDraft=temperatureBase;
  temperatureState=printer.state;temperatureFile=printer.filename;temperatureTask=previewTask;
  
  screenPage=PAGE_TEMPERATURE;printerEditing=false;slideDirection=0;uiDirty=true;
}
void serviceTemperatureEditor(){
  if(screenPage==PAGE_TEMPERATURE&&!temperatureContextValid()){
    screenPage=PAGE_PRINTER;printerEditing=false;
    showFeedback("Temperature edit canceled - state changed");
  }
}
bool canSend(PrintAction action) {
  if(!printerWrites82())return false;
  if(!controlFresh()||otaArmed()||otaWriting)return false;
  if(action==PRINT_STOP)return inFlight!=PRINT_STOP&&(printer.state=="RUNNING"||printer.state=="PAUSE"||printer.state=="PREPARE"||printer.state=="PREPARING"||printer.state=="SLICING");
  if(inFlight!=PRINT_NONE)return false;
  if(isTemperatureAction(action))return screenPage==PAGE_TEMPERATURE&&
    editNozzle==(action==SET_NOZZLE)&&temperatureContextValid()&&temperatureDraft!=temperatureBase&&
    validTemperature(editNozzle,temperatureDraft,printer.state=="RUNNING"||printer.state=="PAUSE");
  if (action == PRINT_PAUSE) return printer.state == "RUNNING";
  if (action == PRINT_RESUME) return printer.state == "PAUSE"&&!hmsActive();
  uint32_t now=millis();
  if(isLightAction(action))return printer.light>=0&&now-printer.lightAt<CONTROL_FRESH_MS&&printer.light!=(action==LIGHT_ON?1:0);
  int level=speedTarget(action);
  if(level>0)return printer.state=="RUNNING"&&!hmsActive()&&printer.speedLevel>=1&&
    now-printer.speedAt<CONTROL_FRESH_MS&&printer.speedLevel!=level;
  return false;
}
void showFeedback(const String& text) {
  commandFeedback = text;
  feedbackStarted = millis();
  uiDirty = true;
  Serial.println(text);
}
PrintAction togglePauseAction(){return printer.state=="PAUSE"?PRINT_RESUME:PRINT_PAUSE;}
void openControl(){
  if(!printerWrites82()){showFeedback("Hybrid: speed control locked");return;}
  screenPage=PAGE_CONTROL;menuIndex=4;printerEditing=false;slideDirection=0;
  if(mqtt.connected()&&millis()-lastRequest>=3000)requestStatus();uiDirty=true;
}
void dispatchAction(PrintAction action){
  if(demo80)return;
  if(!printerWrites82()){++blockedCommands82;showFeedback("Hybrid: controls locked");return;}
  if(!canSend(action)){
    showFeedback("Unavailable / state not fresh");
    if(mqtt.connected()&&millis()-lastRequest>=3000)requestStatus();return;
  }
  publishValidatedAction891(action,isTemperatureAction(action)?temperatureDraft:-1);
}
// Both callers must pass their validated action; no arbitrary G-code or MQTT topic.
bool publishValidatedAction891(PrintAction action,int target){
  char payload[192];unsigned long seq=(unsigned long)++sequenceNumber;
  if(isLightAction(action))snprintf(payload,sizeof(payload),
    "{\"system\":{\"command\":\"ledctrl\",\"sequence_id\":\"%lu\",\"led_node\":\"chamber_light\",\"led_mode\":\"%s\",\"led_on_time\":500,\"led_off_time\":500,\"loop_times\":0,\"interval_time\":0}}",seq,action==LIGHT_ON?"on":"off");
  else if(isTemperatureAction(action))snprintf(payload,sizeof(payload),
    "{\"print\":{\"command\":\"gcode_line\",\"sequence_id\":\"%lu\",\"param\":\"%s S%d\\n\"}}",seq,action==SET_NOZZLE?"M104":"M140",target);
  else if(speedTarget(action)>0)snprintf(payload,sizeof(payload),
    "{\"print\":{\"command\":\"print_speed\",\"sequence_id\":\"%lu\",\"param\":\"%d\"}}",seq,speedTarget(action));
  else snprintf(payload,sizeof(payload),"{\"print\":{\"command\":\"%s\",\"sequence_id\":\"%lu\",\"param\":\"\"}}",
    action==PRINT_STOP?"stop":action==PRINT_PAUSE?"pause":"resume",seq);
  if(!mqtt.publish(requestTopic.c_str(),payload,false)){recordCommand(EV_COMMAND_FAILED,action);lastControlReport891="MQTT send failed";showFeedback(lastControlReport891);return false;}
  if(inFlight!=PRINT_NONE)recordCommand(EV_COMMAND_UNKNOWN,inFlight); // STOP can supersede an earlier pending action
  recordCommand(EV_COMMAND_SENT,action);
  if(action==PRINT_STOP&&trackingJob)stopRequestedForJob=true;
  commandTemperature=isTemperatureAction(action)?target:-1;
  inFlight=action;commandFile=printer.filename;commandTask=previewTask;commandSent=millis();askedCommandStatus=false;
  lastControlReport891=action==PRINT_STOP?"Stop sent - waiting":"Sent - waiting for report";
  showFeedback(lastControlReport891);return true;
}

bool commandObserved(PrintAction a){
  if(isTemperatureAction(a)){
    float value=a==SET_NOZZLE?printer.nozzleTarget:printer.bedTarget;
    uint32_t at=a==SET_NOZZLE?printer.nozzleTargetAt:printer.bedTargetAt;
    return (uint32_t)(at-commandSent)<0x80000000UL&&fabsf(value-commandTemperature)<0.6f;
  }
  if(isLightAction(a))return (uint32_t)(printer.lightAt-commandSent)<0x80000000UL&&printer.light==(a==LIGHT_ON?1:0);
  if(speedTarget(a)>0)return (uint32_t)(printer.speedAt-commandSent)<0x80000000UL&&printer.speedLevel==speedTarget(a);
  return stateSeen&&(uint32_t)(lastStateReport-commandSent)<0x80000000UL&&
      ((a==PRINT_PAUSE&&printer.state=="PAUSE")||(a==PRINT_RESUME&&printer.state=="RUNNING")||(a==PRINT_STOP&&(printer.state=="IDLE"||printer.state=="FAILED"||printer.state=="STOPPED")));
}
bool isMotion892(PrintAction a){return a==WEB_HOME892||a==WEB_JOG892;}
bool motionIdle892(){
  return !demo80&&printerWrites82()&&!safeMode75&&!otaPending75&&pendingAction==NO_ACTION&&
    !otaArmed()&&!otaWriting&&controlFresh()&&!hmsActive()&&
    (printer.state=="IDLE"||printer.state=="FINISH");
}
bool motionStageIdle892(){return printer.stage==-1||printer.stage==0||printer.stage==255;}
bool motionHomeCurrent892(){
  return motionHomeSent894&&motionIdle892()&&motionStageIdle892()&&
    previewGeneration==motionGeneration892&&millis()-motionHomeSentAt894<120000UL;
}
void serviceMotion892(){
  if(!motionHomeCurrent892())motionHomeSent894=false;
  if(!isMotion892(inFlight))return;
  uint32_t age=millis()-commandSent;
  // If context changes or deadline expires, require a fresh home before another jog.
  if(!motionIdle892()||previewGeneration!=motionGeneration892||
     age>=(inFlight==WEB_HOME892?90000UL:20000UL)){
    recordCommand(EV_COMMAND_UNKNOWN,inFlight);inFlight=PRINT_NONE;motionHomeSent894=false;
    lastControlReport891="Motion outcome unknown - inspect printer before Home";showFeedback(lastControlReport891);
    return;
  }
  // A timed interlock is NOT physical confirmation. Require a fresh idle state
  // reported after the wait; next click remains a supervised operator action.
  if(age>=motionWait894()&&motionStageIdle892()&&
     (uint32_t)(lastStateReport-commandSent)<0x80000000UL&&
     (uint32_t)(lastStateReport-commandSent)>=motionWait894()&&
     millis()-lastStateReport<10000UL&&millis()-lastReport<10000UL){
    recordEvent(EV_COMMAND_UNKNOWN,inFlight==WEB_HOME892?"HOME wait elapsed; unverified":"JOG wait elapsed; unverified",printer.progress);
    inFlight=PRINT_NONE;motionHomeSent894=true;motionHomeSentAt894=millis();
    ++sequenceNumber; // invalidate replayed snapshots
    lastControlReport891="Wait elapsed - check printer before next move";showFeedback(lastControlReport891);
    return;
  }
  // Read-only status requests during long homing; never repeat a motion command.
  if(millis()-lastRequest>=3000UL)requestStatus();
}
void serviceCommand() {
  uint32_t now = millis();
  serviceMotion892();

  if (inFlight != PRINT_NONE && !isMotion892(inFlight)) {
    if (!mqtt.connected() || WiFi.status() != WL_CONNECTED) {
      if(inFlight==PRINT_STOP)stopRequestedForJob=false;
      recordCommand(EV_COMMAND_UNKNOWN,inFlight);inFlight = PRINT_NONE;
      lastControlReport891="Disconnected - outcome unknown";showFeedback(lastControlReport891);
    } else if(commandObserved(inFlight)&&
         (inFlight==PRINT_STOP||isLightAction(inFlight)||(printer.filename==commandFile&&previewTask==commandTask))) {
      recordCommand(EV_COMMAND_OK,inFlight);inFlight=PRINT_NONE;lastControlReport891="Confirmed by printer report";showFeedback(lastControlReport891);
    } else if(!isLightAction(inFlight)&&(printer.filename!=commandFile||previewTask!=commandTask)){
      if(inFlight==PRINT_STOP)stopRequestedForJob=false;
      recordCommand(EV_COMMAND_UNKNOWN,inFlight);inFlight=PRINT_NONE;lastControlReport891="Job changed - check printer";showFeedback(lastControlReport891);
    } else if (now - commandSent >= COMMAND_TIMEOUT) {
      if(inFlight==PRINT_STOP)stopRequestedForJob=false;
      recordCommand(EV_COMMAND_UNKNOWN,inFlight);inFlight = PRINT_NONE;
      lastControlReport891="No confirmation - check printer";showFeedback(lastControlReport891);
    } else if (!askedCommandStatus && now - commandSent >= 3000) {
      askedCommandStatus = true;
      requestStatus(); // status only; NEVER retransmit pause/resume automatically
    }
  }
  // A recent authenticated web view requests stale control targets even on a different TFT page.
  bool webTargetsStale=webControlSeen891&&now-webControlViewAt891<20000UL&&printerWrites82()&&
    (((printer.state=="IDLE"||printer.state=="FINISH")&&now-lastStateReport>=5000UL)||
     printer.nozzleTarget<0||printer.bedTarget<0||now-printer.nozzleTargetAt>=15000UL||now-printer.bedTargetAt>=15000UL||
     printer.light<0||now-printer.lightAt>=15000UL||(printer.state=="RUNNING"&&(printer.speedLevel<0||now-printer.speedAt>=15000UL)));
  if (inFlight == PRINT_NONE && !otaArmed()&&!otaWriting&&pendingAction==NO_ACTION && (webTargetsStale||!controlFresh()|| now-lastStateReport>=15000 || (screenPage==PAGE_TEMPERATURE&&now-(editNozzle?printer.nozzleTargetAt:printer.bedTargetAt)>=10000) || (printerWrites82()&&(screenPage==PAGE_PRINTER||screenPage==PAGE_CONTROL)&&(printer.light<0||printer.speedLevel<0||now-printer.lightAt>=CONTROL_FRESH_MS||now-printer.speedAt>=CONTROL_FRESH_MS))) &&
      mqtt.connected() && now - lastCommandStatus >= (printerWrites82()?8000UL:15000UL) && now - lastRequest >= 3000) {
    lastCommandStatus = now;
    requestStatus();
  }
  if (commandFeedback.length() && inFlight == PRINT_NONE && now - feedbackStarted >= 6000) {
    commandFeedback = "";
    uiDirty = true;
  }
}
void serviceInputs(){
  int delta=readEncoder();uint32_t now=millis();
  int pause=extraKey.poll(now,true),stop=stopKey.poll(now,true),press=encKey.poll(now);
  // All input dismisses an active warning; first press is consumed, never a hidden command.
  if(!delta&&!pause&&!stop&&!press)return;
  touchUi();lastCycle=now;slideDirection=0;
  if(alertKind!=ALERT_NONE){dismissAlert();return;}
  if(otaWriting||pendingAction==SWITCH_PRINTER88)return;
  if(saverActive){manualSaver=false;saverActive=false;screenPage=PAGE_PRINTER;uiDirty=true;if(!pause&&!stop)return;}
  // During device selection neither quick key can address a different printer.
  if(screenPage==PAGE_FLEET&&(pause||stop)){confirmFleet88=false;showFeedback("Exit fleet to use controls");return;}
  // Dedicated keys work on other pages, independent of EC11 focus. STOP wins simultaneous press.
  if(stop||pause){
    printerEditing=false;settingsEditing=false;revealCode=false;screenPage=PAGE_PRINTER;
    dispatchAction(stop?PRINT_STOP:togglePauseAction());uiDirty=true;return;
  }
  if(!spriteReady)return;
  if(screenPage==PAGE_FOCUS83&&(delta||press)){screenPage=PAGE_PRINTER;uiDirty=true;return;}
  if(delta){
    bool wasRevealed=revealCode;revealCode=false;
    if(screenPage==PAGE_TEMPERATURE){
      temperatureDraft=stepTemperature(temperatureDraft,delta,editNozzle,printer.state=="RUNNING"||printer.state=="PAUSE");
    }else if(screenPage==PAGE_FLEET){fleetFocus88=(fleetFocus88+delta%FLEET_N88+FLEET_N88)%FLEET_N88;confirmFleet88=false;}
    else if(screenPage==PAGE_ANALYTICS){analyticsPeriod=(analyticsPeriod+delta%3+3)%3;}
    else if(screenPage==PAGE_EVENTS){eventIndex=events.count?constrain((int)eventIndex+delta,0,(int)events.count-1):0;}
    else if(screenPage==PAGE_QUICK){quickIndex=(quickIndex+delta%6+6)%6;}
    else if(screenPage==PAGE_FAV83){favoriteIndex83=(favoriteIndex83+delta%4+4)%4;}
    else if(screenPage==PAGE_DIAGNOSTICS){diagnosticsPage=(diagnosticsPage+delta%4+4)%4;}
    else if(screenPage==PAGE_HISTORY){historyIndex=stats.count?constrain(historyIndex+delta,0,(int)stats.count-1):0;}
    else if(screenPage==PAGE_CONTROL)menuIndex=(menuIndex+delta%MENU_COUNT+MENU_COUNT)%MENU_COUNT;
    else if(screenPage==PAGE_PRINTER&&printerEditing)printerItem=(printerItem+delta%PRINTER_ITEM_COUNT+PRINTER_ITEM_COUNT)%PRINTER_ITEM_COUNT;
    else if(screenPage==PAGE_SETTINGS&&settingsEditing)settingsIndex=(settingsIndex+delta%SETTINGS_COUNT+SETTINGS_COUNT)%SETTINGS_COUNT;
    else if(screenPage<=PAGE_SETTINGS){
      ScreenPage next=static_cast<ScreenPage>((screenPage+delta%PAGE_COUNT+PAGE_COUNT)%PAGE_COUNT);
      if(next!=screenPage){screenPage=next;slideDirection=wasRevealed?0:(delta>0?1:-1);slideStarted=now;}
      if(screenPage==PAGE_AMS&&mqtt.connected()&&now-lastRequest>=3000)requestStatus();
    }
    uiDirty=true;
  }
  if(press==2){
    confirmFleet88=false;screenPage=PAGE_PRINTER;printerEditing=false;settingsEditing=false;revealCode=false;uiDirty=true;return;
  }
  if(press==1){
    if(screenPage==PAGE_PRINTER){
      if(!printerWrites82()){printerEditing=false;showFeedback("Hybrid: monitoring only");return;}
      if(!printerEditing){printerEditing=true;printerItem=4;if(mqtt.connected()&&now-lastRequest>=3000)requestStatus();}
      else switch(printerItem){
        case 0:dispatchAction(printer.light==1?LIGHT_OFF:LIGHT_ON);break;
        case 1:openControl();break;
        case 2:openTemperature(true);break;
        case 3:openTemperature(false);break;
        case 4:printerEditing=false;break;
      }
    }else if(screenPage==PAGE_STATUS&&!slideDirection){revealCode=!revealCode;revealStarted=now;}
    else if(screenPage==PAGE_SETTINGS){
      if(!settingsEditing){settingsEditing=true;settingsIndex=0;}
      else switch(settingsIndex){
        case 0:autoTheme=false;uiTheme=(uiTheme+1)%THEME_COUNT;applyTheme();markUiEdited();break;
        case 1:brightnessPct=brightnessPct>=100?10:brightnessPct+10;markUiEdited();break;
        case 2:autoDimMinutes=nextMinutes(autoDimMinutes);markUiEdited();break;
        case 3:nightMode=!nightMode;markUiEdited();break;
        case 4:nightAuto=!nightAuto;markUiEdited();break;
        case 5:nightStart=(nightStart+1)%24;markUiEdited();break;
        case 6:nightEnd=(nightEnd+1)%24;markUiEdited();break;
        case 7:saverMinutes=nextMinutes(saverMinutes);markUiEdited();break;
        case 8:clockStyle=(clockStyle+1)%4;markUiEdited();break;
        case 9:autoCycle=!autoCycle;markUiEdited();break;
        case 10:toggleOtaArm();break;
        case 11:diagnosticsPage=0;screenPage=PAGE_DIAGNOSTICS;settingsEditing=false;break;
        case 12:historyIndex=0;screenPage=PAGE_HISTORY;settingsEditing=false;break;
        case 13:analyticsPeriod=0;screenPage=PAGE_ANALYTICS;settingsEditing=false;break;
        case 14:eventIndex=0;screenPage=PAGE_EVENTS;settingsEditing=false;break;
        case 15:quickIndex=0;screenPage=PAGE_QUICK;settingsEditing=false;break;
        case 16:autoTheme=!autoTheme;applyTheme();markUiEdited();break;
        case 17:screenPage=PAGE_FLEET;fleetFocus88=active88;confirmFleet88=false;settingsEditing=false;break;
        case 18:guide80Step=0;screenPage=PAGE_GUIDE80;settingsEditing=false;break;
        case 19:screenPage=PAGE_DEMO_ENTRY80;settingsEditing=false;break;
        case 20:qrFromFavorites84=false;screenPage=PAGE_QR83;settingsEditing=false;break;
        case 21:screenPage=PAGE_FOCUS83;settingsEditing=false;break;
        case 22:screenPage=PAGE_FAV83;favoriteIndex83=0;settingsEditing=false;break;
        case 23:settingsEditing=false;break;
      }
    }else if(screenPage==PAGE_TEMPERATURE){
      if(!temperatureContextValid()){screenPage=PAGE_PRINTER;showFeedback("Temperature edit canceled");}
      else if(temperatureDraft==temperatureBase){screenPage=PAGE_PRINTER;showFeedback("No change");}
      else{dispatchAction(editNozzle?SET_NOZZLE:SET_BED);screenPage=PAGE_PRINTER;}
    }else if(screenPage==PAGE_GUIDE80){if(++guide80Step>=5){guide80Step=0;screenPage=PAGE_PRINTER;}}
    else if(screenPage==PAGE_DEMO_ENTRY80){startDemoReboot80();}
    else if(screenPage==PAGE_QR83){screenPage=qrFromFavorites84?PAGE_FAV83:PAGE_SETTINGS;settingsEditing=!qrFromFavorites84;settingsIndex=20;}
    else if(screenPage==PAGE_FAV83){favoriteAction83();}
    else if(screenPage==PAGE_FLEET){
      if(fleetFocus88==active88&&!selectionFault88){confirmFleet88=false;screenPage=PAGE_PRINTER;}
      else if(!config88(fleetFocus88).enabled){confirmFleet88=false;showFeedback("Configure printer on web first");}
      else if(!confirmFleet88||now-confirmAt88>=10000){confirmFleet88=true;confirmAt88=now;}
      else{confirmFleet88=false;if(!selectPrinter88(fleetFocus88))showFeedback("Busy / save failed; try again");}
    }else if(screenPage==PAGE_EVENTS){screenPage=PAGE_SETTINGS;settingsEditing=true;settingsIndex=14;
    }else if(screenPage==PAGE_QUICK){quickAction();
    }else if(screenPage==PAGE_ANALYTICS){screenPage=PAGE_SETTINGS;settingsEditing=true;settingsIndex=13;
    }else if(screenPage==PAGE_HISTORY){screenPage=PAGE_SETTINGS;settingsEditing=true;settingsIndex=12;
    }else if(screenPage==PAGE_DIAGNOSTICS){screenPage=PAGE_SETTINGS;settingsEditing=true;settingsIndex=11;
    }else if(screenPage==PAGE_CONTROL){
      if(menuIndex==4){screenPage=PAGE_PRINTER;printerEditing=false;}
      else dispatchAction(static_cast<PrintAction>((int)SPEED_SILENT+menuIndex));
    }
    uiDirty=true;
  }
}

void rightText(const String& value,int x,int y,uint16_t color,int font = 2);
void rightText(const String& value,int x,int y,uint16_t color,int font){
  visualText(value,x-visualWidth(value,font),y,color,font);
}
void pageDots(int selected){
  const int left=130;
  for(int i=0;i<PAGE_COUNT;i++){
    if(i==selected)spr.fillRoundRect(left+i*12-3,234,10,3,1,ACCENT);
    else spr.fillCircle(left+i*12+2,235,1,GRAY);
  }
}
// V8.9.3: derived TFT temperature scene only. Never mutate MQTT job state,
 // job statistics, notification state, history, or permission checks.
constexpr uint8_t TH_OFF893=0,TH_HEAT893=1,TH_HOLD893=2,TH_COOL893=3,TH_UNKNOWN893=4;
bool thermalActualValid893(float actual,bool fresh){
  return fresh&&isfinite(actual)&&actual>=0&&actual<=400;
}
bool thermalTargetValid893(float target,bool fresh,float maxTarget){
  return fresh&&isfinite(target)&&target>=0&&target<=maxTarget;
}
uint8_t heaterMode893(float actual,float target,bool actualFresh,bool targetFresh,float maxTarget,float tolerance){
  if(!thermalTargetValid893(target,targetFresh,maxTarget)||target==0)return TH_OFF893;
  if(!thermalActualValid893(actual,actualFresh))return TH_UNKNOWN893;
  if(target-actual>tolerance)return TH_HEAT893;
  if(actual-target>tolerance)return TH_COOL893;
  return TH_HOLD893;
}
uint8_t thermalModes893(){
  uint32_t now=millis();
  if(!printerOnline()||!stateSeen||now-lastStateReport>=STALE_MS||hmsActive()||
     (printer.state!="IDLE"&&printer.state!="FINISH"))return 0;
  uint8_t nozzle=heaterMode893(printer.nozzle,printer.nozzleTarget,now-printer.nozzleAt<STALE_MS,
    now-printer.nozzleTargetAt<STALE_MS,NOZZLE_MAX_C,3.0f);
  uint8_t bed=heaterMode893(printer.bed,printer.bedTarget,now-printer.bedAt<STALE_MS,
    now-printer.bedTargetAt<STALE_MS,BED_MAX_C,2.0f);
  return nozzle|(bed<<4);
}
uint8_t thermalSummary893(uint8_t modes){
  uint8_t n=modes&15,b=modes>>4;
  if(n==TH_HEAT893||b==TH_HEAT893)return TH_HEAT893;
  if(n==TH_COOL893||b==TH_COOL893)return TH_COOL893;
  if(n==TH_UNKNOWN893||b==TH_UNKNOWN893)return TH_UNKNOWN893;
  if(n==TH_HOLD893||b==TH_HOLD893)return TH_HOLD893;
  return TH_OFF893;
}
const char* thermalStatus893(uint8_t summary){
  switch(summary){
    case TH_HEAT893:return "HEATING";
    case TH_HOLD893:return "TEMP HOLD";
    case TH_COOL893:return "COOLING";
    case TH_UNKNOWN893:return "TARGET SET";
    default:return "";
  }
}
const char* thermalTitle893(uint8_t modes){
  uint8_t summary=thermalSummary893(modes);
  if(summary==TH_HEAT893){
    bool n=(modes&15)==TH_HEAT893,b=(modes>>4)==TH_HEAT893;
    return n&&b?"HEATING BOTH":n?"HEATING NOZZLE":"HEATING BED";
  }
  return summary==TH_COOL893?"COOLING TO TARGET":summary==TH_HOLD893?"TEMPERATURE HOLD":thermalStatus893(summary);
}
uint16_t stateColor(){
  if(!printerOnline())return ORANGE;
  if(hmsActive()||printer.state=="FAILED")return RED;
  if(!visualStateFresh901(true,millis()))return ORANGE;
  if(printer.state=="STOPPED")return ORANGE;
  if(printer.state=="PAUSE"||printerPreparingVisual())return ORANGE;
  return ACCENT;
}
void drawPageHeading(const String& label,uint8_t thermal=0);
void drawPageHeading(const String& label,uint8_t thermal){
  textAt(fitText(label,212,2),9,5,FG,2);
  uint16_t c=thermal?(thermal==TH_HOLD893?ACCENT:ORANGE):stateColor();
  bool online=printerOnline();
  String status=thermal?String(thermalStatus893(thermal)):!online?String("OFFLINE"):!visualStateFresh901(true,millis())?String("STALE"):displayState();
  if(status=="WAITING")status="ONLINE";
  spr.fillRoundRect(230,4,82,21,6,mix565(c,BG,3));
  spr.fillCircle(238,14,2,c);
  centerText(fitText(status,64,1),274,14,c,1);
  spr.drawFastHLine(8,28,304,TRACK);
}
// Line icons, all 12px, authored for this dashboard (no bitmap assets).
enum UiIcon { ICON_LIGHT, ICON_GAUGE, ICON_IMAGE, ICON_BACK, ICON_NOZZLE, ICON_BED, ICON_ROOM, ICON_DROP };
void drawIcon(int x,int y,UiIcon glyph,uint16_t c);
void drawIcon(int x,int y,UiIcon glyph,uint16_t c){
  switch(glyph){
    case ICON_LIGHT:
      spr.drawCircle(x+6,y+4,4,c);spr.drawFastVLine(x+3,y+6,3,c);spr.drawFastVLine(x+9,y+6,3,c);
      spr.drawFastHLine(x+3,y+9,7,c);spr.drawFastHLine(x+4,y+11,5,c);break;
    case ICON_GAUGE:
      spr.drawCircle(x+6,y+6,5,c);spr.drawLine(x+6,y+6,x+9,y+3,c);spr.fillCircle(x+6,y+6,1,c);break;
    case ICON_IMAGE:
      spr.drawRoundRect(x,y+1,13,10,2,c);spr.fillCircle(x+4,y+4,1,c);
      spr.drawLine(x+2,y+9,x+5,y+6,c);spr.drawLine(x+5,y+6,x+7,y+8,c);spr.drawLine(x+7,y+8,x+10,y+5,c);break;
    case ICON_BACK:
      spr.drawLine(x+4,y+6,x+8,y+2,c);spr.drawLine(x+4,y+6,x+8,y+10,c);spr.drawFastHLine(x+4,y+6,9,c);break;
    case ICON_NOZZLE:
      spr.drawRect(x+2,y+1,9,5,c);spr.drawLine(x+2,y+6,x+6,y+10,c);spr.drawLine(x+10,y+6,x+6,y+10,c);spr.drawPixel(x+6,y+12,c);break;
    case ICON_BED:
      spr.drawFastHLine(x,y+11,13,c);for(int i=0;i<3;i++){int xx=x+2+4*i;spr.drawLine(xx,y+8,xx+1,y+5,c);spr.drawLine(xx+1,y+5,xx,y+2,c);}break;
    case ICON_ROOM:
      spr.drawRoundRect(x+4,y,5,9,2,c);spr.fillCircle(x+6,y+10,3,c);spr.drawFastVLine(x+6,y+3,7,c);break;
    case ICON_DROP:
      spr.fillTriangle(x+6,y,x+1,y+8,x+11,y+8,c);spr.fillCircle(x+6,y+8,5,c);break;
  }
}
void focusOutline(int x,int y,int w,int h,bool focused){
  if(focused){spr.drawRoundRect(x,y,w,h,7,ACCENT);spr.drawRoundRect(x+1,y+1,w-2,h-2,6,mix565(ACCENT,CARD,7));}
}
// Animate only the bar. Text always shows received telemetry; no invented progress.
int shownBar=-1;uint32_t barTick=0,barJob=0;
bool progressAnimating=false;
int animateProgress(int pct){
  uint32_t now=millis();int target=pct<0?-1:pct*10;
  if(target<0||shownBar<0||target<shownBar||barJob!=previewGeneration){shownBar=target;barJob=previewGeneration;}
  else if(shownBar<target){int gap=target-shownBar;uint32_t dt=min((uint32_t)(now-barTick),(uint32_t)220);
    int step=max(1,(int)(gap*dt/180));shownBar=gap<=2?target:min(target,shownBar+step);}
  barTick=now;progressAnimating=shownBar>=0&&shownBar<target;return max(0,shownBar);
}
void drawProgressBar(int x,int y,int w,int h,int tenths,uint16_t c){
  spr.fillRoundRect(x,y,w,h,h/2,TRACK);int fill=w*constrain(tenths,0,1000)/1000;
  if(fill>0){if(fill<h)spr.fillRect(x,y,fill,h,c);else spr.fillRoundRect(x,y,fill,h,h/2,c);}
}
void drawMetric(int x,int y,int w,int h,const char* name,const String& value,const String& target,UiIcon icon,uint16_t color);
void drawMetric(int x,int y,int w,int h,const char* name,const String& value,const String& target,UiIcon icon,uint16_t color){
  spr.fillRoundRect(x,y,w,h,7,CARD);
  drawIcon(x+7,y+5,icon,color);textAt(name,x+23,y+3,GRAY,1);
  // Two taller temperature cards: larger actual value, separate target line.
  int f=visualWidth(value,5)+visualWidth("°C",2)+4<=w-14?5:4;
  int valueWidth=visualWidth(value,f);
  textAt(value,x+7,y+(f==5?14:18),color,f);
  if(value!="--")textAt("°C",x+7+valueWidth+3,y+25,color,2);
  textAt("TARGET",x+8,y+h-15,GRAY,1);
  rightText(target,x+w-7,y+h-15,GRAY,1);
}
void drawDashboard(){
  uint8_t thermalModes=thermalModes893(),thermal=thermalSummary893(thermalModes);
  spr.fillSprite(BG);drawPageHeading(demo80?String(printerName):fitText(String(printerName),connectionMode82==CONN82_HYBRID?153:176,2),thermal);
  if(!demo80)rightText(String(active88+1)+(selectionFault88?" LOCK":connectionMode82==CONN82_HYBRID?" HYB":" LAN"),221,13,connectionMode82==CONN82_HYBRID?ORANGE:ACCENT,1);
  bool online=printerOnline(), active=online&&isPreviewJob(printer.state), ready=previewReady();
  spr.fillRoundRect(8,33,193,117,8,CARD);
  spr.fillRoundRect(14,37,181,92,5,BG);
  bool preparing=online&&printerPreparingVisual();
  bool finished=online&&printer.state=="FINISH";
  bool failed=online&&(printer.state=="FAILED"||printer.state=="STOPPED");
  bool idle=online&&printer.state=="IDLE";
  if(preparing||thermal){
    const char* stageLabel=preparingStageLabel(printer.stage);
    String title=thermal?String(thermalTitle893(thermalModes)):printer.state=="SLICING"?String("SLICING"):stageLabel?String(stageLabel):String("PREPARING");
    centerText(fitText(title,172,2),104,49,thermal==TH_HOLD893?ACCENT:ORANGE,2);
    const float actual[]={printer.nozzle,printer.bed},target[]={printer.nozzleTarget,printer.bedTarget};
    const uint32_t actualAt[]={printer.nozzleAt,printer.bedAt},targetAt[]={printer.nozzleTargetAt,printer.bedTargetAt};
    uint32_t now=millis();
    for(int i=0;i<2;i++){
      int y=63+30*i;uint16_t c=i?BED_COLOR:NOZZLE_COLOR;
      textAt(i?"BED":"NOZZLE",21,y,GRAY,1);
      bool actualOk=thermalActualValid893(actual[i],now-actualAt[i]<STALE_MS);
      bool targetOk=thermalTargetValid893(target[i],now-targetAt[i]<STALE_MS,i?BED_MAX_C:NOZZLE_MAX_C);
      bool positive=targetOk&&target[i]>0;
      String value=thermal?(actualOk?temperatureText(actual[i]):String("--"))+"/"+(targetOk?(positive?temperatureText(target[i])+"°":String("OFF")):String("--")):
        actualOk&&positive?temperatureText(actual[i])+"/"+temperatureText(target[i])+"°":String("--");
      rightText(value,186,y,c,1);
      int fill=actualOk&&positive?(int)constrain(actual[i]*1000.0f/target[i],0.0f,1000.0f):0;
      drawProgressBar(21,y+15,165,5,fill,c);
    }
  }else if(finished||failed||idle||!online){
    uint16_t c=finished||idle?ACCENT:printer.state=="FAILED"?RED:ORANGE;
    spr.fillCircle(104,72,25,mix565(c,BG,3));spr.drawCircle(104,72,22,c);
    if(finished){
      for(int i=0;i<3;i++){spr.drawLine(92,71+i,101,80+i,c);spr.drawLine(101,80+i,117,62+i,c);}
    }else if(idle){
      spr.drawRoundRect(92,61,24,22,3,c);spr.drawFastHLine(96,67,16,c);spr.drawFastHLine(96,77,16,c);
    }else {
      spr.drawFastVLine(104,59,15,c);spr.fillCircle(104,81,2,c);
    }
    centerText(finished?"PRINT COMPLETE":failed?(printer.state=="FAILED"?"PRINT FAILED":"PRINT STOPPED"):idle?"READY TO PRINT":"OFFLINE",104,111,c,2);
  }else if(demo80){
    drawDemoModel80();
  }else if(ready){
    // Original proportional thumbnail and filament color.
    for(int y=0;y<91;y++)for(int x=0;x<124;x++)
      spr.drawPixel(42+x,37+y,previewPixels[(y*PreviewCodec::H/91)*PreviewCodec::W+x*PreviewCodec::W/124]);
  }else{
    drawIcon(98,66,ICON_IMAGE,GRAY);
    centerText(active?(previewBusy?"Loading preview":"No thumbnail"):(online?displayState():String("OFFLINE")),104,98,GRAY,2);
  }
  textAt(fitText(!online?String("No printer data"):thermal?String("Temperature control"):idle?String("Waiting for next job"):printer.filename,165,2),15,129,FG,2);
  if(online&&activeTray>=0&&!idle&&!thermal){const TrayView* t=activeTray==254?&externalTray:activeTray<4?&trays[activeTray]:nullptr;
    if(t&&t->hasColor)spr.fillRoundRect(184,135,9,9,2,t->color);}
  // Keep target and actual temperatures distinct. No fabricated measurements.
  uint32_t tempNow901=millis();
  float nt901=visualTemp901(true,true,online,tempNow901),bt901=visualTemp901(false,true,online,tempNow901);
  drawMetric(207,33,105,57,"NOZZLE",temperatureText(visualTemp901(true,false,online,tempNow901)),nt901>=0?temperatureText(nt901)+"°C":String("--"),ICON_NOZZLE,NOZZLE_COLOR);
  drawMetric(207,93,105,57,"BED",temperatureText(visualTemp901(false,false,online,tempNow901)),bt901>=0?temperatureText(bt901)+"°C":String("--"),ICON_BED,BED_COLOR);
  spr.fillRoundRect(8,155,304,53,8,CARD);
  if(active){
    int pct=printer.progress>=0?constrain(printer.progress,0,100):-1;
    textAt(pct<0?String("--%"):String(pct)+"%",15,155,ACCENT,5);
    centerText("TIME LEFT",152,164,GRAY,1);centerText(fitText(online?formatTime(printer.remaining):String("--"),105,2),152,179,FG,2);
    rightText("ETA",305,157,GRAY,1);
    String eta=(active&&printer.state=="RUNNING"&&printer.remaining>=0&&clockReady())?timeText((demo80?demoEpoch80():time(nullptr))+(time_t)printer.remaining*60,"%H:%M"):String("--");
    rightText(eta,305,171,FG,2);
    String info=commandFeedback.length()?fitText(commandFeedback,290,1):(online?String("Layer ")+numberText(printer.layer)+"/"+numberText(printer.totalLayer):String("Waiting for MQTT"));
    textAt(info,15,190,commandFeedback.length()?ORANGE:GRAY,1);
    int bar=animateProgress(pct);
    drawProgressBar(15,202,290,4,bar,ACCENT);
  }else if(thermal){
    shownBar=-1;progressAnimating=false;
    uint16_t c=thermal==TH_HOLD893?ACCENT:ORANGE;
    textAt(thermalStatus893(thermal),15,157,c,2);
    String msg=commandFeedback.length()?commandFeedback:thermal==TH_HEAT893?String("Waiting for target temperature"):
      thermal==TH_COOL893?String("Cooling to new setpoint"):thermal==TH_HOLD893?String("Target temperature reached"):String("Waiting for temperature report");
    textAt(fitText(msg,290,1),15,184,commandFeedback.length()?ORANGE:GRAY,1);
  }else{
    shownBar=-1;progressAnimating=false;
    textAt(!online?"CONNECTION LOST":idle?"STANDBY":finished?((printer.nozzleTarget==0&&printer.nozzle>45&&millis()-printer.nozzleTargetAt<CONTROL_FRESH_MS&&millis()-printer.nozzleAt<CONTROL_FRESH_MS)||(printer.bedTarget==0&&printer.bed>35&&millis()-printer.bedTargetAt<CONTROL_FRESH_MS&&millis()-printer.bedAt<CONTROL_FRESH_MS)?"COOLING":"PRINT FINISHED"):failed?(printer.state=="FAILED"?"PRINT FAILED":"PRINT STOPPED"):displayState(),15,157,printer.state=="FAILED"&&online?RED:!online||failed?ORANGE:ACCENT,2);
    String msg=commandFeedback.length()?commandFeedback:!online?String(networkStage85())+((!wifiUp85||!mainSession85)?" / retry "+String(retryRemaining85())+"s":String("")):idle?String("Ready for the next print"):finished?String("Job completed - check temperature"):failed?String("Check printer / Bambu Handy"):String("Waiting for printer status");
    textAt(fitText(msg,290,1),15,184,GRAY,1);
  }
  if(!demo80&&connectionMode82==CONN82_HYBRID){
    spr.fillRoundRect(8,211,304,20,6,CARD);
    centerText("HYBRID / MONITOR ONLY",160,221,ORANGE,1);pageDots(0);pushFrame();return;
  }
  focusOutline(207,33,105,57,printerEditing&&printerItem==2);
  focusOutline(207,93,105,57,printerEditing&&printerItem==3);
  const char* names[]={online&&printer.light>=0?(printer.light?"Light on":"Light off"):"Light","Speed","Back"};
  UiIcon icons[]={ICON_LIGHT,ICON_GAUGE,ICON_BACK};
  for(int i=0;i<3;i++){
    int x=8+i*103;const int w=98;bool focused=printerEditing&&printerItem==(i==2?4:i);
    uint16_t c=(i==0&&online&&printer.light==1)?ACCENT:FG;
    if(i==0&&!canSend(printer.light==1?LIGHT_OFF:LIGHT_ON))c=GRAY;
    spr.fillRoundRect(x,211,w,20,6,focused?mix565(ACCENT,CARD,3):CARD);
    String label=fitText(names[i],w-23,1);
    int iconX=x+(w-17-visualWidth(label,1))/2;
    drawIcon(iconX,215,icons[i],c);
    textAt(label,iconX+17,214,c,1);focusOutline(x,211,w,20,focused);
  }
  pageDots(0);pushFrame();
}

// Environment chart uses existing 60 samples, no extra history buffers.
void historyChart(int x,int y,int w,int h,const float* values,uint16_t c){
  if(historySize<2){centerText("Collecting samples",x+w/2,y+h/2,GRAY,1);return;}
  float lo=INFINITY,hi=-INFINITY;
  for(int i=0;i<historySize;i++){float v=values[(historyHead+HISTORY_COUNT-historySize+i)%HISTORY_COUNT];if(isfinite(v)){lo=fminf(lo,v);hi=fmaxf(hi,v);}}
  if(!isfinite(lo)){centerText("No sensor data",x+w/2,y+h/2,GRAY,1);return;}
  if(hi-lo<0.1f){hi+=0.5f;lo-=0.5f;}
  for(int i=0;i<3;i++)spr.drawFastHLine(x,y+i*(h-1)/2,w,TRACK);
  int px=0,py=0;bool prev=false;
  for(int i=0;i<historySize;i++){
    float v=values[(historyHead+HISTORY_COUNT-historySize+i)%HISTORY_COUNT];
    if(!isfinite(v)){prev=false;continue;}
    int xx=x+(HISTORY_COUNT-historySize+i)*(w-1)/(HISTORY_COUNT-1),yy=y+h-1-(int)((v-lo)/(hi-lo)*(h-1));
    spr.drawFastVLine(xx,yy,y+h-yy,mix565(c,CARD,2));
    if(prev)spr.drawLine(px,py,xx,yy,c);else spr.drawPixel(xx,yy,c);prev=true;px=xx;py=yy;
  }
  textAt(String(lo,1),x,y+h+2,GRAY,1);rightText(String(hi,1),x+w,y+h+2,GRAY,1);
}
void drawRoomScreen(){
  spr.fillSprite(BG);drawPageHeading("ROOM ENVIRONMENT");
  for(int i=0;i<2;i++){
    int x=8+i*154;uint16_t c=i?BED_COLOR:ORANGE;
    spr.fillRoundRect(x,34,150,192,9,CARD);
    drawIcon(x+12,44,i?ICON_DROP:ICON_ROOM,c);
    textAt(i?"HUMIDITY":"TEMPERATURE",x+29,42,GRAY,1);
    centerText(i?roomRH():roomTemperature(),x+75,77,c,4);
    bool out=envEnabled&&(envAlarm&(i?12:3));
    bool pending=envEnabled&&sensorValid&&!out&&(envCandidate&(i?12:3));
    centerText(!sensorValid?"SENSOR OFFLINE":out?"OUT OF RANGE":pending?"CHECKING RANGE":i?"Relative humidity":"Celsius",x+75,103,(!sensorValid||out||pending)?ORANGE:GRAY,1);
    spr.drawFastHLine(x+12,116,126,TRACK);
    historyChart(x+12,126,126,62,i?rhHistory:tempHistory,c);
    RoomStats87 m=roomStats87(i?rhHistory:tempHistory);
    centerText(m.count?String("AVG ")+String(m.avg,1):String("AVG --"),x+75,215,GRAY,1);
  }
  pageDots(3);pushFrame();
}
// Original procedural 2.5D spool, colored from actual telemetry.
void drawSpool(int cx,int cy,int r,uint16_t color,bool known,bool loaded){
  int ry=r+r/5,depth=max(7,r/2),fx=cx-depth/2,bx=cx+depth/2;
  uint16_t rim=mix565(FG,CARD,4),shadow=mix565(BG,CARD,9),edge=mix565(FG,CARD,6);
  spr.fillEllipse(cx+2,cy+ry-2,r+depth/3,max(3,r/9),shadow);
  spr.fillEllipse(bx,cy,r,ry,rim);
  spr.fillEllipse(bx,cy,r-3,ry-3,CARD);
  uint16_t material=known?color:TRACK;
  int inner=r-r/7,innerY=ry-r/7;
  spr.fillEllipse(bx,cy,inner,innerY,mix565(material,BG,9));
  for(int x=fx;x<=bx;x++){
    int shade=5+10*(x-fx)/max(1,depth);
    spr.drawFastVLine(x,cy-innerY,2*innerY,mix565(material,BG,shade));
  }
  for(int yy=cy-innerY+3;yy<cy+innerY;yy+=max(3,r/9))spr.drawFastHLine(fx,yy,depth+1,mix565(material,BG,8));
  spr.fillEllipse(fx,cy,r,ry,edge);
  spr.fillEllipse(fx,cy,r-3,ry-3,shadow);
  spr.fillEllipse(fx,cy,inner,innerY,material);
  for(int k=max(5,r/4);k<inner;k+=max(4,r/8))spr.drawEllipse(fx,cy,k,k+k/5,mix565(material,material==0?0xFFFF:BG,12));
  spr.fillEllipse(fx,cy,max(4,r/4),max(6,ry/4),rim);
  spr.fillEllipse(fx,cy,max(3,r/7),max(4,ry/7),BG);
  if(loaded){
    float a=millis()/700.0f;int rr=max(4,r/2);
    int px=fx+(int)(cosf(a)*rr),py=cy+(int)(sinf(a)*rr*1.15f);
    spr.fillCircle(px,py,max(1,r/15),mix565(0xFFFF,material,10));
  }
}
void drawAmsScreen(){
  spr.fillSprite(BG);bool online=printerOnline();
  int layout=filamentLayout(online,amsPresent,externalTray.known,activeTray);
  drawPageHeading(layout==1?"AMS LITE":layout==0?"EXTERNAL SPOOL":"FILAMENT");
  if(layout<0){
    spr.fillRoundRect(8,34,304,192,9,CARD);
    drawSpool(160,109,43,TRACK,false,false);
    centerText(online?"Waiting for filament data":"Printer offline",160,188,GRAY,2);
    pageDots(1);pushFrame();return;
  }
  if(layout==0){
    const TrayView& t=externalTray;bool loaded=activeTray==254;
    spr.fillRoundRect(8,34,190,192,9,CARD);spr.fillRoundRect(204,34,108,192,9,CARD);
    drawSpool(103,124,62,t.color,t.hasColor,loaded);
    centerText("EXTERNAL",103,213,GRAY,1);
    textAt("MATERIAL",213,44,GRAY,1);
    textAt(fitText(t.kind.length()?t.kind:String("--"),91,4),213,57,FG,4);
    textAt("COLOR",213,95,GRAY,1);
    if(t.hasColor){
      char hex[8];snprintf(hex,sizeof(hex),"#%06lX",(unsigned long)(t.rgb&0xffffffUL));
      spr.fillRoundRect(213,111,90,32,6,t.color);spr.drawRoundRect(213,111,90,32,6,GRAY);
      textAt(hex,213,149,FG,2);
    }else textAt("--",213,113,GRAY,2);
    spr.drawFastHLine(213,176,90,TRACK);textAt("TOOLHEAD",213,181,GRAY,1);
    const char* status=loaded?"LOADED":activeTray==255?"UNLOADED":activeTray>=0&&activeTray<4?"NOT ACTIVE":"UNKNOWN";
    spr.fillRoundRect(213,198,90,20,5,mix565(loaded?ACCENT:GRAY,CARD,3));
    centerText(fitText(status,84,1),258,208,loaded?ACCENT:GRAY,1);
    pageDots(1);pushFrame();return;
  }
  for(int i=0;i<4;i++){
    int x=8+(i%2)*154,y=34+(i/2)*96;auto& t=trays[i];bool active=activeTray==i&&t.present!=0;
    spr.fillRoundRect(x,y,150,91,8,CARD);focusOutline(x,y,150,91,active);
    drawSpool(x+38,y+43,23,t.color,t.hasColor&&t.present!=0,active);
    textAt(String("A")+String(i+1),x+77,y+8,active?ACCENT:GRAY,2);
    String material=t.present==0?"EMPTY":t.kind.length()?t.kind:String("--");
    textAt(fitText(material,68,2),x+77,y+29,FG,2);
    textAt(active?"LOADED":t.present==1?"AVAILABLE":t.present==0?"EMPTY":"UNKNOWN",x+77,y+51,active?ACCENT:GRAY,1);
    if(t.hasColor&&t.present!=0){char hex[8];snprintf(hex,sizeof(hex),"#%06lX",(unsigned long)(t.rgb&0xffffffUL));textAt(hex,x+77,y+69,GRAY,1);}
  }
  pageDots(1);pushFrame();
}
void sevenDigit(int x,int y,char c,uint16_t color,uint16_t dull){
  static const uint8_t map[]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
  uint8_t mask=c>='0'&&c<='9'?map[c-'0']:c=='-'?0x40:0;
  const int xx[]={7,41,41,7,2,2,7},yy[]={0,5,40,74,40,5,37},ww[]={35,6,6,35,6,6,35},hh[]={6,33,33,6,33,33,6};
  for(int i=0;i<7;i++)spr.fillRoundRect(x+xx[i],y+yy[i],ww[i],hh[i],2,mask&(1<<i)?color:dull);
}
void drawScreensaver(){
  spr.fillSprite(BG);
  // Floating bokeh: deterministic slow drift + soft translucent gradients.
  // All bubbles fit in the sprite, no alpha sprite or image allocation.
  uint32_t tick=millis()/(personal.speed==1?500:personal.speed==3?125:250);
  if(personal.effect!=SAVER_CLEAN)for(int i=0;i<personal.count;i++){
    int radius=9+(i*7)%20;
    int rangeX=SCREEN_W-2*radius-2,rangeY=SCREEN_H-2*radius-2;
    uint32_t p=(tick*(1+i%3)+137*i+59)%(2*rangeX);
    uint32_t q=(tick*(1+(i+1)%3)+83*i+113)%(2*rangeY);
    int x=radius+1+(p<(uint32_t)rangeX?p:2*rangeX-p);
    int y=radius+1+(q<(uint32_t)rangeY?q:2*rangeY-q);
    uint16_t hue=(i%3==0)?(personal.customBubbles?color565(personal.bubbleB):BED_COLOR):(personal.customBubbles?color565(personal.bubbleA):ACCENT);
    if(personal.effect==SAVER_STARS){
      int a=(2+(int)((tick+i*3)%5))*personal.strength/100;
      spr.fillCircle(x,y,1+i%2,mix565(hue,BG,a));
      if(i%4==0){spr.drawFastHLine(x-3,y,7,mix565(hue,BG,max(1,a/2)));spr.drawFastVLine(x,y-3,7,mix565(hue,BG,max(1,a/2)));}
      continue;
    }
    if(personal.effect==SAVER_RINGS){
      int a=max(1,5*personal.strength/100);
      spr.drawCircle(x,y,radius,mix565(hue,BG,a));
      spr.drawCircle(x,y,radius-2,mix565(hue,BG,max(1,a/2)));
      continue;
    }
    // Soft radial falloff with a subtle rim. Draw in RGB565 directly,
    // keeping the maximum opacity low so the clock remains readable.
    int r2=radius*radius;
    for(int dy=-radius;dy<=radius;dy++){
      for(int dx=-radius;dx<=radius;dx++){
        int d2=dx*dx+dy*dy;if(d2>=r2)continue;
        int falloff=(r2-d2)*100/r2;
        int rim=max(0,18-abs(falloff-22));
        int hx=dx+radius/3,hy=dy+radius/3;
        int glint=max(0,12-(hx*hx+hy*hy)*120/r2);
        int a=(falloff*50/100+rim+glint)*personal.strength/100;
        uint16_t bg=spr.readPixel(x+dx,y+dy);
        int r=(((hue>>11)*a+(bg>>11)*(255-a)+127)/255);
        int g=((((hue>>5)&63)*a+((bg>>5)&63)*(255-a)+127)/255);
        int b=(((hue&31)*a+(bg&31)*(255-a)+127)/255);
        spr.drawPixel(x+dx,y+dy,(uint16_t)((r<<11)|(g<<5)|b));
      }
    }
  }
  String hm=clockReady()?currentTimeText("%H:%M"):String("--:--");
  String seconds=(personal.showFlags&SHOW_SECONDS)?(clockReady()?currentTimeText("%S"):String("--")):String("");
  if(hm.length()!=5)hm="--:--";
  if(clockStyle==1){ // flip clock
    for(int i=0;i<2;i++){
      int x=37+i*133;String digits=hm.substring(i*3,i*3+2);
      spr.fillRoundRect(x,32,113,86,9,CARD);
      centerText(digits,x+56,75,FG,8);
      spr.drawFastHLine(x+4,74,105,BG);
    }
    centerText(":",160,73,ACCENT,4);rightText(seconds,307,107,ACCENT,1);
  }else if(clockStyle==2){ // analog
    int cx=160,cy=74,r=55;
    spr.fillCircle(cx,cy,r,CARD);spr.drawCircle(cx,cy,r,TRACK);
    for(int i=0;i<12;i++){
      float a=(i*30-90)*DEG_TO_RAD;
      spr.drawLine(cx+(int)(cosf(a)*(r-10)),cy+(int)(sinf(a)*(r-10)),cx+(int)(cosf(a)*(r-4)),cy+(int)(sinf(a)*(r-4)),i%3==0?ACCENT:GRAY);
    }
    if(clockReady()){
      time_t now=demo80?demoEpoch80():time(nullptr);struct tm tm{};
      if(localtime_r(&now,&tm)){
        float hr=((tm.tm_hour%12+tm.tm_min/60.0f)*30-90)*DEG_TO_RAD;
        float mn=((tm.tm_min+tm.tm_sec/60.0f)*6-90)*DEG_TO_RAD;
        float sc=(tm.tm_sec*6-90)*DEG_TO_RAD;
        for(int n=-1;n<=1;n++){
          spr.drawLine(cx+n,cy,cx+(int)(cosf(hr)*31)+n,cy+(int)(sinf(hr)*31),FG);
          spr.drawLine(cx+n,cy,cx+(int)(cosf(mn)*43)+n,cy+(int)(sinf(mn)*43),FG);
        }
        spr.drawLine(cx,cy,cx+(int)(cosf(sc)*48),cy+(int)(sinf(sc)*48),ACCENT);
        spr.fillCircle(cx,cy,3,ACCENT);
      }
    }else centerText("--",cx,cy,GRAY,2);
    rightText(hm,301,100,FG,2);
  }else if(clockStyle==3){ // geometric retro seven-segment
    uint16_t on=activeTheme==THEME_CUSTOM?ACCENT:activeTheme==THEME_WHITE?ORANGE:0xFE63,dull=mix565(on,BG,1);
    sevenDigit(39,32,hm[0],on,dull);sevenDigit(91,32,hm[1],on,dull);
    spr.fillCircle(160,57,3,on);spr.fillCircle(160,87,3,on);
    sevenDigit(182,32,hm[3],on,dull);sevenDigit(234,32,hm[4],on,dull);
    rightText(seconds,302,116,on,1);
  }else{
    // Accent colon, measured layout preserves spacing in all time values.
    String hh=hm.substring(0,2),mm=hm.substring(3,5);
    int width=visualWidth(hh,8)+visualWidth(":",8)+visualWidth(mm,8);
    int start=(SCREEN_W-width)/2;
    textAt(hh,start,35,FG,8);start+=visualWidth(hh,8);
    textAt(":",start,35,ACCENT,8);start+=visualWidth(":",8);
    textAt(mm,start,35,FG,8);rightText(seconds,302,105,ACCENT,2);
  }
  if(personal.showFlags&SHOW_DATE)centerText(clockReady()?currentTimeText("%a  /  %d %b %Y"):String("Waiting for NTP"),160,141,GRAY,2);
  if(personal.showFlags&(SHOW_DATE|SHOW_PRINT))spr.drawFastHLine(42,151,236,TRACK);
  if((personal.showFlags&SHOW_PRINT)&&printerOnline()&&isPreviewJob(printer.state)){
    spr.fillRoundRect(12,159,296,42,8,CARD);
    spr.fillCircle(23,173,3,ACCENT);
    textAt(fitText(String(printerName),205,2),31,163,FG,2);
    int pct=printer.progress<0?-1:constrain(printer.progress,0,100);
    rightText(pct<0?String("--%"):String(pct)+"%",298,164,ACCENT,2);
    drawProgressBar(22,190,276,5,max(0,pct)*10,ACCENT);
  }
  if(personal.showFlags&SHOW_ROOM){
    drawIcon(44,217,ICON_ROOM,ORANGE);textAt(roomTemperature(),60,213,FG,2);
    drawIcon(180,217,ICON_DROP,BED_COLOR);textAt(roomRH(),198,213,FG,2);
  }
  pushFrame();
}
String speedName(int n){switch(n){case 1:return "Silent";case 2:return "Standard";case 3:return "Sport";case 4:return "Ludicrous";default:return "--";}}
void drawStatusScreen(){
  spr.fillSprite(BG);drawPageHeading("MACHINE STATUS");
  uint64_t total=(uint64_t)stats.done+stats.failed+stats.stopped;int rate=total?(int)((uint64_t)stats.done*100/total):-1;
  const char* labels[]={"COMPLETED","SUCCESS RATE","FAILED / STOP","PRINT HOURS"};
  String vals[]={String(stats.done),rate<0?String("--"):String(rate)+"%",String(stats.failed)+"/"+String(stats.stopped),String((float)stats.seconds/3600.0f,1)};
  for(int i=0;i<4;i++){
    int x=8+(i%2)*154,y=34+(i/2)*48;uint16_t c=i==2?ORANGE:i==3?FG:ACCENT;
    spr.fillRoundRect(x,y,150,44,7,CARD);spr.fillRoundRect(x+6,y+8,3,28,1,c);
    textAt(labels[i],x+15,y+3,GRAY,1);int f=visualWidth(vals[i],4)<=128?4:2;
    textAt(fitText(vals[i],128,f),x+15,y+14,c,f);
  }
  spr.fillRoundRect(8,132,304,94,8,CARD);
  const char* labels2[]={"PRINTER IP","SERIAL","ACCESS","WEB IP"};
  String values[]={String(PRINTER_IP),String(SERIAL_NUMBER),demo80?String("NOT USED"):revealCode?String(ACCESS_CODE):String("********"),demo80||!wifiReady85()?String("OFFLINE"):WiFi.localIP().toString()};
  for(int i=0;i<4;i++){
    int y=136+i*18;textAt(labels2[i],15,y+2,GRAY,1);
    rightText(fitText(values[i],215,2),304,y,i==2&&revealCode?ORANGE:FG,2);
  }
  centerText(demo80?(demoAuto80?"Press EC11: hold scenario":"Press EC11: auto cycle"):connectionMode82==CONN82_HYBRID?"HYBRID | EC11: reveal / hide access":"LAN | EC11: reveal / hide access",160,218,GRAY,1);
  pageDots(2);pushFrame();
}
void drawSettingsScreen(){
  spr.fillSprite(BG);drawPageHeading("SETTINGS");
  const char* names[]={"Theme","Brightness","Auto dim","Night manual","Night schedule","Night start","Night end","Screensaver","Clock style","Auto page cycle","OTA update","Diagnostics","Print history","Analytics","Event log","Quick settings","Auto theme","Printer fleet","Quick start guide","Offline demo","Web QR","Print focus","Favorites","Back"};
  char from[8],to[8];snprintf(from,sizeof(from),"%02u:00",(unsigned)nightStart);snprintf(to,sizeof(to),"%02u:00",(unsigned)nightEnd);
  String values[]={THEME_NAME[activeTheme],String(brightnessPct)+"%",autoDimMinutes?String(autoDimMinutes)+" min":String("Off"),nightMode?"On":"Off",nightAuto?(nightStart==nightEnd?"No window":nightActive()?"Active":"On"):"Off",from,to,saverMinutes?String(saverMinutes)+" min":String("Off"),CLOCK_STYLE_NAME[clockStyle],autoCycle?"On":"Off",otaArmed()?"Armed":otaSlotAvailable()?"Locked":"No slot","Open","Open","Open","Open","Open",autoTheme?"Day / night":"Off","Open","Open","Restart","Open","Open","Open",""};
  int first=settingsEditing?constrain((int)settingsIndex-5,0,SETTINGS_COUNT-6):0;
  for(int i=first;i<first+6;i++){
    int y=34+(i-first)*27;bool focused=settingsEditing&&settingsIndex==i;
    spr.fillRoundRect(8,y,304,24,6,focused?mix565(ACCENT,CARD,2):CARD);focusOutline(8,y,304,24,focused);
    textAt(names[i],17,y+2,FG,2);rightText(values[i],304,y+2,ACCENT,2);
  }
  if(otaArmed()){
    centerText(String("OTA CODE: ")+otaCode,160,206,ORANGE,2);centerText("Open Web / Firmware update",160,222,GRAY,1);
  }else{
    centerText(commandFeedback.length()?fitText(commandFeedback,300,1):String(settingsEditing?"Rotate to select   /   Press to change":"Press EC11 to edit"),160,205,commandFeedback.length()?ORANGE:GRAY,1);
    centerText(settingsEditing?String(settingsIndex+1)+"/"+String(SETTINGS_COUNT)+"  |  Hold EC11: home":String("Hold EC11: home"),160,222,GRAY,1);
  }
  pageDots(4);pushFrame();
}
void drawAnalyticsScreen(){
  spr.fillSprite(BG);drawPageHeading("PRINT ANALYTICS");
  const char* periods[]={"LAST 7 DAYS","LAST 30 DAYS","ALL TRACKED"};
  centerText(periods[analyticsPeriod],160,40,ACCENT,2);
  PeriodMetrics m=periodMetrics(analyticsPeriod);
  bool known=analyticsPeriod==2||clockReady();
  const char* labels[]={"COMPLETED","SUCCESS RATE","RUNNING TIME","LONGEST KNOWN"};
  String vals[]={known?String(m.done):String("--"),known?successRate(m):String("--"),known?observedDuration(m.seconds):String("--"),known&&m.longest?observedDuration(m.longest):String("--")};
  for(int i=0;i<4;i++){
    int x=8+(i%2)*154,y=53+(i/2)*58;
    spr.fillRoundRect(x,y,150,53,7,CARD);
    textAt(labels[i],x+8,y+5,GRAY,1);
    int font=i<2?4:2;
    centerText(fitText(vals[i],134,font),x+75,y+32,i==0?ACCENT:FG,font);
  }
  textAt("Failed",13,173,GRAY,2);rightText(known?String(m.failed):String("--"),148,173,ORANGE,2);
  textAt("Stopped",171,173,GRAY,2);rightText(known?String(m.stopped):String("--"),305,173,ORANGE,2);
  centerText("Local observations only",160,201,GRAY,1);
  centerText("Rotate: period   Press: back",160,222,GRAY,1);pushFrame();
}
void quickAction(){
  if(quickIndex==5){screenPage=PAGE_SETTINGS;settingsEditing=true;settingsIndex=15;return;}
  if(otaArmed()||otaWriting){showFeedback("OTA active - try later");return;}
  switch(quickIndex){
    case 0: {
      Preferences p;bool next=!stripEnabled;bool ok=p.begin(NVS_NAMESPACE,false);
      if(ok){ok=p.putBool("strip_on",next)>0;p.end();}
      if(ok){stripEnabled=next;stripPreview=-1;showFeedback(next?"External LED on":"External LED off");}else showFeedback("LED save failed");
      break;
    }
    case 1: nightMode=!nightMode;markUiEdited();break;
    case 2: brightnessPct=brightnessPct>=100?10:brightnessPct+10;markUiEdited();break;
    case 3: manualSaver=true;screenPage=PAGE_PRINTER;printerEditing=false;settingsEditing=false;break;
    case 4: if(mqtt.connected()&&millis()-lastRequest>=3000){requestStatus();showFeedback("Status requested");}else showFeedback("Wait / MQTT offline");break;
  }
}
void drawQuickSettings(){
  spr.fillSprite(BG);drawPageHeading("QUICK SETTINGS");
  const char* names[]={"External LED","Night manual","Brightness","Clock now","Refresh status","Back"};
  String values[]={stripEnabled?"On":"Off",nightMode?"On":"Off",String(brightnessPct)+"%","Open","Request",""};
  for(int i=0;i<6;i++){int y=34+i*27;bool focus=quickIndex==i;spr.fillRoundRect(8,y,304,24,6,focus?mix565(ACCENT,CARD,2):CARD);focusOutline(8,y,304,24,focus);textAt(names[i],17,y+2,FG,2);rightText(values[i],304,y+2,ACCENT,2);}
  centerText(commandFeedback.length()?fitText(commandFeedback,300,1):String("Rotate / press to change"),160,205,GRAY,1);
  centerText("Hold EC11: home",160,222,GRAY,1);pushFrame();
}
void drawEventLog(){
  spr.fillSprite(BG);drawPageHeading("EVENT LOG");
  if(!events.count){centerText("No events yet",160,110,GRAY,2);centerText("Press EC11: back",160,222,GRAY,1);pushFrame();return;}
  if(eventIndex>=events.count)eventIndex=events.count-1;
  int first=constrain((int)eventIndex-2,0,max(0,(int)events.count-5));
  for(int i=first;i<min(first+5,(int)events.count);i++){
    const EventRecord& e=eventAt(i);int y=34+(i-first)*33;bool focus=i==eventIndex;
    uint16_t col=(e.type==EV_WARNING||e.type==EV_OFFLINE||e.type==EV_ROOM_WARN||e.type==EV_COMMAND_UNKNOWN||e.type==EV_COMMAND_FAILED)?ORANGE:ACCENT;
    spr.fillRoundRect(8,y,304,30,5,focus?mix565(ACCENT,CARD,2):CARD);focusOutline(8,y,304,30,focus);
    spr.fillCircle(16,y+9,3,col);textAt(fitText(eventName(e.type),165,2),24,y,FG,2);
    rightText(fitText(eventTime(e),105,1),304,y+2,GRAY,1);
    String detail=e.detail;if(e.progress>=0&&e.type!=EV_MILESTONE)detail+="  "+String((int)e.progress)+"%";
    textAt(fitText(detail,275,1),24,y+17,GRAY,1);
  }
  centerText(String(eventIndex+1)+"/"+String(events.count)+"   "+(eventDirty?"Pending save":"Saved"),160,207,GRAY,1);
  centerText("Rotate: events   Press: back",160,224,GRAY,1);pushFrame();
}
void drawDiagnostics(){
  if(diagnosticsPage==3){
    spr.fillSprite(BG);drawPageHeading("NETWORK RECOVERY");
    const char* labels[]={"Link stage","Web IP","Wi-Fi losses","MQTT session losses","Silent MQTT resets","IP changes","Next reconnect"};
    String vals[]={String(networkStage85()),wifiReady85()?WiFi.localIP().toString():String("--"),
      String(wifiLosses85),String(mqttLosses85),String(silentResets85),String(ipChanges85),
      (!wifiUp85||!mainSession85)?String(retryRemaining85())+" s":String("--")};
    for(int i=0;i<7;i++){int y=34+i*24;spr.fillRoundRect(8,y,304,21,5,CARD);textAt(labels[i],15,y+4,GRAY,1);rightText(fitText(vals[i],176,2),304,y+1,i==0?ACCENT:FG,2);}
    centerText(fitText(String(networkCause85),300,1),160,210,GRAY,1);
    centerText("Rotate: page 4/4   Press: Back",160,227,GRAY,1);pushFrame();return;
  }
  if(diagnosticsPage==2){
    spr.fillSprite(BG);drawPageHeading("LINK RELIABILITY");
    const char* labels[]={"Live observations","Offline observations","Not classified","Availability","Telemetry losses","Telegram sent / failed","Telegram dropped / muted"};
    String vals[]={observedDuration(linkHealth.liveMs/1000),observedDuration(linkHealth.offlineMs/1000),observedDuration(linkHealth.gapMs/1000),availabilityText(),String(linkHealth.losses),String(noticeSent)+"/"+String(noticeFailed),String(noticeDropped)+"/"+String(noticeMuted)};
    for(int i=0;i<7;i++){int y=34+i*24;spr.fillRoundRect(8,y,304,21,5,CARD);textAt(labels[i],15,y+4,GRAY,1);rightText(fitText(vals[i],158,2),304,y+1,FG,2);}
    centerText("Session only / observed intervals",160,210,GRAY,1);centerText("Rotate: page 3/4   Press: Back",160,227,GRAY,1);pushFrame();return;
  }
  if(diagnosticsPage){
    spr.fillSprite(BG);drawPageHeading("RESOURCE DIAGNOSTICS");
    const char* labels[]={"Min internal / block","Min PSRAM","Worst loop gap","Worst MQTT connect","Wi-Fi / MQTT retries","Reset reason","WS2812 estimate"};
    String vals[]={String(minInternal/1024)+"/"+String(minContiguous/1024)+" KB",String(minPsram/1024)+" KB",String(worstLoopGap)+" ms",String(worstMqttConnect)+" ms",String(wifiAttempts)+"/"+String(mqttAttempts),resetReasonText(),stripReady?String(stripEstimatedMa)+" mA":String("Off / waiting")};
    for(int i=0;i<7;i++){int y=34+i*24;spr.fillRoundRect(8,y,304,21,5,CARD);textAt(labels[i],15,y+4,GRAY,1);rightText(fitText(vals[i],165,2),304,y+1,FG,2);}
    centerText("Sampled since startup",160,210,GRAY,1);centerText("Rotate: page 2/4   Press: Back",160,227,GRAY,1);pushFrame();return;
  }
  spr.fillSprite(BG);drawPageHeading("DEVICE DIAGNOSTICS");
  const char* labels[]={"Wi-Fi / RSSI","MQTT / report","RAM free / largest","PSRAM free","App / OTA slot","SHT41 / Telegram","Uptime"};
  String vals[]={
    WiFi.status()==WL_CONNECTED?String(WiFi.RSSI())+" dBm":String("Offline"),
    printerOnline()?String("Live / ")+String((millis()-lastReport)/1000)+"s":String("Offline / stale"),
    String(ESP.getFreeHeap()/1024)+"/"+String(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024)+" KB",
    String(ESP.getFreePsram()/1024)+" KB",
    String(ESP.getSketchSize()/1024)+"/"+String(otaSlotBytes()/1024)+" KB",
    String(sensorValid?"OK":"--")+"/"+String(telegramBusy?"Busy":telegramEnabled?"On":"Off"),
    String((unsigned long)(uptime80Ms/3600000ULL))+"h "+String((unsigned long)(uptime80Ms/60000ULL%60))+"m"
  };
  for(int i=0;i<7;i++){
    int y=34+i*24;
    spr.fillRoundRect(8,y,304,21,5,CARD);
    textAt(labels[i],15,y+4,GRAY,1);rightText(fitText(vals[i],168,2),304,y+1,FG,2);
  }
  centerText(fitText(otaBlockReason(),300,1),160,210,otaSlotAvailable()?GRAY:ORANGE,1);
  centerText("Rotate: page 1/4   Press: Back",160,227,GRAY,1);pushFrame();
}
void drawAlertScreen(){
  if(alertKind==ALERT_HMS||terminalAlert861(alertKind)){
    bool failed=alertKind==ALERT_FAIL,stopped=alertKind==ALERT_STOP;
    uint16_t c=failed?RED:ORANGE;
    const char* title=failed?"PRINT FAILED":stopped?"PRINT STOPPED":"PRINTER WARNING";
    spr.fillSprite(BG);spr.fillRoundRect(8,8,304,224,12,CARD);
    spr.fillRoundRect(8,8,304,49,12,mix565(c,CARD,3));
    spr.fillRect(8,43,304,14,mix565(c,CARD,3));
    spr.fillCircle(31,32,13,mix565(c,CARD,5));spr.drawCircle(31,32,11,c);
    if(failed){for(int i=0;i<2;i++){spr.drawLine(26,27+i,36,37+i,c);spr.drawLine(36,27+i,26,37+i,c);}}
    else if(stopped)spr.fillRoundRect(26,27,10,10,1,c);
    else{spr.drawFastVLine(31,23,11,c);spr.fillCircle(31,38,1,c);}
    textAt(fitText(title,252,4),51,18,c,4);
    String job=String(alertDetail861.job);if(!job.length()||job=="--")job=String(printerName);
    textAt(fitText(job,284,2),18,63,FG,2);
    String context=alertDetail861.progress>=0?String("Progress: ")+String(constrain(alertDetail861.progress,0,100))+"%":String("Progress: --");
    textAt(context,18,86,GRAY,1);
    rightText("REPORTED CODES",302,86,GRAY,1);
    const AlertDetail861& d=alertDetail861;
    int y=103;
    if(d.printError){
      spr.fillRoundRect(16,y,288,28,6,BG);textAt("PRINT",24,y+8,GRAY,1);
      rightText(printErrorCode861(d.printError),294,y+5,c,2);y+=32;
    }
    for(uint8_t i=0;i<d.count;i++){
      spr.fillRoundRect(16,y,288,28,6,BG);textAt(String("HMS ")+String(i+1),24,y+8,GRAY,1);
      rightText(hmsCode(d.hms[i].attr,d.hms[i].code),294,y+5,FG,2);y+=32;
    }
    if(!d.printError&&!d.count){
      spr.fillRoundRect(16,105,288,79,8,BG);
      centerText("No error code reported",160,132,FG,2);
      centerText("Check printer / Bambu Handy",160,157,GRAY,1);
    }else if(d.total>d.count)centerText(String("+")+String(d.total-d.count)+" more HMS",160,204,GRAY,1);
    else centerText("Check printer / Bambu Handy",160,204,GRAY,1);
    centerText("Press any key to dismiss",160,221,GRAY,1);pushFrame();return;
  }
  if(alertKind==ALERT_FINISH&&summaryAlertSeq&&summaryAlertSeq==jobSequence()&&stats.count){
    const PrintRecord& r=stats.history[(stats.head+PRINT_HISTORY_MAX-1)%PRINT_HISTORY_MAX];
    spr.fillSprite(BG);spr.fillRoundRect(8,8,304,222,10,CARD);
    spr.fillCircle(26,25,10,ACCENT);spr.drawLine(21,25,25,29,CARD);spr.drawLine(25,29,32,21,CARD);
    textAt("PRINT COMPLETE",44,16,ACCENT,2);
    textAt(fitText(String(r.name),282,2),18,42,FG,2);
    spr.drawFastHLine(18,64,284,TRACK);
    const char* labels[]={"OBSERVED RUN","FINISHED AT","LAYERS","TOTAL COMPLETED"};
    bool layers=printerOnline()&&printer.state=="FINISH"&&printer.layer>=0&&printer.totalLayer>0;
    String vals[]={observedDuration(r.seconds),r.ended?timeText((time_t)r.ended,"%H:%M  %d/%m"):String("--"),layers?String(printer.layer)+"/"+String(printer.totalLayer):String("--"),String(stats.done)};
    for(int i=0;i<4;i++){
      int x=16+(i%2)*146,y=72+(i/2)*54;
      spr.fillRoundRect(x,y,140,48,6,BG);
      textAt(labels[i],x+7,y+3,GRAY,1);
      textAt(fitText(vals[i],126,2),x+7,y+20,i==3?ACCENT:FG,2);
    }
    centerText("Print time observed by monitor",160,191,GRAY,1);
    centerText("Press any key to dismiss",160,215,GRAY,1);pushFrame();return;
  }
  spr.fillSprite(BG);
  bool done=alertKind==ALERT_FINISH;uint16_t c=done?ACCENT:ORANGE;
  spr.fillRoundRect(10,10,300,220,12,CARD);
  int pulse=(millis()/350)%4;int strength=done?12:8+pulse;
  spr.drawRoundRect(10,10,300,220,12,mix565(c,CARD,strength));
  spr.fillCircle(160,65,31,mix565(c,CARD,3));spr.drawCircle(160,65,27,c);
  if(done){for(int n=0;n<3;n++){spr.drawLine(147,65+n,157,75+n,c);spr.drawLine(157,75+n,175,54+n,c);}}
  else {spr.drawLine(160,48,144,78,c);spr.drawLine(144,78,176,78,c);spr.drawLine(176,78,160,48,c);spr.drawFastVLine(160,58,11,c);spr.fillCircle(160,73,1,c);}
  const char* title=done?"PRINT COMPLETE":alertKind==ALERT_PAUSE?"PRINT PAUSED":"PRINTER OFFLINE";
  centerText(fitText(title,282,4),160,120,c,4);centerText(fitText(String(printerName),275,2),160,151,FG,2);
  centerText(alertKind==ALERT_HMS?"Check printer / Bambu Handy":"Check printer status",160,177,GRAY,2);
  centerText("Press any key to dismiss",160,209,GRAY,1);pushFrame();
}
void drawTemperatureScreen(){
  spr.fillSprite(BG);drawPageHeading(editNozzle?"NOZZLE CONTROL":"BED CONTROL");
  uint16_t c=editNozzle?NOZZLE_COLOR:BED_COLOR;
  spr.fillRoundRect(8,34,304,52,8,CARD);
  textAt("ACTUAL",18,41,GRAY,1);textAt("PRINTER TARGET",173,41,GRAY,1);
  String actual=temperatureText(visualTemp901(editNozzle,false,printerOnline(),millis()));
  textAt(actual+"°C",18,55,c,4);
  textAt(String(temperatureBase)+"°C",173,55,FG,4);
  spr.fillRoundRect(8,92,304,87,8,CARD);
  centerText("NEW TARGET",160,106,GRAY,1);
  centerText(String(temperatureDraft)+"°C",160,138,c,4);
  centerText("Rotate EC11 / 5 C steps",160,164,GRAY,1);
  spr.fillRoundRect(8,187,304,32,7,mix565(c,CARD,3));
  centerText("Press EC11 to apply",160,203,c,2);
  centerText("Hold EC11: cancel / home",160,230,GRAY,1);pushFrame();
}
void drawPrintHistory(){
  spr.fillSprite(BG);drawPageHeading("PRINT HISTORY");
  if(!stats.count){centerText("No observed print history",160,105,GRAY,2);}
  else{
    int index=constrain(historyIndex,0,(int)stats.count-1);
    const PrintRecord& rec=stats.history[(stats.head+PRINT_HISTORY_MAX-1-index)%PRINT_HISTORY_MAX];
    uint16_t c=rec.outcome==1?ACCENT:ORANGE;
    spr.fillRoundRect(8,34,304,172,8,CARD);
    textAt(String(index+1)+"/"+String(stats.count),17,41,GRAY,1);
    rightText(outcomeName(rec.outcome),303,41,c,2);
    textAt("FILE",17,70,GRAY,1);
    textAt(fitText(String(rec.name),284,2),17,84,FG,2);
    const Job87* j=detailJob87(index);
    textAt(j?"OBSERVED PRINTING":"OBSERVED RUNNING",17,115,GRAY,1);
    uint32_t seconds=j?j->seconds[3]:rec.seconds;
    textAt(observedDuration(seconds),17,129,c,4);
    if(j){rightText("PROGRESS",303,115,GRAY,1);rightText(j->progress>=0?String(j->progress)+"%":String("--"),303,129,FG,4);}
    textAt("FINISHED",17,163,GRAY,1);
    textAt(rec.ended?timeText((time_t)rec.ended,"%d %b %Y  %H:%M"):String("Time unknown"),17,177,FG,2);
  }
  centerText("Rotate: history  /  Press: back",160,226,GRAY,1);pushFrame();
}
void drawControlScreen(){
  spr.fillSprite(BG);drawPageHeading("PRINT SPEED");
  for(int i=0;i<5;i++){
    int y=34+i*32;PrintAction a=i==4?PRINT_NONE:static_cast<PrintAction>((int)SPEED_SILENT+i);
    bool selected=i==menuIndex;bool current=printerOnline()&&printer.speedLevel==i+1&&i<4;
    spr.fillRoundRect(8,y,304,28,7,selected?mix565(ACCENT,CARD,3):CARD);focusOutline(8,y,304,28,selected);
    textAt(actionLabel(a),17,y+5,a==PRINT_NONE||canSend(a)||current?FG:GRAY,2);
    if(current)rightText("ACTIVE",303,y+7,ACCENT,1);
  }
  String fans=printerOnline()?String("Fans ")+numberText(printer.partFan)+"% / "+numberText(printer.hotendFan)+"%":String("Offline");
  centerText(fitText(commandFeedback.length()?commandFeedback:fans,300,2),160,214,GRAY,2);pushFrame();
}
void drawActivePage(){
  if(!spriteReady)return;
  if(alertKind!=ALERT_NONE){drawAlertScreen();return;}
  if(saverActive){drawScreensaver();return;}
  switch(screenPage){
    case PAGE_PRINTER:drawDashboard();break;
    case PAGE_AMS:drawAmsScreen();break;
    case PAGE_STATUS:drawStatusScreen();break;
    case PAGE_ROOM:drawRoomScreen();break;
    case PAGE_SETTINGS:drawSettingsScreen();break;
    case PAGE_CONTROL:drawControlScreen();break;
    case PAGE_DIAGNOSTICS:drawDiagnostics();break;
    case PAGE_TEMPERATURE:drawTemperatureScreen();break;
    case PAGE_HISTORY:drawPrintHistory();break;
    case PAGE_ANALYTICS:drawAnalyticsScreen();break;
    case PAGE_EVENTS:drawEventLog();break;
    case PAGE_QUICK:drawQuickSettings();break;
    case PAGE_FLEET:drawFleet75();break;
    case PAGE_GUIDE80:drawGuide80();break;
    case PAGE_DEMO_ENTRY80:drawDemoEntry80();break;
    case PAGE_QR83:drawQr83();break;
    case PAGE_FOCUS83:drawFocus83();break;
    case PAGE_FAV83:drawFavorites83();break;
  }
}

void drawSetupScreen(const String& reason) {
  String ip = WiFi.softAPIP().toString();
  if (!spriteReady) {
    tft.fillScreen(BG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(FG, BG);
    tft.drawString("DEVICE SETUP", 10, 10, 2);
    tft.drawString(AP_NAME, 10, 35, 2);
    tft.drawString(String("Password: ") + apPassword, 10, 60, 2);
    tft.drawString(ip, 10, 85, 2);
    return;
  }
  spr.fillSprite(BG);
  centerText("PRINTDECK SETUP", 160, 20, GREEN, 4);
  // Draw a simple Wi-Fi icon using line segments; no special arc API required.
  for (int r = 11; r <= 33; r += 11) {
    for (int a = 225; a < 315; a += 3) {
      float a1 = a * DEG_TO_RAD, a2 = (a+3) * DEG_TO_RAD;
      spr.drawLine(160 + r*cos(a1), 91 + r*sin(a1),
                   160 + r*cos(a2), 91 + r*sin(a2), GREEN);
    }
  }
  spr.fillCircle(160, 91, 3, GREEN);
  centerText("CONNECT TO WI-FI", 160, 108, GRAY, 2);
  centerText(AP_NAME, 160, 132, FG, 4);
  centerText(String("Password: ") + apPassword, 160, 154, GRAY, 2);
  spr.fillRoundRect(25, 167, 270, 49, 6, CARD);
  centerText("OPEN IN YOUR BROWSER", 160, 177, GRAY, 1);
  centerText(ip, 160, 199, GREEN, 4);
  centerText(fitText(reason, 305, 2), 160, 230, ORANGE, 2);
  pushFrame();
}

