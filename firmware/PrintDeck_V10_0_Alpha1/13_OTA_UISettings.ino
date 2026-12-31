// ---- OTA over trusted LAN: physical arming + code + Digest + CSRF ----
// This only accepts app .bin files, never a merged flash image or partition table.
bool otaArmed() { return otaArmedFlag && (uint32_t)(millis()-otaArmStarted)<OTA_ARM_MS; }
void serviceOtaArm() {
  if(otaArmedFlag&&!otaWriting){
    if(!otaArmed()){otaArmedFlag=false;otaCode[0]=0;uiDirty=true;}
    else if(WiFi.status()!=WL_CONNECTED||(printerOnline()&&(!stateSeen||isPreviewJob(printer.state)||printer.state=="PREPARING"))){
      otaArmedFlag=false;otaCode[0]=0;showFeedback("OTA canceled - network / printer active");
    }
  }
}
bool otaSlotAvailable() {
  const esp_partition_t* slot=esp_ota_get_next_update_partition(nullptr);
  const esp_partition_t* running=esp_ota_get_running_partition();
  const esp_partition_t* data=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_OTA,nullptr);
  const esp_partition_t* app0=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_0,nullptr);
  const esp_partition_t* app1=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_1,nullptr);
  return data&&data->size>=8192&&app0&&app1&&slot&&running&&slot->address!=running->address;
}
size_t otaSlotBytes(){
  if(!otaSlotAvailable())return 0;
  const esp_partition_t* slot=esp_ota_get_next_update_partition(nullptr);
  return slot?slot->size:0;
}
const char* otaBlockReason(){
  if(!otaSlotAvailable())return "No OTA slot - use USB + OTA partition";
  if(!spriteReady)return "Display not ready";
  if(WiFi.status()!=WL_CONNECTED)return "Wi-Fi offline";
  if(otaWriting)return "Firmware upload in progress";
  if(otaPending75)return "Boot verification pending";
  if(fleetBusy75)return "Secondary poll busy - wait";
  if(pendingAction!=NO_ACTION)return "Device restart pending";
  if(printerOnline()&&(!stateSeen||isPreviewJob(printer.state)||printer.state=="PREPARING"))return "Printer active or state unknown";
  if(inFlight!=PRINT_NONE)return "Printer command pending";
  if(previewBusy)return "Thumbnail busy - wait and retry";
  if(telegramBusy)return "Telegram busy - wait and retry";
  return "Ready";
}
void logOtaPartitions(){
  const esp_partition_t* running=esp_ota_get_running_partition();
  const esp_partition_t* next=esp_ota_get_next_update_partition(nullptr);
  Serial.printf("OTA: running=%s @0x%lx (%lu bytes), next=%s @0x%lx (%lu bytes), usable=%s\n",
    running?running->label:"none",running?(unsigned long)running->address:0UL,running?(unsigned long)running->size:0UL,
    next?next->label:"none",next?(unsigned long)next->address:0UL,next?(unsigned long)next->size:0UL,otaSlotAvailable()?"yes":"no");
  Serial.printf("App: %lu bytes; OTA capacity: %lu bytes\n",(unsigned long)ESP.getSketchSize(),(unsigned long)otaSlotBytes());
}
void toggleOtaArm() {
  if(otaArmed()){otaArmedFlag=false;otaCode[0]=0;uiDirty=true;return;}
  const char* reason=otaBlockReason();
  if(strcmp(reason,"Ready")!=0){showFeedback(reason);logOtaPartitions();return;}
  otaArmedFlag=true;otaArmStarted=millis();
  snprintf(otaCode,sizeof(otaCode),"%06lu",(unsigned long)(esp_random()%1000000UL));
  touchUi();uiDirty=true;
}
void drawOtaProgress() {
  serviceExternalStrip();
  if(!spriteReady)return;
  spr.fillSprite(BG);drawPageHeading("FIRMWARE UPDATE");
  int pct=otaExpected?(int)((uint64_t)otaBytes*100/otaExpected):0;
  centerText(String(constrain(pct,0,100))+"%",160,90,ACCENT,4);
  spr.fillRoundRect(20,134,280,11,5,TRACK);
  if(pct>0)spr.fillRect(20,134,280*constrain(pct,0,100)/100,11,ACCENT);
  centerText("DO NOT POWER OFF",160,171,ORANGE,2);
  centerText(String(otaBytes/1024)+"/"+String(otaExpected/1024)+" KB",160,151,GRAY,1);
  centerText(otaEnded?"Validating image":"Receiving firmware",160,201,GRAY,2);
  pushFrame();
}
void abortOta(const String& reason) {
  if(otaWriting) Update.abort();
  otaWriting=false;otaFailed=true;otaError=reason;
  Serial.println("OTA: "+reason);
}
void handleOtaUpload() {
  HTTPUpload& upload=webServer.upload();
  if(upload.status==UPLOAD_FILE_START) {
    if(otaAttempt){abortOta("Only one firmware file allowed");return;}
    otaAttempt=true;otaAuthorized=false;otaFailed=false;otaEnded=false;otaExpected=otaBytes=0;otaError="";
    // Authentication is tested before ANY flash writes. Query args are available
    // during multipart upload; do not rely on a form field received after the file.
    if(!webServer.authenticate("admin",adminSecret80())) {otaError="Unauthorized";otaFailed=true;return;}
    otaAuthorized=true;
    if(!otaArmed()||webServer.arg("token")!=csrfToken||
       pendingAction!=NO_ACTION||inFlight!=PRINT_NONE) {
      otaError="OTA locked, expired, or invalid token";otaFailed=true;return;
    }
    const char* reason=otaBlockReason();
    if(strcmp(reason,"Ready")!=0){otaError=reason;otaFailed=true;otaArmedFlag=false;otaCode[0]=0;return;}
    bool correctCode=webServer.arg("code")==otaCode;
    // Authenticated same-session request consumes the physical arm even on wrong code.
    otaArmedFlag=false;otaCode[0]=0;
    if(!correctCode){otaError="Invalid code - arm again on TFT";otaFailed=true;return;}
    String sizeText=webServer.arg("size");
    for(unsigned i=0;i<sizeText.length();++i) if(sizeText[i]<'0'||sizeText[i]>'9'){otaError="Invalid file size";otaFailed=true;return;}
    if(sizeText.length()==0||sizeText.length()>8){otaError="Invalid file size";otaFailed=true;return;}
    otaExpected=strtoul(sizeText.c_str(),nullptr,10);
    const esp_partition_t* slot=esp_ota_get_next_update_partition(nullptr);
    if(!otaSlotAvailable()||!slot){otaFailed=true;otaError="No OTA partition - upload by USB";return;}
    if(otaExpected==0||otaExpected>slot->size){otaFailed=true;otaError="Image exceeds OTA slot ("+String(slot->size)+" bytes)";return;}
    if(!upload.filename.endsWith(".bin")||upload.filename.endsWith(".merged.bin")||upload.filename.endsWith(".bootloader.bin")||upload.filename.endsWith(".partitions.bin")){
      otaFailed=true;otaError="Select the application .ino.bin only";return;
    }
    if(!Update.begin(otaExpected,U_FLASH)) {
      otaFailed=true;otaError="Could not start Update";Update.printError(Serial);return;
    }
    otaWriting=true;otaLastDraw=millis();slideDirection=0;alertKind=ALERT_NONE;
    touchUi();serviceUiSettings();drawOtaProgress();
  } else if(upload.status==UPLOAD_FILE_WRITE) {
    if(!otaWriting||otaFailed)return;
    if(otaBytes+upload.currentSize>otaExpected||Update.write(upload.buf,upload.currentSize)!=upload.currentSize) {
      abortOta("Write failed or invalid image");return;
    }
    otaBytes+=upload.currentSize;
    if(millis()-otaLastDraw>=250){otaLastDraw=millis();drawOtaProgress();}
  } else if(upload.status==UPLOAD_FILE_END) {
    if(!otaWriting||otaFailed)return;
    if(otaBytes!=otaExpected||upload.totalSize!=otaExpected){abortOta("Incorrect image size");return;}
    otaEnded=true;drawOtaProgress();
    // Commit only in the final POST handler, not on a partial multipart body.
  } else if(upload.status==UPLOAD_FILE_ABORTED) {
    abortOta("Upload aborted");
    otaAttempt=false;otaAuthorized=false;otaEnded=false;uiDirty=true;
  }
}
void finishOtaUpload() {
  webHeaders();
  bool ok=false;
  if(otaAuthorized&&otaWriting&&otaEnded&&!otaFailed&&otaBytes==otaExpected) {
    ok=Update.end(false); // full declared image must be present and valid
    if(!ok){otaError="Firmware validation failed";Update.printError(Serial);Update.abort();}
    otaWriting=false;
  } else if(otaWriting) abortOta("Incomplete upload");
  if(!otaAuthorized) webServer.requestAuthentication(DIGEST_AUTH,"BambuMonitor");
  else if(ok) {
    webServer.send(200,"text/plain","Update OK. Device will restart.");
    otaRestart=true;
  } else webServer.send(400,"text/plain",otaError.length()?otaError:String("Update rejected"));
  otaAttempt=false;otaAuthorized=false;otaEnded=false;otaFailed=false;otaWriting=false;uiDirty=true;
}
void setupOtaRoutes() {
  webServer.on("/firmware",HTTP_GET,[](){
    if(!webAuthenticated())return;
    webHeaders();
    String html=R"HTML(<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1"><title>Firmware update</title><style>
body{background:#0b1219;color:#fff;font:16px system-ui;margin:26px auto;max-width:520px;padding:16px}main{background:#16212d;padding:22px;border-radius:14px}input,button{display:block;width:100%;box-sizing:border-box;margin:14px 0;padding:10px}button{background:#32d399;border:0;border-radius:8px;font:600 16px system-ui}a{color:#32d399}</style></head><body><main><h1>Firmware update</h1><p>On the TFT, open Settings, select OTA update and press EC11. Read the one-time code. Select only the exported ESP32-S3 application .bin, not merged or bootloader files.</p><p>Leave power connected. Trusted LAN only. Monitoring is interrupted during upload.</p>)HTML";
    html+="<p>Running app: "+String(ESP.getSketchSize()/1024)+" KiB; available OTA slot: "+String(otaSlotBytes()/1024)+" KiB.</p>";
    html+="<p>Status: "+String(otaBlockReason())+"</p>";
    if(!otaSlotAvailable())html+="<p>Use Arduino IDE with an OTA-capable partition (Minimal SPIFFS), then upload by USB. Huge APP (No OTA) cannot be repaired over OTA.</p>";
    html+="<p>Only update when the printer is idle. If offline, verify idle at the printer before updating.</p>";
    html+=otaArmed()?"<p>OTA armed. Code expires in two minutes.</p>":"<p>OTA locked. Arm it on the physical monitor first.</p>";
    html+="<form id='up' method='post' enctype='multipart/form-data'><label>One-time code</label><input id='code' inputmode='numeric' pattern='[0-9]{6}' required><label>Application firmware</label><input id='file' name='firmware' type='file' accept='.bin' required><button>Upload firmware</button></form><a href='/#settings'>Back</a></main>";
    html+="<script>document.getElementById('up').addEventListener('submit',function(){const f=document.getElementById('file').files[0];this.action='/ota-upload?token="+String(csrfToken)+"&code='+encodeURIComponent(document.getElementById('code').value)+'&size='+f.size;});</script></body></html>";
    webServer.send(200,"text/html; charset=utf-8",html);
  });
  webServer.on("/ota-upload",HTTP_POST,finishOtaUpload,handleOtaUpload);
}

void setupUiWebRoutes() {
  webServer.on("/ui",HTTP_GET,[](){
    if(!webAuthenticated())return;
    webHeaders();
    String h=R"HTML(<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1"><title>Display settings</title><style>body{max-width:500px;margin:30px auto;padding:16px;background:#101719;color:#fff;font:16px system-ui}main{padding:20px;background:#192329;border-radius:12px}select,input,button{margin:8px 0 16px;padding:9px}select,button{width:100%;box-sizing:border-box}button{background:#32d399;border:0;border-radius:8px}a{color:#32d399}</style></head><body><main><h1>Display settings</h1><form method="post" action="/ui"><label>Theme</label><select name="theme">)HTML";
    for(int i=0;i<THEME_COUNT;++i)h+="<option value='"+String(i)+"'"+(i==uiTheme?" selected":"")+">"+THEME_NAME[i]+"</option>";
    h+="</select><label><input type='checkbox' name='auto_theme' value='1' "+String(autoTheme?"checked":"")+"> Auto theme: White day / Obsidian night (uses hours below)</label><br><label>Brightness (10-100%)</label><br><input name='brightness' type='number' min='10' max='100' step='10' value='"+String(brightnessPct)+"' required><br><label>Auto dim</label><select name='dim'>";
    for(int v : {0,1,3,5,10}) h+="<option value='"+String(v)+"'"+(v==autoDimMinutes?" selected":"")+">"+(v?String(v)+" min":String("Off"))+"</option>";
    h+="</select><label><input type='checkbox' name='night' value='1' "+String(nightMode?"checked":"")+"> Manual night mode</label><br>";
    h+="<label><input type='checkbox' name='night_auto' value='1' "+String(nightAuto?"checked":"")+"> Scheduled night mode</label><br>";
    h+="<label>Start hour (0-23)</label><br><input name='night_start' type='number' min='0' max='23' value='"+String(nightStart)+"' required><br>";
    h+="<label>End hour (0-23; same = disabled)</label><br><input name='night_end' type='number' min='0' max='23' value='"+String(nightEnd)+"' required><br>";
    h+="<label>Screensaver</label><select name='saver'>";
    for(int v:{0,1,3,5,10})h+="<option value='"+String(v)+"'"+(v==saverMinutes?" selected":"")+">"+(v?String(v)+" min":String("Off"))+"</option>";
    h+="</select><label>Clock style</label><select name='clock_style'>";
    for(int i=0;i<4;i++)h+="<option value='"+String(i)+"'"+(i==clockStyle?" selected":"")+">"+CLOCK_STYLE_NAME[i]+"</option>";
    h+="</select><label><input type='checkbox' name='auto_cycle' value='1' "+String(autoCycle?"checked":"")+"> Auto page cycle</label><br>";
    h+="<input type='hidden' name='token' value='"+String(csrfToken)+"'><button>Save settings</button></form><p><a href='/personal'>Theme &amp; personalization studio</a></p><a href='/#settings'>Back</a></main></body></html>";
    webServer.send(200,"text/html; charset=utf-8",h);
  });
  webServer.on("/ui",HTTP_POST,[](){
    if(!webAuthenticated())return;
    webHeaders();
    if(webServer.arg("token")!=csrfToken){webServer.send(403,"text/plain","Invalid token");return;}
    String t=webServer.arg("theme"), b=webServer.arg("brightness"), d=webServer.arg("dim");
    int theme=t.toInt(), bright=b.toInt(), dim=d.toInt();
    if(t!=String(theme)||b!=String(bright)||d!=String(dim)||theme<0||theme>=THEME_COUNT||
       bright<10||bright>100||bright%10!=0||dim<0||dim>10||!validDim((uint8_t)dim)) {
      webServer.send(400,"text/plain","Invalid settings");return;
    }
    String ns=webServer.arg("night_start"),ne=webServer.arg("night_end"),sv=webServer.arg("saver");
    int start=ns.toInt(),end=ne.toInt(),saver=sv.toInt();
    if(ns!=String(start)||ne!=String(end)||sv!=String(saver)||start<0||start>23||end<0||end>23||saver<0||saver>10||!validDim(saver)){
      webServer.send(400,"text/plain","Invalid schedule / screensaver");return;
    }
    String cs=webServer.arg("clock_style");int style=cs.toInt();if(cs!=String(style)||style<0||style>3){webServer.send(400,"text/plain","Invalid clock style");return;}
    uiTheme=theme;autoTheme=webServer.arg("auto_theme")=="1";clockStyle=style;brightnessPct=bright;autoDimMinutes=dim;nightMode=webServer.arg("night")=="1";
    nightAuto=webServer.arg("night_auto")=="1";nightStart=start;nightEnd=end;saverMinutes=saver;
    autoCycle=webServer.arg("auto_cycle")=="1";
    applyTheme();markUiEdited();touchUi();slideDirection=0;
    webServer.sendHeader("Location","/ui",true);webServer.send(303,"text/plain","Saved");
  });
}

