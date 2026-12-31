// ---- MQTT monitor and dedicated physical pause/resume/stop ----
// fanPercent is implemented in src/core/TelemetryRules.cpp.
bool readU32(JsonVariantConst v,uint32_t& out){
  if(v.is<uint32_t>()){out=v.as<uint32_t>();return true;}
  const char* p=v.as<const char*>();if(!p||!*p)return false;
  uint64_t n=0;for(;*p;p++){if(*p<'0'||*p>'9')return false;n=n*10+(*p-'0');if(n>0xffffffffULL)return false;}
  out=(uint32_t)n;return true;
}
void mergeExtraTelemetry(JsonObjectConst p){
  uint32_t now=millis();
  int level=readId(p["spd_lvl"]);
  if(level>=1&&level<=4){printer.speedLevel=level;printer.speedAt=now;}
  else if(!p["spd_lvl"].isNull())printer.speedLevel=-1;
  if(!p["cooling_fan_speed"].isNull())printer.partFan=fanPercent(readId(p["cooling_fan_speed"]));
  if(!p["heatbreak_fan_speed"].isNull())printer.hotendFan=fanPercent(readId(p["heatbreak_fan_speed"]));
  for(JsonObjectConst light:p["lights_report"].as<JsonArrayConst>()){
    const char* node=light["node"]|"",* mode=light["mode"]|"";
    if(strcmp(node,"chamber_light")==0){
      if(strcmp(mode,"on")==0||strcmp(mode,"off")==0){printer.light=strcmp(mode,"on")==0?1:0;printer.lightAt=now;}
      else printer.light=-1;
    }
  }
  uint32_t error;
  if(readU32(p["print_error"],error)){printer.printError=error;printer.errorKnown=true;}
  if(p["hms"].is<JsonArrayConst>()){
    HmsNotice next[HMS_LIMIT];uint8_t count=0;uint16_t total=0;uint32_t digest=0;bool malformed=false;
    for(JsonObjectConst entry:p["hms"].as<JsonArrayConst>()){
      uint32_t attr,code;
      if(!readU32(entry["attr"],attr)||!readU32(entry["code"],code)){malformed=true;continue;}
      if(total<65535)total++;digest+=(attr*16777619UL)^code;
      if(count<HMS_LIMIT){HmsNotice& item=next[count++];item.attr=attr;item.code=code;}
    }
    if(!malformed){printer.hmsKnown=true;printer.hmsCount=count;printer.hmsTotal=total;printer.hmsDigest=digest;for(int i=0;i<count;i++)printer.hms[i]=next[i];}
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  if(demo80)return;
  if (strcmp(topic, reportTopic.c_str()) != 0) return;
  static JsonDocument filter;
  if(filter.isNull()){
  auto f = filter["print"].to<JsonObject>();
  f["nozzle_temper"] = true;
  f["nozzle_target_temper"] = true;
  f["bed_temper"] = true;
  f["bed_target_temper"] = true;
  f["mc_percent"] = true;
  f["mc_remaining_time"] = true;
  f["layer_num"] = true;
  f["total_layer_num"] = true;
  f["spd_mag"] = true; f["spd_lvl"]=true;
  f["cooling_fan_speed"]=true; f["heatbreak_fan_speed"]=true;
  f["lights_report"][0]["node"]=true; f["lights_report"][0]["mode"]=true;
  f["hms"][0]["attr"]=true; f["hms"][0]["code"]=true;
  f["print_error"]=true;
  f["gcode_state"] = true;
  f["stg_cur"] = true;
  f["subtask_name"] = true;
  f["gcode_file"] = true;
  f["file"] = true; f["url"] = true; f["param"] = true; f["task_id"] = true; f["subtask_id"] = true;
  f["ams"]["tray_now"] = true;
  f["ams"]["ams_exist_bits"] = true;
  f["ams"]["tray_exist_bits"] = true;
  f["ams"]["ams"][0]["id"] = true;
  f["ams"]["ams"][0]["tray"][0]["id"] = true;
  f["ams"]["ams"][0]["tray"][0]["tray_type"] = true;
  f["ams"]["ams"][0]["tray"][0]["tray_color"] = true;
  f["vt_tray"]["tray_type"] = true;
  f["vt_tray"]["tray_color"] = true;
  if(filter.overflowed()){filter.clear();mqttErrors75++;return;}
  }
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, payload, length,
                                              DeserializationOption::Filter(filter));
  if (error) {
    mqttErrors75++;
    Serial.printf("JSON error: %s\n", error.c_str());
    return;
  }
  JsonObjectConst p = doc["print"].as<JsonObjectConst>();
  if (p.isNull() || p.size() == 0) return;
  mqttReports75++;
  // Merge delta updates rather than resetting absent fields.
  if(p["nozzle_temper"].is<float>()||p["nozzle_temper"].is<int>()){printer.nozzle=p["nozzle_temper"].as<float>();printer.nozzleAt=millis();}
  if(p["nozzle_target_temper"].is<float>()||p["nozzle_target_temper"].is<int>()){
    float value=p["nozzle_target_temper"].as<float>();
    if(isfinite(value)&&value>=0&&value<=NOZZLE_MAX_C){printer.nozzleTarget=value;printer.nozzleTargetAt=millis();}
    else printer.nozzleTarget=-1;
  }
  if(p["bed_temper"].is<float>()||p["bed_temper"].is<int>()){printer.bed=p["bed_temper"].as<float>();printer.bedAt=millis();}
  if(p["bed_target_temper"].is<float>()||p["bed_target_temper"].is<int>()){
    float value=p["bed_target_temper"].as<float>();
    if(isfinite(value)&&value>=0&&value<=BED_MAX_C){printer.bedTarget=value;printer.bedTargetAt=millis();}
    else printer.bedTarget=-1;
  }
  // Stage/progress/layer fields are merged, but a new active job must not inherit
  // phase/progress/layer from a terminal or idle job.
  if(p["gcode_state"].is<const char*>()){
    String incoming=p["gcode_state"].as<String>();
    bool nextActive=isPreviewJob(incoming)||incoming=="PREPARING";
    bool prevActive=isPreviewJob(printer.state)||printer.state=="PREPARING";
    if(nextActive&&!prevActive&&printer.state!="WAITING"){printer.stage=-1;printer.progress=-1;printer.layer=-1;}
    if(!nextActive||(printer.state=="PAUSE"&&incoming=="RUNNING"))printer.stage=-1;
  }
  if(p["stg_cur"].is<int>()){
    int stage=p["stg_cur"].as<int>();printer.stage=stage>=-1&&stage<=255?stage:-1;
  }
  printer.progress = p["mc_percent"] | printer.progress;
  printer.remaining = p["mc_remaining_time"] | printer.remaining;
  printer.layer = p["layer_num"] | printer.layer;
  printer.totalLayer = p["total_layer_num"] | printer.totalLayer;
  printer.speed = p["spd_mag"] | printer.speed;
  if (p["gcode_state"].is<const char*>()) {
    printer.state = p["gcode_state"].as<String>();
    stateSeen = true;
    lastStateReport = millis();
  }
  if (p["subtask_name"].is<const char*>()) printer.filename = p["subtask_name"].as<String>();
  else if (p["gcode_file"].is<const char*>()) printer.filename = p["gcode_file"].as<String>();
  mergeExtraTelemetry(p);
  mergeAms(p);
  mergePreview(p);
  receivedData = true;
  lastReport = millis();
  static String lastLoggedState;static int lastLoggedStage=-999;
  if(lastLoggedState!=printer.state||lastLoggedStage!=printer.stage){
    lastLoggedState=printer.state;lastLoggedStage=printer.stage;
    Serial.printf("MQTT state=%s stg_cur=%d progress=%d layer=%d visual=%s\n",printer.state.c_str(),printer.stage,printer.progress,printer.layer,displayState().c_str());
  }
  static uint32_t lastTelemetryLog=0;
  if(!lastTelemetryLog||millis()-lastTelemetryLog>=5000){lastTelemetryLog=millis();
    Serial.printf("Nozzle: %.1f | Bed: %.1f | Progress: %d%%\n",printer.nozzle,printer.bed,printer.progress);}
}
void requestStatus() {
  if(demo80)return;
  const char* command = "{\"pushing\":{\"sequence_id\":\"1\",\"command\":\"pushall\"}}";
  lastRequest = millis();
  ++statusRequests82;bool sent=mqtt.publish(requestTopic.c_str(), command);if(sent)++statusPublished82;
  Serial.println(sent?"Status requested":"Status request failed");
}
void connectMQTT() {
  if(demo80)return;
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  uint64_t mac = ESP.getEfuseMac();
  char clientID[32];
  snprintf(clientID, sizeof(clientID), "A1-%04lX%08lX",
           (unsigned long)((mac >> 32) & 0xFFFF), (unsigned long)(mac & 0xFFFFFFFF));
  Serial.println("Connecting MQTT...");
  if (mqtt.connect(clientID, "bblp", ACCESS_CODE)) {
    if (!mqtt.subscribe(reportTopic.c_str())) {
      lastMqttResult82=-100;Serial.println("Subscribe failed");
      mqtt.disconnect();
      return;
    }
    printer = PrinterData(); resetAms(); resetPreview(); // no stale data from an earlier session
    stateSeen = false;
    receivedData = false;
    lastMqttResult82=0;Serial.println("MQTT connected");
    requestStatus();
  } else {
    lastMqttResult82=mqtt.state();Serial.printf("MQTT error: %d\n", lastMqttResult82);
  }
}

