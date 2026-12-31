// ---- Theme, backlight and history ----
bool validDim(uint8_t n) { return n == 0 || n == 1 || n == 3 || n == 5 || n == 10; }
bool inNightWindow(int hour,int start,int end) {
  return start!=end && (start<end ? hour>=start&&hour<end : hour>=start||hour<end);
}
bool nightActive() {
  if(nightMode) return true;
  if(!nightAuto||!clockReady()) return false;
  time_t now=time(nullptr); struct tm local;
  return localtime_r(&now,&local)&&inNightWindow(local.tm_hour,nightStart,nightEnd);
}
uint8_t nextMinutes(uint8_t n) { return n==0?1:n==1?3:n==3?5:n==5?10:0; }
uint16_t color565(uint32_t c){return rgb65((c>>16)&255,(c>>8)&255,c&255);}
float linearChannel(float v){return v<=0.04045f?v/12.92f:powf((v+0.055f)/1.055f,2.4f);}
float luminance565(uint16_t c){
  return .2126f*linearChannel((c>>11)/31.0f)+.7152f*linearChannel(((c>>5)&63)/63.0f)+.0722f*linearChannel((c&31)/31.0f);
}
float contrast565(uint16_t a,uint16_t b){
  float x=luminance565(a),y=luminance565(b);return (max(x,y)+.05f)/(min(x,y)+.05f);
}
float paletteContrast(uint16_t color,uint16_t bg,uint16_t card){
  return min(contrast565(color,bg),contrast565(color,card));
}
uint16_t personalForeground(uint16_t bg,uint16_t card){
  return paletteContrast(0,bg,card)>=paletteContrast(0xffff,bg,card)?0:0xffff;
}
bool validPersonal(const PersonalStyle& p){
  if(p.magic!=PERSONAL_MAGIC||p.effect>=SAVER_EFFECT_COUNT||p.count<4||p.count>14||p.speed<1||p.speed>3||
    p.strength<25||p.strength>100||p.customBubbles>1||p.showFlags>15||p.bootStyle>2||
    p.bubbleA>0xffffffUL||p.bubbleB>0xffffffUL||!p.brand[0]||p.brand[24]!=0)return false;
  for(int i=0;p.brand[i];i++)if((uint8_t)p.brand[i]<32||(uint8_t)p.brand[i]>126)return false;
  for(uint32_t c:p.colors)if(c>0xffffffUL)return false;
  uint16_t bg=color565(p.colors[0]),card=color565(p.colors[1]),fg=personalForeground(bg,card);
  if(paletteContrast(fg,bg,card)<4.5f)return false;
  for(int i=2;i<5;i++)if(paletteContrast(color565(p.colors[i]),bg,card)<4.5f)return false;
  return true;
}
void loadPersonal(){
  PersonalStyle loaded{};Preferences p;
  if(p.begin(NVS_NAMESPACE,true)){if(p.getBytesLength("personal72")==sizeof(loaded))p.getBytes("personal72",&loaded,sizeof(loaded));p.end();}
  personal=validPersonal(loaded)?loaded:defaultPersonal;
  if(!strcmp(personal.brand,"BAMBU MONITOR"))strcpy(personal.brand,"PRINTDECK"); // migrate only legacy default
}
bool savePersonal(const PersonalStyle& v){
  if(!validPersonal(v))return false;
  Preferences p;if(!p.begin(NVS_NAMESPACE,false))return false;
  bool ok=p.putBytes("personal72",&v,sizeof(v))==sizeof(v);p.end();if(ok)personal=v;return ok;
}
uint16_t readableColor(uint16_t candidate){
  return paletteContrast(candidate,BG,CARD)>=4.5f?candidate:FG;
}
uint8_t effectiveTheme(){
  if(!autoTheme)return uiTheme<THEME_COUNT?uiTheme:0;
  if(nightMode)return 0;
  if(!clockReady())return uiTheme<THEME_COUNT?uiTheme:0;
  time_t now=time(nullptr);struct tm local{};
  if(!localtime_r(&now,&local))return uiTheme<THEME_COUNT?uiTheme:0;
  return inNightWindow(local.tm_hour,nightStart,nightEnd)?0:THEME_WHITE;
}
void applyTheme() {
  if (uiTheme >= THEME_COUNT) uiTheme = 0;
  activeTheme=effectiveTheme();
  BG=THEME_BG[activeTheme];CARD=THEME_CARD[activeTheme];ACCENT=THEME_ACCENT[activeTheme];
  bool white=activeTheme==THEME_WHITE;themeLight=white;
  FG=white?rgb65(24,33,47):0xFFFF;
  GRAY=white?rgb65(71,85,105):0x9D34;
  ORANGE=white?rgb65(165,70,12):0xFD20;
  RED=white?rgb65(177,30,52):0xF800;
  GREEN=white?rgb65(0,111,82):0x07F0;
  TRACK=white?rgb65(187,199,211):0x31A6;
  NOZZLE_COLOR=white?rgb65(111,48,171):0xC43F;
  BED_COLOR=white?rgb65(8,88,167):0x3DFF;
  if(activeTheme==THEME_CUSTOM){
    BG=color565(personal.colors[0]);CARD=color565(personal.colors[1]);ACCENT=color565(personal.colors[2]);
    FG=personalForeground(BG,CARD);themeLight=FG==0;
    GRAY=readableColor(mix565(FG,BG,11));
    ORANGE=readableColor(themeLight?rgb65(165,70,12):rgb65(255,183,77));
    RED=readableColor(themeLight?rgb65(177,30,52):rgb65(255,105,120));
    GREEN=readableColor(themeLight?rgb65(0,111,82):rgb65(66,224,173));
    TRACK=mix565(FG,BG,4);NOZZLE_COLOR=color565(personal.colors[3]);BED_COLOR=color565(personal.colors[4]);
  }
  uiDirty = true;
}
void loadUiSettings() {
  loadPersonal();
  Preferences p;
  if (p.begin(NVS_NAMESPACE, true)) {
    uiTheme=p.getUChar("ui_theme65",0);autoTheme=p.getBool("ui_autotheme",false);clockStyle=p.getUChar("ui_clock",0);
    brightnessPct = p.getUChar("ui_bright", 100);
    autoDimMinutes = p.getUChar("ui_dim", 5);
    nightMode = p.getBool("ui_night", false);
    nightAuto=p.getBool("ui_nauto",true); nightStart=p.getUChar("ui_nstart",22);
    nightEnd=p.getUChar("ui_nend",7); saverMinutes=p.getUChar("ui_saver",3);
    autoCycle=p.getBool("ui_cycle",false);
    p.end();
  }
  if (uiTheme >= THEME_COUNT) uiTheme = 0;
  if (brightnessPct < 10 || brightnessPct > 100 || brightnessPct % 10 != 0) brightnessPct = 100;
  if (!validDim(autoDimMinutes)) autoDimMinutes = 5;
  if(nightStart>23)nightStart=22;
  if(nightEnd>23)nightEnd=7;
  if(!validDim(saverMinutes))saverMinutes=3;
  if(clockStyle>3)clockStyle=0;
  applyTheme();
}
bool validAuto86(const Auto86& v){
  return v.magic==AUTO86_MAGIC&&v.startMin<1440&&v.endMin<1440&&v.idleOffMin<=120&&
    v.envHoldSec>=15&&v.envHoldSec<=300&&(v.envRepeatMin==0||(v.envRepeatMin>=15&&v.envRepeatMin<=240))&&
    v.schedule<=1&&v.quietPct<=50&&v.keepAwake<=1&&!v.reserved;
}
void loadAuto86(){
  Preferences p;Auto86 v=defaultAuto86;
  if(p.begin(NVS_NAMESPACE,true)){
    if(p.getBytesLength("auto86")==sizeof(v))p.getBytes("auto86",&v,sizeof(v));p.end();
  }
  auto86=validAuto86(v)?v:defaultAuto86;
}
bool saveAuto86(const Auto86& v){
  if(!validAuto86(v))return false;Preferences p;
  if(!p.begin(NVS_NAMESPACE,false))return false;
  bool ok=p.putBytes("auto86",&v,sizeof(v))==sizeof(v);p.end();
  if(ok){auto86=v;idleTracked86=false;envCandidateAt=envLastNotice86=millis();uiDirty=true;}
  return ok;
}
// Minute precision. Equal endpoints disable the scheduled cap, including at midnight.
bool minuteWindow86(int minute,int start,int end){
  return start!=end&&(start<end?(minute>=start&&minute<end):(minute>=start||minute<end));
}
bool parseTime86(const char* text,uint16_t& minute){
  if(!text||strlen(text)!=5||text[2]!=':')return false;
  for(int i=0;i<5;i++)if(i!=2&&(text[i]<'0'||text[i]>'9'))return false;
  int h=(text[0]-'0')*10+text[1]-'0',m=(text[3]-'0')*10+text[4]-'0';
  if(h>=24||m>=60)return false;minute=h*60+m;return true;
}
String timeField86(uint16_t minute){
  char t[8];snprintf(t,sizeof(t),"%02u:%02u",(unsigned)(minute/60),(unsigned)(minute%60));return String(t);
}
bool quietLedNow86(){
  if(demo80||!auto86.schedule||!clockReady())return false;
  time_t now=time(nullptr);struct tm local{};
  return localtime_r(&now,&local)&&minuteWindow86(local.tm_hour*60+local.tm_min,auto86.startMin,auto86.endMin);
}
bool keepAwake86(){
  return !demo80&&auto86.keepAwake&&printerOnline()&&stateSeen&&millis()-lastStateReport<STALE_MS&&
    (isPreviewJob(printer.state)||printer.state=="PREPARING");
}
void loadAutomationSettings(){
  if(!demo80)loadAuto86();
  Preferences p;
  if(!p.begin(NVS_NAMESPACE,true))return;
  stripEnabled=p.getBool("strip_on",false);stripCount=p.getUChar("strip_n",10);stripBrightness=p.getUChar("strip_pct",25);
  quietEnabled=p.getBool("quiet_on",false);quietStart=p.getUChar("quiet_start",22);quietEnd=p.getUChar("quiet_end",7);
  envEnabled=p.getBool("env_on",false);envTMin=p.getInt("env_tmin",15);envTMax=p.getInt("env_tmax",35);
  envHMin=p.getInt("env_hmin",20);envHMax=p.getInt("env_hmax",75);p.end();
  if(stripCount<4||stripCount>STRIP_MAX)stripCount=10;
  if(stripBrightness<5||stripBrightness>50)stripBrightness=25;
  if(quietStart>23)quietStart=22;if(quietEnd>23)quietEnd=7;
  if(envTMin<0||envTMax>60||envTMin+2>envTMax){envTMin=15;envTMax=35;}
  if(envHMin<0||envHMax>100||envHMin+4>envHMax){envHMin=20;envHMax=75;}
}
void markUiEdited() { if(!demo80){uiSavePending=true;uiSaveRetry89=false;} lastUiEdit=millis();uiDirty=true; }
void touchUi() { lastActivity = millis(); }
void beginBacklight() {
#ifdef TFT_BL
  #if ESP_ARDUINO_VERSION_MAJOR >= 3
    backlightReady = ledcAttach(TFT_BL, 5000, 8);
  #else
    ledcSetup(7, 5000, 8);
    ledcAttachPin(TFT_BL, 7);
    backlightReady = true;
  #endif
  if (!backlightReady) {
    pinMode(TFT_BL, OUTPUT);
    #ifdef TFT_BACKLIGHT_ON
    digitalWrite(TFT_BL, TFT_BACKLIGHT_ON);
    #else
    digitalWrite(TFT_BL, HIGH);
    #endif
    Serial.println("Backlight PWM unavailable; fixed brightness");
  }
#endif
  touchUi();
}
void serviceUiSettings() {
  static uint32_t themeTick=0;
  if(millis()-themeTick>=1000){themeTick=millis();if(activeTheme!=effectiveTheme())applyTheme();}
  // Keep pending edits on NVS failure; retry slowly, not on every loop.
  if (!demo80 && uiSavePending && millis()-lastUiEdit >= (uiSaveRetry89?15000UL:1000UL)) {
    Preferences p;
    bool ok=p.begin(NVS_NAMESPACE,false);
    if(ok){
      ok &= p.putUChar("ui_theme65",uiTheme)==1;
      ok &= p.putBool("ui_autotheme",autoTheme)==1;
      ok &= p.putUChar("ui_clock",clockStyle)==1;
      ok &= p.putUChar("ui_bright",brightnessPct)==1;
      ok &= p.putUChar("ui_dim",autoDimMinutes)==1;
      ok &= p.putBool("ui_night",nightMode)==1;
      ok &= p.putBool("ui_nauto",nightAuto)==1;
      ok &= p.putUChar("ui_nstart",nightStart)==1;
      ok &= p.putUChar("ui_nend",nightEnd)==1;
      ok &= p.putUChar("ui_saver",saverMinutes)==1;
      ok &= p.putBool("ui_cycle",autoCycle)==1;
      p.end();
    }
    uiSavePending=uiSaveRetry89=!ok;
    if(!ok){++uiSaveErrors89;lastUiEdit=millis();Serial.println("UI settings save failed; retry in 15s");}
  }
#ifdef TFT_BL
  if (!backlightReady) return;
  int pct = brightnessPct;
  if(perf75.autoIdle&&idleScene75()&&!otaArmed()&&millis()-lastActivity>=30000UL) pct=min(pct,(int)perf75.idleTft);
  if (nightActive()) pct = min(pct, 20);
  if (autoDimMinutes && (!keepAwake86()||manualSaver) && millis() - lastActivity >= (uint32_t)autoDimMinutes * 60000UL) pct = min(pct, 15);
  // OTA and alerts stay readable at the selected normal brightness.
  if (otaWriting || alertKind != ALERT_NONE) pct = nightActive() ? min((int)brightnessPct, 20) : brightnessPct;
  // Keep the QR readable even in night/idle dim, without changing stored brightness.
  if(screenPage==PAGE_QR83&&!saverActive&&alertKind==ALERT_NONE&&
     !otaWriting&&WiFi.status()==WL_CONNECTED) pct=100;
  int duty = pct * 255 / 100;
  #ifdef TFT_BACKLIGHT_ON
    if (TFT_BACKLIGHT_ON == LOW) duty = 255 - duty;
  #endif
  if (duty != lastDuty) {
    #if ESP_ARDUINO_VERSION_MAJOR >= 3
      ledcWrite(TFT_BL, duty);
    #else
      ledcWrite(7, duty);
    #endif
    lastDuty = duty;
  }
#endif
}
void serviceHistory() {
  uint32_t now = millis();
  if (historySize && now - lastHistory < 60000UL) return;
  lastHistory = now;
  roomSampleAt87[historyHead]=now;
  tempHistory[historyHead] = sensorValid ? roomTemp : NAN;
  rhHistory[historyHead] = sensorValid ? roomHumidity : NAN;
  historyHead = (historyHead + 1) % HISTORY_COUNT;
  if (historySize < HISTORY_COUNT) ++historySize;
  uiDirty = true;
}
// Parse only known AMS fields, accepting numeric IDs and decimal strings.
// Do not guess an occupied tray or show fake filament colors.
int readId(JsonVariantConst v) {
  if (v.is<int>()) return v.as<int>();
  const char* s = v.as<const char*>();
  if (!s || !*s) return -1;
  unsigned n = 0;
  for (; *s; ++s) {
    if (*s < '0' || *s > '9' || n > 999) return -1;
    n = n * 10 + (*s - '0');
  }
  return n <= 999 ? (int)n : -1;
}
bool readHex(const char* s, uint32_t& value, int exactDigits = 0);
bool readHex(const char* s, uint32_t& value, int exactDigits) {
  value = 0;
  if (!s || !*s) return false;
  int len = 0;
  for (; *s; ++s) {
    int n = (*s >= '0' && *s <= '9') ? *s - '0' :
            (*s >= 'a' && *s <= 'f') ? *s - 'a' + 10 :
            (*s >= 'A' && *s <= 'F') ? *s - 'A' + 10 : -1;
    if (n < 0 || ++len > 8) return false;
    value = (value << 4) | (uint32_t)n;
  }
  return !exactDigits || len == exactDigits;
}
uint16_t rgbTo565(uint32_t v, size_t len) {
  if (len == 8) v >>= 8; // RRGGBBAA
  return ((v >> 19) & 31) << 11 | ((v >> 10) & 63) << 5 | ((v >> 3) & 31);
}
// AMS presence is independent of slot occupancy: zero occupied spools
// does not mean the AMS is disconnected.
bool readMask(JsonVariantConst value, uint32_t& bits) {
  if (value.is<uint32_t>()) { bits = value.as<uint32_t>(); return true; }
  return readHex(value.as<const char*>(), bits);
}
int filamentLayout(bool online, int present, bool externalKnown, int active) {
  if (!online) return -1; // no live printer data
  if (present == 1) return 1; // four slots, even when all empty
  if (present == 0 || externalKnown || active == 254) return 0;
  return -1; // awaiting AMS presence / external information
}
void mergeTray(TrayView& t, JsonObjectConst obj);
void mergeTray(TrayView& t, JsonObjectConst obj) {
  t.known = true;
  if (obj["tray_type"].is<const char*>()) t.kind = obj["tray_type"].as<String>();
  if (obj["tray_color"].is<const char*>()) {
    const char* color = obj["tray_color"].as<const char*>();
    uint32_t v;
    size_t len = strlen(color);
    t.hasColor = (len == 6 || len == 8) && readHex(color, v, len);
    if (t.hasColor) {
      t.color = rgbTo565(v,len);
      t.rgb = len == 8 ? v >> 8 : v;
    }
  }
}
void resetAms() {
  for (auto& t : trays) t = TrayView();
  externalTray = TrayView();
  amsKnown = false; amsPresent = -1; activeTray = -1; lastAmsReport = lastExternalReport = 0;
}
void mergeAms(JsonObjectConst print) {
  JsonObjectConst ams = print["ams"].as<JsonObjectConst>();
  // A1 reports virtual/external spool as print.vt_tray, independent of AMS.
  JsonObjectConst ext = print["vt_tray"].as<JsonObjectConst>();
  if (!ext.isNull() && ext.size()) {
    mergeTray(externalTray, ext);
    lastExternalReport = millis();
    if (screenPage == PAGE_AMS) uiDirty = true;
  }
  if (ams.isNull() || !ams.size()) return;
  amsKnown = true; lastAmsReport = millis();
  int nowTray = readId(ams["tray_now"]);
  if (nowTray >= 0) activeTray = nowTray;
  uint32_t bits = 0;
  int oldPresence = amsPresent;
  bool explicitAms = readMask(ams["ams_exist_bits"], bits);
  if (explicitAms) amsPresent = (bits & 1) ? 1 : 0;
  JsonArrayConst units = ams["ams"].as<JsonArrayConst>();
  // A reported empty array is a fallback for firmware omitting the mask.
  // An absent array in a delta message must not clear the previous state.
  if (!explicitAms && !units.isNull() && units.size() == 0) amsPresent = 0;
  for (JsonObjectConst unit : units) {
    if (readId(unit["id"]) != 0) continue; // A1 AMS Lite unit 0 only
    if (!explicitAms) amsPresent = 1;
    for (JsonObjectConst obj : unit["tray"].as<JsonArrayConst>()) {
      int id = readId(obj["id"]);
      if (id >= 0 && id < 4) mergeTray(trays[id], obj);
    }
  }
  if (readMask(ams["tray_exist_bits"], bits)) {
    for (int i=0; i<4; ++i) {
      if (!(bits & (1u << i))) { trays[i] = TrayView(); trays[i].present = 0; }
      else trays[i].present = 1;
    }
  }
  if (amsPresent == 0) {
    for (auto& t : trays) t = TrayView();
    if (activeTray >= 0 && activeTray < 4) activeTray = -1;
  }
  if (oldPresence != amsPresent || screenPage == PAGE_AMS) uiDirty = true;
}
bool hmsActive() { return printerOnline()&&(printer.hmsTotal||printer.printError); }
String hmsCode(uint32_t attr,uint32_t code) {
  char buf[20]; snprintf(buf,sizeof(buf),"%04lX-%04lX-%04lX-%04lX",
    (unsigned long)(attr>>16),(unsigned long)(attr&0xffff),(unsigned long)(code>>16),(unsigned long)(code&0xffff));
  return String(buf);
}
uint32_t hmsSignature() {
  if(!hmsActive())return 0;
  uint32_t hash=printer.printError*2654435761UL+printer.hmsTotal;
  hash+=printer.hmsDigest;
  return hash?hash:1;
}
// Classify only known fresh states; a lost session is not a new print.
int8_t jobPhase89(const String& state){
  if(isPreviewJob(state))return 1;
  if(state=="IDLE"||state=="FINISH"||state=="FAILED"||state=="STOPPED")return 0;
  return -1;
}
bool observeJobStart89(int8_t phase){
  if(phase<0)return false;
  bool started=phase==1&&observedJobPhase89!=1;
  observedJobPhase89=phase;
  return started;
}
void serviceScreensaver(){
  // Track the selected printer only, independently of Keep Awake / manual clock.
  bool stateFresh=!demo80&&printerOnline()&&stateSeen&&millis()-lastStateReport<STALE_MS;
  bool started=observeJobStart89(stateFresh?jobPhase89(printer.state):-1);
  bool normalPage=screenPage<PAGE_SETTINGS&&!printerEditing&&!settingsEditing&&
    !revealCode&&alertKind==ALERT_NONE&&!otaArmed()&&!otaWriting&&pendingAction==NO_ACTION;
  if(started&&normalPage){
    if(saverActive||manualSaver){
      manualSaver=false;saverActive=false;screenPage=PAGE_PRINTER;
      slideDirection=0;revealCode=false;uiDirty=true;
      ++saverWakeCount89;
      Serial.println("Display: wake on active print");
    }
    // Reset both inactivity and cycle timers, even with Keep Awake disabled.
    touchUi();lastCycle=millis();
  }
  // QR uses full backlight. Return home after inactivity so the normal dim/saver resumes.
  if(screenPage==PAGE_QR83&&alertKind==ALERT_NONE&&!otaWriting&&millis()-lastActivity>=120000UL){
    screenPage=PAGE_PRINTER;printerEditing=false;settingsEditing=false;slideDirection=0;uiDirty=true;
  }
  bool eligible=(saverMinutes||manualSaver)&&screenPage<PAGE_SETTINGS&&!printerEditing&&alertKind==ALERT_NONE&&!otaArmed()&&!otaWriting;
  if(!eligible)manualSaver=false;
  bool awake=keepAwake86();
  bool next=eligible&&(manualSaver||(!awake&&millis()-lastActivity>=(uint32_t)saverMinutes*60000UL));
  // Keep Awake still wakes an automatic saver if fresh telemetry returns or the setting changes.
  if(saverActive&&!next&&awake&&!manualSaver&&eligible){
    screenPage=PAGE_PRINTER;touchUi();lastCycle=millis();
  }
  if(saverActive!=next){saverActive=next;slideDirection=0;revealCode=false;uiDirty=true;}
  if(revealCode&&millis()-revealStarted>=20000){revealCode=false;uiDirty=true;}
  if(autoCycle&&!saverActive&&!printerEditing&&!revealCode&&screenPage<PAGE_SETTINGS&&alertKind==ALERT_NONE&&
    millis()-lastActivity>=15000&&millis()-lastCycle>=15000){screenPage=static_cast<ScreenPage>((screenPage+1)%4);lastCycle=millis();uiDirty=true;}
}
// Optional external WS2812B: hardware RMT, GRB, low capped brightness. No extra library.
bool canPreviewStrip(){
  return stripEnabled&&stateSeen&&printerOnline()&&!hmsActive()&&!otaArmed()&&!otaWriting&&inFlight==PRINT_NONE&&pendingAction==NO_ACTION&&
    (printer.state=="IDLE"||printer.state=="FINISH");
}
LedScene actualLedScene();
LedScene actualLedScene(){
  if(otaWriting||otaArmed())return LED_OTA;
  if(!printerOnline())return LED_OFFLINE;
  if(hmsActive()||printer.state=="FAILED"||printer.state=="STOPPED")return LED_WARNING;
  if(printer.state=="PAUSE")return LED_PAUSE;
  if(printerPreparingVisual())return LED_PREPARE;
  if(printer.state=="RUNNING")return LED_PRINT;
  if(!demo80&&companion83.finishSeconds&&(printer.state=="FINISH"||printer.state=="IDLE"))return timedFinish83(millis())?LED_FINISH:LED_IDLE;
  if(printer.state=="FINISH")return LED_FINISH;
  return LED_IDLE;
}
// Conservative 20 mA per full RGB channel plus 1 mA per physical pixel.
uint16_t limitStripCurrent(uint32_t* colors,uint8_t count,uint16_t budget){
  uint32_t sum=0;
  for(int i=0;i<count;i++)sum+=((colors[i]>>16)&255)+((colors[i]>>8)&255)+(colors[i]&255);
  uint32_t allowed=(uint32_t)(budget>count?budget-count:0)*255/20;
  if(sum>allowed){
    uint32_t original=sum;sum=0;
    for(int i=0;i<count;i++){
      uint32_t r=((colors[i]>>16)&255)*allowed/original,g=((colors[i]>>8)&255)*allowed/original,b=(colors[i]&255)*allowed/original;
      colors[i]=(r<<16)|(g<<8)|b;sum+=r+g+b;
    }
  }
  return count+(sum*20+254)/255;
}
// Saturated RGB wheel; 0=red, 43=yellow, 85=green, 128=cyan, 171=blue, 213=magenta.
uint32_t rainbowColor(uint8_t hue){
  uint16_t scaled=(uint16_t)hue*6;
  uint8_t ramp=scaled&255,fall=255-ramp;
  switch(scaled>>8){
    case 0:return 0xff0000UL|((uint32_t)ramp<<8);
    case 1:return ((uint32_t)fall<<16)|0xff00UL;
    case 2:return 0xff00UL|ramp;
    case 3:return ((uint32_t)fall<<8)|0xffUL;
    case 4:return ((uint32_t)ramp<<16)|0xffUL;
    default:return 0xff0000UL|fall;
  }
}
void makeStripFrame(uint32_t* colors,const LedStyle& style,LedScene scene,uint8_t count,uint8_t level,uint32_t now,int progress);
void makeStripFrame(uint32_t* colors,const LedStyle& style,LedScene scene,uint8_t count,uint8_t level,uint32_t now,int progress){
  if(!count||count>STRIP_MAX||style.interval==0)return;
  uint32_t base=style.colors[scene];uint32_t step=now/style.interval;
  // One rotation travels the entire strip over count * interval milliseconds.
  // Uses the same brightness/current limiting, and reverse mapping as other modes.
  uint8_t travel=0;
  if(style.effects[scene]==LED_RAINBOW){uint32_t cycle=(uint32_t)count*style.interval;travel=(uint8_t)(((now%cycle)*256UL)/cycle);}
  int phase=step%12,pulse=phase<=6?phase:12-phase;
  for(int i=0;i<count;i++){
    int intensity=100;
    switch(style.effects[scene]){
      case LED_BREATHE:intensity=15+pulse*85/6;break;
      case LED_CHASE:intensity=i==(int)(step%count)?100:8;break;
      case LED_PROGRESS:
        // At 0% keep a visible leading pixel instead of a fully dark bar.
        intensity=progress<0?15+pulse*85/6:progress==0?(i==0?40:0):constrain(progress*count-i*100,0,100);break;
      case LED_RAINBOW:base=rainbowColor((uint8_t)((i*256/count)-travel));break;
      default:break;
    }
    uint32_t r=((base>>16)&255)*level*intensity/25500,g=((base>>8)&255)*level*intensity/25500,b=(base&255)*level*intensity/25500;
    // At very low levels rounding can turn a nonblack color fully off. Preserve one LSB
    // on the strongest channel, but keep intentional black and unfilled progress pixels black.
    if(level&&intensity&&base&&!(r|g|b)){
      uint32_t br=(base>>16)&255,bg=(base>>8)&255,bb=base&255;
      if(br>=bg&&br>=bb)r=1;else if(bg>=bb)g=1;else b=1;
    }
    colors[style.reverse?count-1-i:i]=(r<<16)|(g<<8)|b;
  }
}
// Return only a cap, never increase the level already selected by Night / power policy.
uint8_t ledLevel86(uint8_t level,LedScene scene,bool preview,bool scheduled,bool idleExpired,const char*& reason){
  reason="Normal";
  if(preview){reason="Preview";return level;}
  if(scene==LED_PAUSE||scene==LED_WARNING||scene==LED_OFFLINE||scene==LED_OTA){reason="Priority scene";return level;}
  if(scheduled){level=min(level,(uint8_t)(255*auto86.quietPct/100));reason="LED schedule";}
  if(scene==LED_IDLE&&idleExpired){level=0;reason="Idle timeout";}
  return level;
}
bool updateIdle86(bool observedIdle,uint32_t now,uint32_t activity){
  if(!observedIdle||!auto86.idleOffMin){idleTracked86=idleBlank86=false;return false;}
  if(!idleTracked86){idleTracked86=true;idleAt86=now;idleActivity86=activity;idleBlank86=false;}
  if(idleActivity86!=activity){idleActivity86=activity;idleBlank86=false;}
  uint32_t delayMs=(uint32_t)auto86.idleOffMin*60000UL;
  if(now-idleAt86>=delayMs&&now-idleActivity86>=delayMs)idleBlank86=true;
  return idleBlank86;
}
void serviceExternalStrip(){
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  static uint32_t last=0,previous[STRIP_MAX]={};
  static bool attempted=false,lastRainbow=false;static uint32_t initAt=0;
  uint32_t now=millis();if(now-last<(lastRainbow?50UL:100UL))return;last=now;
  // Evaluate real state before each frame; warnings and OTA override preview.
  if(stripPreview>=0&&(!canPreviewStrip()||now-stripPreviewAt>=4000))stripPreview=-1;
  LedScene actual=actualLedScene();
  LedScene scene=stripPreview>=0?(LedScene)stripPreview:actual;
  bool observedIdle=!demo80&&actual==LED_IDLE&&idleScene75();
  bool idleExpired=updateIdle86(observedIdle,now,lastActivity);
  lastRainbow=stripEnabled&&ledStyle.effects[scene]==LED_RAINBOW;
  stripShownScene=scene;
  if(!stripReady){
    if(!stripEnabled){attempted=false;stripPixelsLit=0;stripOutputLevel=0;stripRule86="Disabled";return;}
    if(attempted&&now-initAt<15000)return;
    attempted=true;initAt=now;
    stripReady=rmtInit(EXTERNAL_WS2812_PIN,RMT_TX_MODE,RMT_MEM_NUM_BLOCKS_1,10000000);
    if(!stripReady){stripInitFailed++;Serial.println("WS2812 RMT unavailable");return;}
    for(int i=0;i<STRIP_MAX;i++)previous[i]=0xffffffffUL;
  }
  uint32_t colors[STRIP_MAX]={};
  uint8_t level=(uint8_t)(255*stripBrightness/100);
  if(perf75.autoIdle&&stripPreview<0&&(scene==LED_IDLE||scene==LED_FINISH)&&idleScene75())level=min(level,(uint8_t)(255*perf75.idleLed/100));
  if(nightActive())level=min(level,(uint8_t)8);
  if(!demo80)level=ledLevel86(level,scene,stripPreview>=0,quietLedNow86(),idleExpired,stripRule86);
  else stripRule86="Demo";
  if(!stripEnabled)stripRule86="Disabled";
  stripOutputLevel=stripEnabled?level:0;
  if(stripEnabled){
    int progress=stripPreview>=0?65:scene==LED_PRINT&&printer.progress>=0?constrain(printer.progress,0,100):-1;
    makeStripFrame(colors,ledStyle,scene,stripCount,level,now,progress);
  }
  // Always send STRIP_MAX pixels (unconfigured tail is black) so reducing
  // count or rebooting after an old longer frame clears all supported pixels.
  // Reserve idle current only for the declared physical pixel count. If a
  // longer physical strip is attached, configure its actual count.
  stripEstimatedMa=limitStripCurrent(colors,stripCount,ledStyle.currentMa);
  stripPixelsLit=0;for(int i=0;i<STRIP_MAX;i++)if(colors[i])stripPixelsLit++;
  // Periodic refresh also recovers WS2812 pixels that lost their own power/data latch.
  if(!memcmp(colors,previous,sizeof(colors))&&now-stripLastFrameAt<2000)return;
  static rmt_data_t bits[STRIP_MAX*24+1];
  int pos=0;
  for(int i=0;i<STRIP_MAX;i++){
    uint32_t rgb=colors[i],grb=((rgb&0xff00)<<8)|((rgb&0xff0000)>>8)|(rgb&0xff);
    for(int bit=23;bit>=0;bit--){
      bool one=(grb>>bit)&1;
      bits[pos].level0=1;bits[pos].duration0=one?8:4;
      bits[pos].level1=0;bits[pos].duration1=one?4:8;pos++;
    }
  }
  bits[pos].level0=0;bits[pos].duration0=1600;bits[pos].level1=0;bits[pos].duration1=1600;
  // 50 * 24 symbols at 1.2 us + 320 us latch is about 1.76 ms on the wire.
  if(rmtWrite(EXTERNAL_WS2812_PIN,bits,pos+1,20)){
    memcpy(previous,colors,sizeof(colors));stripLastFrameAt=millis();stripFramesOk++;
  }else{
    stripFramesFailed++;
    if(stripFramesFailed==1||stripFramesFailed%100==0)Serial.printf("WS2812 RMT write failed (%lu)\n",(unsigned long)stripFramesFailed);
  }
#endif
}
