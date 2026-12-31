void setup() {
  Serial.begin(115200);
  bootAt=millis();beginRecovery75();logOtaPartitions();
  Serial.printf("PSRAM: %s, %lu bytes\n", psramFound()?"ON":"OFF",(unsigned long)ESP.getPsramSize());
  pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);
  pinMode(ENC_SW_PIN,INPUT_PULLUP);pinMode(STOP_SW_PIN,INPUT_PULLUP);
  bool requestDemo=esp_reset_reason()==ESP_RST_SW&&demoRequest80==DEMO80_MAGIC&&demoRequestCheck80==~DEMO80_MAGIC;
  demoRequest80=0;demoRequestCheck80=0;
  delay(120);bool held1=digitalRead(ENC_SW_PIN)==LOW,stop1=digitalRead(STOP_SW_PIN)==LOW;
  delay(120);bool encHeld=held1&&digitalRead(ENC_SW_PIN)==LOW;
  bool stopHeld=stop1&&digitalRead(STOP_SW_PIN)==LOW;
  bool recoveryPortal80=encHeld&&stopHeld&&!otaPending75;
  demo80=!otaPending75&&!recoveryPortal80&&(requestDemo||(encHeld&&!stopHeld));
  if(demo80)WiFi.mode(WIFI_OFF);
  tft.init(); // uses existing TFT_eSPI pin configuration
  tft.setRotation(1); // change to 3 only if your existing screen is upside down
  tft.fillScreen(BG);
  if (tft.width() != SCREEN_W || tft.height() != SCREEN_H) {
    Serial.printf("Expected 320x240, actual %dx%d. Check TFT_eSPI setup.\n", tft.width(), tft.height());
  }
  if(tft.width()==SCREEN_W&&tft.height()==SCREEN_H){
#if VISUAL_COLOR_DEPTH == 16
    if(psramFound()&&ESP.getFreePsram()>=1024UL*1024UL){
      size_t before=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
      spr.setColorDepth(16);visualFramebuffer=spr.createSprite(SCREEN_W,SCREEN_H);
      size_t after=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
      if(visualFramebuffer&&before>after&&before-after>65536UL){spr.deleteSprite();visualFramebuffer=nullptr;}
      if(visualFramebuffer)visualColorDepth=16;
    }
#endif
    if(!visualFramebuffer){spr.setColorDepth(8);visualFramebuffer=spr.createSprite(SCREEN_W,SCREEN_H);visualColorDepth=8;}
    spriteReady=visualFramebuffer!=nullptr;
  }
  Serial.printf("Visual sprite: %u-bit, %s\n",(unsigned)visualColorDepth,spriteReady?"ready":"unavailable");
  if (!spriteReady) Serial.println("Dashboard unavailable: check display size / sprite RAM");
  drawMessage("PRINTDECK", "Starting V10.0 A1...", demo80?"Offline demonstration":"Connecting Wi-Fi");
  loadUiSettings();
  beginBacklight();serviceUiSettings();if(!safeMode75)drawStartupAnimation();
  if(demo80){beginDemo80();return;}
  loadConfiguration();loadAdmin80();bool firstRun80=!hasConfiguration();loadConnection82(!firstRun80);
  bool forcePortal = consumeSetupFlag()||recoveryPortal80;
  if(firstRun80){drawMessage("WELCOME TO PRINTDECK","Set up Wi-Fi and printer","Read AP details on next screen");delay(1200);}
  WiFi.mode(WIFI_STA);
  generateSecrets();
  if(forcePortal||firstRun80)setupNetwork(forcePortal);
  else{
    WiFi.setAutoReconnect(true);
    WiFi.begin(); // use ESP32's previously saved station SSID/password
    Serial.println("Saved Wi-Fi: connecting in background");
  }
  loadFleet88(forcePortal||firstRun80);
  loadAnalytics();loadDaily();loadIntelligence87();loadConnectedSettings();
  if(active88)strlcpy(printerName,config88(active88).name,sizeof(printerName));
  loadAutomationSettings();loadLedStyle();migratePreparingRainbow();loadEventLog();loadNoticeOptions();loadPerformance75();loadCompanion83();

  // LAN TLS is encrypted but does not authenticate the printer certificate.
  // For production, replace with tlsClient.setCACert(trustedPrinterCA).
  tlsClient.setInsecure();
  tlsClient.setHandshakeTimeout(6);
  reportTopic = String("device/") + SERIAL_NUMBER + "/report";
  requestTopic = String("device/") + SERIAL_NUMBER + "/request";
  mqtt.setServer(PRINTER_IP, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setKeepAlive(30);
  mqtt.setSocketTimeout(3);
  if (!mqtt.setBufferSize(32768)) Serial.println("MQTT buffer failed; large packets may be dropped");
  setupWebServer();
  beginLocalHardware();
  touchUi();
  if(firstRun80&&spriteReady){guide80Step=0;screenPage=PAGE_GUIDE80;}
  if (spriteReady) drawActivePage();
  else drawMessage("DISPLAY ERROR", "Check TFT_eSPI / sprite RAM", "See USB Serial");
  lastMQTT = millis() - MQTT_RETRY_MS;
  lastWiFi = millis();readyAt75=millis();if(!readyAt75)readyAt75=1;
}
void loop() {
  tickUptime80();
  if(demo80){loopDemo80();return;}
  loopCount75++;serviceRecovery75();
  sampleHealth();
  serviceSoak81(false);
  checkResetButton();
  webServer.handleClient();
  if(otaRestart) { delay(800); ESP.restart(); return; }
  // An interrupted HTTP body may leave an open Update; abort before other tasks.
  if(otaWriting) { abortOta("Incomplete HTTP upload"); uiDirty=true; }
  if(otaAttempt){otaAttempt=false;otaAuthorized=false;otaEnded=false;otaFailed=false;}
  if (pendingAction != NO_ACTION) {
    delay(350); // allow HTTP response to be sent before restarting
    if (pendingAction == FACTORY_RESET) factoryReset();
    if(pendingAction==SWITCH_PRINTER88){drawMessage("SWITCHING PRINTER","Restarting monitor only","No printer command sent");}
    else drawMessage("DEVICE SETUP", "Restarting configuration...", "Read AP details on TFT");
    mqtt.disconnect();
    tlsClient.stop();
    delay(400);
    while (digitalRead(RESET_BUTTON_PIN) == LOW) delay(20);
    ESP.restart();
    return;
  }
  uint32_t now = millis();
  serviceNetwork85();
  // Redraw the Printer page promptly on a thermal transition, even in low-power UI mode.
  static uint8_t previousThermal893=0;
  uint8_t currentThermal893=thermalModes893();
  if(currentThermal893!=previousThermal893){
    previousThermal893=currentThermal893;
    if(screenPage==PAGE_PRINTER&&!saverActive)uiDirty=true;
  }
  serviceSensor();
  serviceEnvironmentAlert();
  serviceHistory();
  serviceAnalytics();
  serviceFinish83();
  serviceCommand();
  serviceAlert();
  serviceEventLog();
  serviceExtraNotices();
  serviceReliability();
  serviceOtaArm();
  serviceTemperatureEditor();
  serviceInputs();
  serviceTelegram();
  servicePreview();
  serviceFleet75();
  serviceDiscovery83();
  serviceScreensaver();
  serviceExternalStrip();
  serviceUiSettings();
  serviceEventSave();saveErrors87();
  now = millis();
  bool motion75=slideDirection||(screenPage==PAGE_PRINTER&&!saverActive&&progressAnimating);
  uint32_t interval75=refreshInterval75(uiDirty,motion75,saverActive,personal.effect==SAVER_CLEAN,alertKind!=ALERT_NONE);
  if(!saverActive&&screenPage==PAGE_AMS&&printerOnline()&&activeTray>=0&&activeTray!=255)interval75=min(interval75,(uint32_t)250);
  // Expensive animated frames get a duty-cycle budget; never throttle a user input or warning.
  if(!uiDirty&&!slideDirection&&alertKind==ALERT_NONE&&(motion75||saverActive))
    interval75=max(interval75,min((uint32_t)600,(uint32_t)(lastRenderCost75*2)));
  if (spriteReady&&now-lastDraw>=interval75) {
    lastDraw=now;uiDirty=false;uint32_t renderAt=millis();drawActivePage();renderCount75++;
    lastRenderCost75=millis()-renderAt;worstRender75=max(worstRender75,lastRenderCost75);
  }
  delay(5);
}
