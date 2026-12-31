// ---- Factory reset ----
// Hold BOOT for 5 seconds while running, release before restart.
void factoryReset() {
  drawMessage("FACTORY RESET", "Clearing Wi-Fi and printer settings", "Release BOOT to restart");
  Preferences prefs;
  bool ok = prefs.begin(NVS_NAMESPACE, false);
  if (ok) { ok = prefs.clear(); prefs.end(); }
  mqtt.disconnect();
  tlsClient.stop();
  webServer.stop();
  WiFi.mode(WIFI_STA);
  bool wifiErased = WiFi.disconnect(true, true);
  if (!wifiErased) Serial.println("Wi-Fi erase reported failure; verify after restart");
  Serial.println(ok ? "Printer configuration erased" : "NVS clear failed");
  if (!ok) drawMessage("RESET ERROR", "Could not clear NVS", "Check serial / erase flash");
  delay(800);
  while (digitalRead(RESET_BUTTON_PIN) == LOW) delay(20);
  ESP.restart();
}
void checkResetButton() {
  if (digitalRead(RESET_BUTTON_PIN) == LOW) {
    if (!buttonPressed) { buttonPressed = true; buttonPressTime = millis(); }
    if (millis() - buttonPressTime >= RESET_HOLD_MS) factoryReset();
  } else {
    buttonPressed = false;
  }
}