// V8.6: unsigned elapsed checks stay safe over millis() rollover.
uint32_t remaining85(uint32_t now,uint32_t started,uint32_t interval){
  uint32_t elapsed=now-started;
  return elapsed>=interval?0:interval-elapsed;
}
uint32_t nextBackoff85(uint32_t current,uint32_t jitter){
  return min((uint32_t)(current*2+jitter%1000UL),(uint32_t)60000);
}
bool wifiReady85(){
  return WiFi.status()==WL_CONNECTED&&!(WiFi.localIP()==IPAddress(0,0,0,0));
}
const char* networkStage85(){
  if(demo80)return "DEMO";
  if(!wifiUp85)return "Wi-Fi reconnecting";
  if(!mainSession85)return "MQTT reconnecting";
  if(!receivedData||millis()-lastReport>=STALE_MS)return "Waiting for report";
  if(!stateSeen||millis()-lastStateReport>=STALE_MS)return "Waiting for state";
  return "Live telemetry";
}
uint32_t retryRemaining85(){
  uint32_t now=millis();
  if(!wifiUp85)return (remaining85(now,lastWiFi,wifiRetryDelay)+999)/1000;
  if(!mainSession85)return (remaining85(now,lastMQTT,mqttRetryDelay)+999)/1000;
  return 0;
}
// Called only by the loop owner. Never replay a printer command after a lost session.
void clearMainSession85(const char* reason){
  motionHomeSent894=false;
  if(inFlight!=PRINT_NONE){
    if(inFlight==PRINT_STOP)stopRequestedForJob=false;
    recordCommand(EV_COMMAND_UNKNOWN,inFlight);inFlight=PRINT_NONE;
    lastControlReport891="Disconnected - outcome unknown";showFeedback(lastControlReport891);
  }
  tlsClient.stop();(void)mqtt.connected();
  mainSession85=false;receivedData=false;stateSeen=false;lastStateReport=0;
  printer=PrinterData();resetAms();resetPreview();
  networkCause85=reason;uiDirty=true;
}
bool queueReconnect85(){
  uint32_t now=millis();
  if(demo80||!wifiReady85()||otaPending75||otaArmed()||otaWriting||
     pendingAction!=NO_ACTION||inFlight!=PRINT_NONE||fleetBusy75||previewBusy||telegramBusy||
     manualReconnect85||(manualUsed85&&now-manualReconnectAt85<15000UL))return false;
  manualReconnect85=true;manualUsed85=true;manualReconnectAt85=now;
  return true;
}
void serviceNetwork85(){
  uint32_t now=millis();
  bool wifi=wifiReady85();
  if(!wifi){
    if(wifiUp85){
      wifiUp85=false;++wifiLosses85;lastWiFi=now;wifiRetryDelay=WIFI_RETRY_MS;
      if(mainSession85)++mqttLosses85;
      clearMainSession85("Wi-Fi lost");
      Serial.println("Wi-Fi lost; waiting for router");
    }else if(mainSession85||receivedData||stateSeen){
      clearMainSession85("Wi-Fi unavailable");
    }
    manualReconnect85=false;
    if(!remaining85(now,lastWiFi,wifiRetryDelay)){
      lastWiFi=now;++wifiAttempts;WiFi.reconnect();
      wifiRetryDelay=nextBackoff85(wifiRetryDelay,esp_random());
      networkCause85="Wi-Fi retry";uiDirty=true;
    }
    return;
  }
  IPAddress ip=WiFi.localIP();
  if(!wifiUp85||!(ip==networkIp85)){
    bool changed=addressSeen85&&!(ip==networkIp85);
    if(changed)++ipChanges85;
    if(wifiUp85){
      if(mainSession85)++mqttLosses85;
      clearMainSession85("Local IP changed");
    }else networkCause85=changed?"Wi-Fi restored, new IP":"Wi-Fi connected";
    wifiUp85=true;addressSeen85=true;networkIp85=ip;wifiRetryDelay=WIFI_RETRY_MS;
    // Bind web listener again after a real address is acquired or changed.
    webServer.stop();webServer.begin();
    mqttRetryDelay=MQTT_RETRY_MS;lastMQTT=now-MQTT_RETRY_MS;
    Serial.printf("Web ready: http://%s\n",ip.toString().c_str());uiDirty=true;
  }
  if(manualReconnect85){
    manualReconnect85=false;
    if(!otaPending75&&!otaArmed()&&!otaWriting&&pendingAction==NO_ACTION&&
       inFlight==PRINT_NONE&&!fleetBusy75&&!previewBusy&&!telegramBusy){
      ++manualReconnects85;clearMainSession85("Manual MQTT reconnect");
      mqttRetryDelay=MQTT_RETRY_MS;lastMQTT=now-MQTT_RETRY_MS;
    }
  }
  if(mainSession85){
    if(!mqtt.connected()||!mqtt.loop()){
      ++mqttLosses85;clearMainSession85("MQTT session lost");
      lastMQTT=millis();return;
    }
    now=millis();
    // Includes a session that connected successfully but never delivered telemetry.
    uint32_t age=now-(receivedData?lastReport:sessionAt85);
    if(age>=STALE_MS){
      ++silentResets85;clearMainSession85("No telemetry for 90s");
      mqttRetryDelay=nextBackoff85(mqttRetryDelay,esp_random());lastMQTT=millis();
      return;
    }
    if(receivedData&&stateSeen)mqttRetryDelay=MQTT_RETRY_MS;
    if(!printerOnline()&&now-lastRequest>=REQUEST_RETRY_MS)requestStatus();
    return;
  }
  if(fleetBusy75||remaining85(now,lastMQTT,mqttRetryDelay))return;
  ++mqttAttempts;uint32_t connectAt=millis();connectMQTT();
  worstMqttConnect=max(worstMqttConnect,(uint32_t)(millis()-connectAt));
  lastMQTT=millis();
  if(mqtt.connected()){
    mainSession85=true;sessionAt85=lastMQTT;
    networkCause85="MQTT subscribed";
  }else{
    mqttRetryDelay=nextBackoff85(mqttRetryDelay,esp_random());
    networkCause85="MQTT connect failed";
  }
  // Existing protection: never interpret a key held during a TLS handshake as a new command.
  readEncoder();extraKey.begin();stopKey.begin();encKey.begin();uiDirty=true;
}

