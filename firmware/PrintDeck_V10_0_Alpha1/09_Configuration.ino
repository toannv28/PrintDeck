// ---- Persistent printer configuration ----
// WiFiManager/ESP32 stores Wi-Fi credentials separately in Wi-Fi NVS.
// Save printer fields together in one JSON blob (one NVS key).
bool validConfig(const String& ipText, const String& code, const String& serial) {
  IPAddress ip;
  if (!ip.fromString(ipText.c_str()) || ip[0] == 0 || ip[0] == 127 ||
      ip[0] >= 224) return false;
  if (!code.length() || code.length() >= sizeof(ACCESS_CODE) ||
      !serial.length() || serial.length() >= sizeof(SERIAL_NUMBER)) return false;
  for (unsigned i = 0; i < code.length(); ++i) {
    char c = code[i];
    if (c < 33 || c > 126) return false;
  }
  for (unsigned i = 0; i < serial.length(); ++i) {
    char c = serial[i];
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
          (c >= '0' && c <= '9'))) return false;
  }
  return true;
}
bool hasConfiguration() { return validConfig(PRINTER_IP, ACCESS_CODE, SERIAL_NUMBER); }
void applyConfig(const String& ip, const String& code, const String& serial) {
  ip.toCharArray(PRINTER_IP, sizeof(PRINTER_IP));
  code.toCharArray(ACCESS_CODE, sizeof(ACCESS_CODE));
  serial.toCharArray(SERIAL_NUMBER, sizeof(SERIAL_NUMBER));
}
bool loadConfiguration() {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) return false;
  String raw = prefs.getString("printer", "");
  // Read older V3 keys if present.
  if (!raw.length()) {
    String ip = prefs.getString("printer_ip", "");
    String code = prefs.getString("access_code", "");
    String serial = prefs.getString("serial", "");
    prefs.end();
    if (!validConfig(ip, code, serial)) return false;
    applyConfig(ip, code, serial);
    return true;
  }
  prefs.end();
  JsonDocument doc;
  if (deserializeJson(doc, raw)) return false;
  String ip = doc["ip"] | "";
  String code = doc["code"] | "";
  String serial = doc["serial"] | "";
  if (!validConfig(ip, code, serial)) return false;
  applyConfig(ip, code, serial);
  return true;
}
bool saveConfiguration(const String& ip, const String& code, const String& serial) {
  if (!validConfig(ip, code, serial)) return false;
  JsonDocument doc;
  doc["ip"] = ip; doc["code"] = code; doc["serial"] = serial;
  String raw;
  serializeJson(doc, raw);
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) return false;
  bool ok = prefs.putString("printer", raw) > 0;
  // Arduino Preferences::putString returns the length written, excluding NUL.
  if (ok) {
    ok = prefs.getString("printer", "") == raw;
  }
  prefs.end();
  if (ok) applyConfig(ip, code, serial);
  return ok;
}
bool consumeSetupFlag() {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) return false;
  bool force = prefs.getBool("setup_next", false);
  if (force) prefs.remove("setup_next");
  prefs.end();
  return force;
}
bool markSetupNext() {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) return false;
  bool ok = prefs.putBool("setup_next", true) == 1;
  prefs.end();
  return ok;
}

