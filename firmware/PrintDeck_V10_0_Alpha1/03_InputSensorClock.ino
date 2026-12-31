void IRAM_ATTR encoderISR() {
  portENTER_CRITICAL_ISR(&encMux);
  uint8_t next = (digitalRead(ENC_A_PIN) ? 2 : 0) | (digitalRead(ENC_B_PIN) ? 1 : 0);
  uint8_t transition = (encPrevious << 2) | next;
  if (next != encPrevious) {
    switch (transition) {
      case 0x1: case 0x7: case 0xE: case 0x8: ++encPartial; break;
      case 0x2: case 0xB: case 0xD: case 0x4: --encPartial; break;
      default: encPartial = 0; break; // missed/invalid two-bit transition
    }
    encPrevious = next;
    if (encPartial >= ENC_EDGES_PER_STEP) {
      if (encSteps < 24) ++encSteps;
      encPartial = 0;
    } else if (encPartial <= -ENC_EDGES_PER_STEP) {
      if (encSteps > -24) --encSteps;
      encPartial = 0;
    }
  }
  portEXIT_CRITICAL_ISR(&encMux);
}
int readEncoder() {
  portENTER_CRITICAL(&encMux);
  int steps = encSteps;
  encSteps = 0;
  portEXIT_CRITICAL(&encMux);
  return steps * ENC_DIRECTION;
}

// Button events only on debounced release; no action on held-at-start buttons.
struct DebouncedKey {
  int pin;
  bool raw = HIGH, stable = HIGH, armed = false;
  uint32_t changed = 0, downAt = 0;
  explicit DebouncedKey(int p) : pin(p) {}
  void begin() {
    pinMode(pin, INPUT_PULLUP);
    raw = stable = digitalRead(pin);
    armed = stable == HIGH;
    changed = millis();
  }
  int poll(uint32_t now, bool immediate=false) {
    bool reading = digitalRead(pin);
    if (reading != raw) { raw = reading; changed = now; }
    if (raw == stable || now - changed < 30) return 0;
    stable = raw;
    if (stable == LOW) { downAt = now; return immediate&&armed?1:0; }
    if (!armed) { armed = true; return 0; }
    if(immediate)return 0;
    return now - downAt >= 2000 ? 2 : 1;
  }
};
DebouncedKey encKey(ENC_SW_PIN), extraKey(EXTRA_SW_PIN), stopKey(STOP_SW_PIN);

void beginLocalHardware() {
  pinMode(ENC_A_PIN, INPUT_PULLUP);
  pinMode(ENC_B_PIN, INPUT_PULLUP);
  encKey.begin(); extraKey.begin(); stopKey.begin();
  encPrevious = (digitalRead(ENC_A_PIN) ? 2 : 0) | (digitalRead(ENC_B_PIN) ? 1 : 0);
  attachInterrupt(digitalPinToInterrupt(ENC_A_PIN), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_B_PIN), encoderISR, CHANGE);
  i2cReady = Wire.begin(SHT_SDA_PIN, SHT_SCL_PIN, 100000);
  if (i2cReady) Wire.setTimeOut(30);
  lastSensor = millis() - SENSOR_INTERVAL;
  // SNTP is asynchronous; no waiting for Internet during normal operation.
  if(!demo80)configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com");
}
void serviceSensor() {
  uint32_t now = millis();
  if (now - lastSensor < SENSOR_INTERVAL || !i2cReady) return;
  lastSensor = now;
  if (!shtInitialized) {
    shtInitialized = sht41.begin(&Wire);
    if (!shtInitialized) {
      noteSensor81(false,now);
      sensorValid = false;
      return;
    }
    sht41.setPrecision(SHT4X_HIGH_PRECISION);
    sht41.setHeater(SHT4X_NO_HEATER);
    Serial.println("SHT41 detected");
  }
  sensors_event_t rh, temp;
  bool ok = sht41.getEvent(&rh, &temp) && isfinite(temp.temperature) &&
            isfinite(rh.relative_humidity);
  noteSensor81(ok,now);
  sensorValid = ok;
  roomTemp = ok ? temp.temperature : NAN;
  roomHumidity = ok ? constrain(rh.relative_humidity, 0.0f, 100.0f) : NAN;
  uiDirty = true;
}
String roomTemperature() { return sensorValid ? String(roomTemp, 1) + " C" : String("--"); }
String roomRH() { return sensorValid ? String(roomHumidity, 1) + "%" : String("--"); }
bool clockReady() { return demo80||time(nullptr) >= 1704067200; }
String timeText(time_t epoch, const char* pattern) {
  struct tm local;
  char buffer[48];
  if (!localtime_r(&epoch, &local) || !strftime(buffer, sizeof(buffer), pattern, &local)) return "--";
  return String(buffer);
}
String currentTimeText(const char* pattern) { return clockReady() ? timeText(demo80?demoEpoch80():time(nullptr), pattern) : String("--"); }

