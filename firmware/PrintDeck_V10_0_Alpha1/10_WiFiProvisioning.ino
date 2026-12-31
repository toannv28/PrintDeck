// ---- WiFiManager onboarding ----
void generateSecrets() {
  // The AP password is fixed; CSRF token remains random per boot.
  snprintf(csrfToken, sizeof(csrfToken), "%08lX%08lX%08lX%08lX",
           (unsigned long)esp_random(), (unsigned long)esp_random(),
           (unsigned long)esp_random(), (unsigned long)esp_random());
}
void setupNetwork(bool forcePortal) {
  String reason = "Waiting for configuration...";
  bool force = forcePortal || !hasConfiguration();
  for (;;) {
    // Parameters outlive the local WiFiManager that references them.
    WiFiManagerParameter header("<hr><h2>PrintDeck V10.0 Alpha 1 | Quick setup</h2><p>1. Choose your 2.4 GHz Wi-Fi network and enter its password.<br>2. Enter the printer LAN IP, access code and serial number from the printer settings.<br>3. Choose HYBRID for monitoring only, or LAN if local controls are permitted by the printer.<br>4. Set an independent web password (recommended, 8-63 printable ASCII characters, no spaces).<br>5. Save and wait for the monitor to display its network address. Open Web QR from TFT Settings.</p><h3>Printer 1 (base) settings</h3>");
    WiFiManagerParameter ipParam("printer_ip", "Printer IP Address", PRINTER_IP, 63);
    WiFiManagerParameter codeParam("access_code", "LAN Access Code (blank = keep saved)",
                                   "", 31, "type='password' autocomplete='new-password'");
    WiFiManagerParameter serialParam("serial", "Printer Serial Number", SERIAL_NUMBER, 63);
    WiFiManagerParameter modeParam("conn82", "Connection policy (LAN or HYBRID)", connectionMode82==CONN82_LAN?"LAN":"HYBRID", 7);
    WiFiManagerParameter adminParam("admin80", "Web password (optional, blank keeps saved)", "", 63,"type='password' autocomplete='new-password'");
    WiFiManager wm;
    bool submitted = false;
    wm.setDebugOutput(false); // avoid logging credentials
    wm.setTitle("PrintDeck V10.0 Alpha 1");
    wm.setClass("invert");
    wm.setConnectTimeout(20);
    wm.setConfigPortalTimeout(0);
    wm.setBreakAfterConfig(false); // failed Wi-Fi credentials stay in portal
    const char* menu[] = {"wifi", "wifinoscan", "exit"};
    wm.setMenu(menu, 3);
    wm.addParameter(&header);
    wm.addParameter(&ipParam);
    wm.addParameter(&codeParam);
    wm.addParameter(&serialParam);
    wm.addParameter(&modeParam);
    wm.addParameter(&adminParam);
    wm.setAPCallback([&reason](WiFiManager*) {
      Serial.printf("Setup AP: %s at %s\n", AP_NAME, WiFi.softAPIP().toString().c_str());
      // Printed only over local USB serial for recovery if TFT is unavailable.
      Serial.printf("Setup AP password: %s\n", apPassword);
      drawSetupScreen(reason);
    });
    wm.setSaveConfigCallback([&submitted]() { submitted = true; });
    bool connected = force ? wm.startConfigPortal(AP_NAME, apPassword)
                           : wm.autoConnect(AP_NAME, apPassword);
    connected = connected && WiFi.status() == WL_CONNECTED;

    if (connected && submitted) {
      String ip = ipParam.getValue(), code = codeParam.getValue(), serial = serialParam.getValue();
      ip.trim(); code.trim(); serial.trim();
      if (!code.length()) code = ACCESS_CODE;
      String admin=adminParam.getValue(),modeText=modeParam.getValue();modeText.trim();modeText.toUpperCase();uint8_t mode;
      if (parseConnection82(modeText,mode)&&validConfig(ip, code, serial)&&(!admin.length()||validAdmin80(admin))) {
        // Normalize the address and never put raw user input in an HTML attribute.
        IPAddress parsed;
        parsed.fromString(ip.c_str());
        if (saveConnection82(mode)&&saveConfiguration(parsed.toString(), code, serial)&&(!admin.length()||saveAdmin80(admin))) {
          Serial.println("Printer configuration saved");
          break;
        }
        reason = "NVS save failed - retry";
      } else {
        reason = "Check printer details / mode / password";
      }
      // Reopen even if Wi-Fi has just connected. Do not replace old printer data.
      force = true;
      drawMessage("CHECK SETTINGS", reason, "Reopening setup...");
      delay(1200);
    } else if (connected && hasConfiguration() && !force) {
      break; // ordinary boot with previously saved Wi-Fi and printer settings
    } else {
      // Portal exit or unsuccessful connection. Existing valid settings may be
      // reused on the next autoConnect; an unconfigured unit always reopens AP.
      reason = "Connect to setup Wi-Fi";
      force = !hasConfiguration();
      delay(300);
    }
  }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());
}

