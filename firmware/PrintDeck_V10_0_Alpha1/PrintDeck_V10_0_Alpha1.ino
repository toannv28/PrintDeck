// PrintDeck V10.0 Alpha 1 - Modular Foundation (baseline V9.0.1)
// TFT pin mapping is provided only by your existing TFT_eSPI setup.
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <strings.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ctype.h>
#include <WiFiManager.h>
#include <Preferences.h>
#include <WebServer.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <TFT_eSPI.h>
#include <esp_system.h>
#include <esp_attr.h>
#include <esp_arduino_version.h>
#if ESP_ARDUINO_VERSION_MAJOR >= 3
#include <esp32-hal-rmt.h>
#endif
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <Update.h>
#include <Wire.h>
#include <Adafruit_SHT4x.h>
#include <time.h>
#include <math.h>
#include <initializer_list>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <mbedtls/ssl.h>
#include <mbedtls/version.h>
#include <mbedtls/net_sockets.h>
#include <esp_idf_version.h>
#if ESP_IDF_VERSION_MAJOR >= 6
#include <psa/crypto.h>
#else
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
#endif
#include <lwip/sockets.h>
#include <lwip/inet.h>
#include <errno.h>
#include <new>

#if __has_include(<esp_random.h>)
#include <esp_random.h>
#endif
#include "src/hardware/BoardMini.h"
#include "src/core/CoreConfig.h"
#include "src/core/TelemetryRules.h"

// Define custom parameter types before the first function so the Arduino
// sketch preprocessor can generate prototypes safely.
struct PersonalStyle {
  uint32_t magic,colors[5],bubbleA,bubbleB;
  uint8_t effect,count,speed,strength,customBubbles,showFlags,bootStyle;
  char brand[25];
};
bool validPersonal(const PersonalStyle& p);
bool savePersonal(const PersonalStyle& v);
void exportPersonalJson(JsonObject o,const PersonalStyle& p);
bool readPersonalJson(JsonObjectConst o,PersonalStyle& v);

// V7.5 custom types and exact prototypes before Arduino's first function.
constexpr uint32_t PERF75_MAGIC=0x75355031,FLEET75_MAGIC=0x75354631,RECOVERY75_MAGIC=0x75355231;
struct Perf75 {uint32_t magic;uint8_t mode,autoIdle,idleTft,idleLed,pollSeconds,textOnly;};
struct FleetConfig75 {uint8_t enabled;char name[33],ip[16],code[32],serial[64];};
struct FleetStore75 {uint32_t magic;FleetConfig75 slots[2];}; // legacy NVS migration only
constexpr uint8_t FLEET_N88=4;
constexpr uint32_t FLEET_MAGIC88=0x88304631;
struct FleetStore88 {uint32_t magic;FleetConfig75 slots[3];uint8_t mode[3];};
struct FleetSelection88 {uint32_t magic;char serial[64];uint8_t slot;};
FleetStore88 fleet88={FLEET_MAGIC88,{}, {1,1,1}};
FleetConfig75 base88{};
uint8_t active88=0,fleetFocus88=0;
bool confirmFleet88=false,selectionFault88=false;
uint32_t confirmAt88=0;
const FleetConfig75& config88(uint8_t slot);
bool validFleetStore88(const FleetStore88& f);
bool saveFleet88(const FleetStore88& f);
void loadFleet88(bool forceBase);
bool selectPrinter88(uint8_t slot);

struct FleetSample75 {
  uint32_t at=0;uint8_t slot=0,status=0;bool seen=false,error=false,hms=false;
  char state[24]="UNKNOWN";int progress=-1,remaining=-1,stage=-1;float nozzle=-1,bed=-1;
};
struct FleetJob75 {FleetConfig75 cfg;uint8_t slot;};
void passiveNotice88(uint8_t slot,const FleetSample75& sample);
struct Recovery75 {uint32_t magic;uint8_t earlyCrashes,stable;};
RTC_NOINIT_ATTR Recovery75 recovery75;
Perf75 perf75={PERF75_MAGIC,0,0,30,10,45,0};
FleetSample75 fleetSamples75[FLEET_N88];
QueueHandle_t fleetQueue75=nullptr;
bool fleetBusy75=false,safeMode75=false,otaPending75=false,otaVerifyTried75=false;
uint8_t fleetSlot75=0,fleetNext75=0;
uint32_t fleetLast75[FLEET_N88]={},fleetLaunch75=0,fleetSuccess75=0,fleetFailure75=0;
uint32_t readyAt75=0,loopCount75=0,renderCount75=0,fullPush75=0,partialPush75=0,skipPush75=0,worstRender75=0,lastRenderCost75=0,mqttReports75=0,mqttErrors75=0;
// V9.0 boot-session counters; no NVS writes or extra network requests.
uint32_t dashboardOk90=0,dashboardError90=0,dashboardPeak90=0;
uint32_t dashboardBuildMax901=0;
const char* otaCheck75="Not checked";
bool validPerf75(const Perf75& v);
bool validFleet75(const FleetConfig75& v);
void exportPerf75(JsonObject o,const Perf75& v);
bool parsePerf75(JsonObjectConst o,Perf75& v);
void loadPerformance75();
bool optionalMemory75();
bool fleetNetworkWindow75();
bool idleScene75();
#if defined(CONFIG_APP_ROLLBACK_ENABLE) && CONFIG_APP_ROLLBACK_ENABLE
extern "C" bool verifyRollbackLater();
#endif
void beginRecovery75();
void serviceRecovery75();
uint32_t refreshInterval75(bool dirty,bool motion,bool saver,bool staticSaver,bool alarm);
const char* perfName75();
void fleetCallback75(char* topic,byte* payload,unsigned int length);
void fleetWorker75(void* arg);
bool fleetFresh75(int i);
const char* fleetStatus75(int i);
void serviceFleet75();
void drawFleet75();
void exportFleet75(JsonArray out);
const char* fleetGate75();
void setup75Routes();

// V8.0: declare all custom types and exact prototypes before any sketch function.
constexpr uint32_t PROFILE80_MAGIC=0x80305031,DEMO80_MAGIC=0x80304431;
struct DisplayProfile80 {
  uint32_t magic;char name[25];
  uint8_t theme,clock,brightness,dim,saver,nightStart,nightEnd,autoTheme,night,nightAuto,cycle;
  PersonalStyle personalStyle;
};
RTC_NOINIT_ATTR uint32_t demoRequest80,demoRequestCheck80;
bool demo80=false,demoAuto80=true,demoAms80=true;
uint8_t demoPage80=0,demoPhase80=1,guide80Step=0;
uint32_t demoPhaseAt80=0,demoLast80=0,demoTurns80=0,demoClicks80=0,demoPause80=0,demoStop80=0;
bool testSensorSeen80=false,testSensorOK80=false;
float testTemp80=NAN,testRh80=NAN;
char adminPassword80[64]="";
uint64_t uptime80Ms=0;uint32_t uptime80Prev=0;
bool validAdmin80(const String& s);
const char* adminSecret80();
void loadAdmin80();
bool saveAdmin80(const String& s);
void tickUptime80();
time_t demoEpoch80();
bool allowDemo80();
void startDemoReboot80();
void drawGuide80();
void drawDemoEntry80();
void demoSetPhase80(uint8_t phase);
void demoFilament80();
void updateDemo80();
void drawDemoModel80();
void drawHardware80();
void beginDemo80();
void exitDemo80();
void loopDemo80();
bool validProfile80(const DisplayProfile80& v);
const char* profileKey80(int slot);
bool readProfile80(int slot,DisplayProfile80& v);
bool storeProfile80(int slot,const String& name);
bool applyProfile80(int slot);
void setup80Routes();

// Hardware Edition: passive, RAM-only soak test. No new task, network request or flash write.
constexpr uint8_t SOAK81_CAP=97;
struct SoakPoint81 {
  uint32_t seconds,freeBytes,largestBytes,maxGap,sensorErrors,ledErrors;
  int16_t rssi;uint8_t flags;
};
struct SoakRun81 {
  uint32_t target=0,elapsed=0,prev=0,loopPrev=0,maxGap=0;
  uint32_t live=0,offline=0,unknown=0,losses=0;
  uint32_t minFree=UINT32_MAX,minBlock=UINT32_MAX,startFree=0,startBlock=0,endFree=0,endBlock=0;
  uint32_t sensorBase=0,sensorOkBase=0,ledBase=0,ledOkBase=0,mqttBase=0,wifiBase=0;
  uint32_t sensorErrors=0,sensorReads=0,ledErrors=0,ledFrames=0,mqttRetries=0,wifiRetries=0;
  uint32_t webErrorBase=0,jsonErrorBase=0,webErrors=0,jsonErrors=0;
  uint8_t state=0,flags=0,count=0; // 0 never run, 1 running, 2 complete, 3 stopped
};
SoakRun81 soak81;
SoakPoint81 soakPoints81[SOAK81_CAP]{};
uint32_t sensorReadOK81=0,sensorReadFail81=0,sensorFailStreak81=0,lastSensorGood81=0;
void noteSensor81(bool ok,uint32_t now);
void advanceSoak81(SoakRun81& run,uint32_t now,uint8_t flags);
void storeSoakPoint81(uint32_t freeBytes,uint32_t largest,int16_t rssi);
uint8_t healthFlags81();
void startSoak81(uint32_t hours);
void serviceSoak81(bool stop);
String duration81(uint32_t ms);
void setup81Routes();

// V8.2 connection policy. Both modes use the configured printer's LOCAL MQTT.
// This is a manually selected client policy, not detection of printer cloud mode.
constexpr uint8_t CONN82_LAN=0,CONN82_HYBRID=1;
uint8_t connectionMode82=CONN82_HYBRID; // fail closed until config loads
uint32_t blockedCommands82=0,statusRequests82=0,statusPublished82=0;
int lastMqttResult82=-101; // -101: not attempted, -100: subscribe failed
bool parseConnection82(const String& text,uint8_t& mode);
bool printerWrites82();
const char* connectionName82();
bool saveConnection82(uint8_t mode);
void loadConnection82(bool legacyConfig);
bool changeConnection82(uint8_t mode);
void setup82Routes();

// V8.6 Companion: optional local tools; no new printer write commands.
struct Companion83 {
  uint32_t magic;uint16_t finishSeconds;uint8_t favorites[3];uint8_t reserved;
};
constexpr uint32_t COMPANION83_MAGIC=0x83304331;
Companion83 companion83={COMPANION83_MAGIC,0,{2,5,6},0};
uint8_t favoriteIndex83=0;
bool finishActive83=false;uint32_t finishAt83=0;
struct Discovery83 {
  char serial[64],model[32];uint8_t ip[4];
};
constexpr uint8_t DISCOVERY83_MAX=8;
Discovery83 discovered83[DISCOVERY83_MAX]{};
uint8_t discoveryCount83=0,discoveryState83=0; // idle, listening, done, unavailable
uint32_t discoveryAt83=0;
WiFiUDP discoveryUdp83;
bool validCompanion83(const Companion83& v);
void loadCompanion83();
bool saveCompanion83(const Companion83& v);
void exportCompanion83(JsonObject o,const Companion83& v);
bool parseCompanion83(JsonObjectConst o,Companion83& v);
void serviceFinish83();
bool timedFinish83(uint32_t now);
void drawQr83();
void drawFocus83();
void drawFavorites83();
void favoriteAction83();
uint8_t qrMul83(uint8_t a,uint8_t b);
void qrCell83(uint8_t (&m)[25][25],int x,int y,bool dark);
const char* favoriteName83(uint8_t n);
bool encodeQr83(const char* text,uint8_t (&matrix)[25][25]);
bool parseDiscovery83(char* packet,Discovery83& out);
bool startDiscovery83();
void serviceDiscovery83();
void setup83Routes();




constexpr int SCREEN_W = pd_board::screenWidth, SCREEN_H = pd_board::screenHeight;
constexpr int RESET_BUTTON_PIN = pd_board::resetButton;  // BOOT button, NOT a display pin
constexpr uint32_t RESET_HOLD_MS = 5000;
constexpr uint32_t WIFI_RETRY_MS = 15000, MQTT_RETRY_MS = 5000;
constexpr uint32_t REQUEST_RETRY_MS = 60000;
constexpr uint16_t MQTT_PORT = 8883;
uint16_t BG = 0x0862, CARD = 0x1925;
uint16_t GREEN = 0x07F0;
uint16_t FG = 0xFFFF, GRAY = 0x9D34, ORANGE = 0xFD20;
uint16_t RED = 0xF800, TRACK = 0x31A6;
const char* AP_NAME = "PrintDeck-Setup";
const char* NVS_NAMESPACE = "bambu-config";

TFT_eSPI tft;
TFT_eSprite spr(&tft);
WiFiClientSecure tlsClient;
PubSubClient mqtt(tlsClient);
WebServer webServer(80);

struct HmsNotice { uint32_t attr=0, code=0; };
constexpr int HMS_LIMIT=4;
struct PrinterData {
  float nozzle = -1, nozzleTarget = -1, bed = -1, bedTarget = -1;
  int progress = -1, remaining = -1, layer = -1, totalLayer = -1, speed = -1;
  int stage = -1; // MQTT stg_cur; -1 means unknown, not an inferred printer command state
  int speedLevel=-1, partFan=-1, hotendFan=-1, light=-1;
  uint32_t speedAt=0, lightAt=0, nozzleTargetAt=0, bedTargetAt=0, nozzleAt=0, bedAt=0;
  HmsNotice hms[HMS_LIMIT];
  uint8_t hmsCount=0;
  uint16_t hmsTotal=0;
  bool hmsKnown=false, errorKnown=false;
  uint32_t printError=0, hmsDigest=0;
  String state = "WAITING", filename = "--";
};
PrinterData printer;
char PRINTER_IP[64] = "", ACCESS_CODE[32] = "", SERIAL_NUMBER[64] = "";
constexpr char apPassword[] = "PrintDk!"; // fixed Wi-Fi password for setup AP only
static_assert(sizeof(apPassword)==9,"Setup AP password must be 8 characters");
char csrfToken[33] = "";
String reportTopic, requestTopic;
uint32_t lastMQTT = 0, lastWiFi = 0, lastDraw = 0, lastReport = 0, lastRequest = 0;
uint32_t wifiRetryDelay=WIFI_RETRY_MS,mqttRetryDelay=MQTT_RETRY_MS;
uint32_t mqttAttempts=0,wifiAttempts=0;
// V8.6: transport recovery, separate Wi-Fi and MQTT state. No stored policy changes.
bool wifiUp85=false,addressSeen85=false,mainSession85=false,manualReconnect85=false,manualUsed85=false;
IPAddress networkIp85;
uint32_t sessionAt85=0,wifiLosses85=0,mqttLosses85=0,silentResets85=0,ipChanges85=0;
uint32_t manualReconnectAt85=0,manualReconnects85=0;
const char* networkCause85="Starting";
bool wifiReady85();
const char* networkStage85();
uint32_t retryRemaining85();
void serviceNetwork85();
bool queueReconnect85();

uint32_t bootAt=0;
bool receivedData = false, spriteReady = false, buttonPressed = false;
uint32_t buttonPressTime = 0;
enum PendingAction { NO_ACTION, RECONFIGURE, FACTORY_RESET, SWITCH_PRINTER88 };
PendingAction pendingAction = NO_ACTION;
// Explicit prototypes avoid Arduino sketch-preprocessor issues with default
// parameters and the custom action enum.
void textAt(const String& value, int x, int y, uint16_t color, int font = 2);
void centerText(const String& value, int x, int y, uint16_t color, int font = 2);
void handleAction(PendingAction action);

// ---- Local UI: clock, environmental sensor, encoder, printer controls ----
constexpr int SHT_SDA_PIN = pd_board::shtSda, SHT_SCL_PIN = pd_board::shtScl;
constexpr int ENC_A_PIN = pd_board::encoderA, ENC_B_PIN = pd_board::encoderB, ENC_SW_PIN = pd_board::encoderSwitch, EXTRA_SW_PIN = pd_board::pauseResume, STOP_SW_PIN = pd_board::stop;
constexpr int ENC_EDGES_PER_STEP = pd_board::encoderEdgesPerStep;
constexpr int ENC_DIRECTION = pd_board::encoderDirection;
constexpr uint32_t SENSOR_INTERVAL = 2000, CONTROL_FRESH_MS = 20000;
constexpr uint32_t COMMAND_TIMEOUT = 15000;
uint16_t NOZZLE_COLOR = 0xC43F, BED_COLOR = 0x3DFF;

constexpr bool auxPin(int p) {
  return p == SHT_SDA_PIN || p == SHT_SCL_PIN || p == ENC_A_PIN ||
         p == ENC_B_PIN || p == ENC_SW_PIN || p == EXTRA_SW_PIN || p == STOP_SW_PIN;
}
#ifdef TFT_MOSI
static_assert(!auxPin(TFT_MOSI), "TFT MOSI conflicts with new peripherals");
#endif
#ifdef TFT_SCLK
static_assert(!auxPin(TFT_SCLK), "TFT SCLK conflicts with new peripherals");
#endif
#ifdef TFT_DC
static_assert(!auxPin(TFT_DC), "TFT DC conflicts with new peripherals");
#endif
#ifdef TFT_RST
static_assert(!auxPin(TFT_RST), "TFT RST conflicts with new peripherals");
#endif
#ifdef TFT_CS
static_assert(!auxPin(TFT_CS), "TFT CS conflicts with new peripherals");
#endif
#ifdef TFT_BL
static_assert(!auxPin(TFT_BL), "TFT BL conflicts with new peripherals");
#endif
#ifdef TFT_MISO
static_assert(!auxPin(TFT_MISO), "TFT MISO conflicts with new peripherals");
#endif
static_assert(!auxPin(RESET_BUTTON_PIN), "BOOT conflicts with peripheral");

Adafruit_SHT4x sht41;
bool shtInitialized = false, sensorValid = false, i2cReady = false;
float roomTemp = NAN, roomHumidity = NAN;
uint32_t lastSensor = 0;
bool stateSeen = false;
uint32_t lastStateReport = 0;
bool uiDirty = true;

enum ScreenPage { PAGE_PRINTER, PAGE_AMS, PAGE_STATUS, PAGE_ROOM, PAGE_SETTINGS, PAGE_CONTROL, PAGE_DIAGNOSTICS, PAGE_TEMPERATURE, PAGE_HISTORY, PAGE_ANALYTICS, PAGE_EVENTS, PAGE_QUICK, PAGE_FLEET, PAGE_GUIDE80, PAGE_DEMO_ENTRY80, PAGE_QR83, PAGE_FOCUS83, PAGE_FAV83 };
ScreenPage screenPage=PAGE_PRINTER;
constexpr int PAGE_COUNT=5, MENU_COUNT=5, SETTINGS_COUNT=24, PRINTER_ITEM_COUNT=5;
bool printerEditing=false;
int printerItem=0;
uint32_t revealStarted=0;
bool revealCode=false;
char printerName[33]="Bambu Lab A1";
bool autoCycle=false;
uint32_t lastCycle=0;
int menuIndex = 0;
enum PrintAction { PRINT_NONE, PRINT_PAUSE, PRINT_RESUME, LIGHT_ON, LIGHT_OFF,
                   SPEED_SILENT, SPEED_STANDARD, SPEED_SPORT, SPEED_LUDICROUS, PRINT_STOP, SET_NOZZLE, SET_BED, WEB_HOME892, WEB_JOG892 };
const char* actionLabel(PrintAction a);
int speedTarget(PrintAction a);
bool isLightAction(PrintAction a);
bool commandObserved(PrintAction a);
PrintAction inFlight = PRINT_NONE;
uint32_t commandSent = 0, lastCommandStatus = 0, sequenceNumber = 1000;
bool askedCommandStatus = false;
constexpr int NOZZLE_MIN_C=50,NOZZLE_MAX_C=300,BED_MIN_C=30,BED_MAX_C=100;
int temperatureDraft=0,temperatureBase=0,commandTemperature=-1;
bool editNozzle=true;
String temperatureState,temperatureFile,temperatureTask;
int historyIndex=0;
bool isTemperatureAction(PrintAction a);
bool temperatureAvailable(bool nozzle);
bool temperatureContextValid();
int stepTemperature(int value,int delta,bool nozzle,bool active);
void openTemperature(bool nozzle);
void drawTemperatureScreen();
void drawPrintHistory();
void serviceTemperatureEditor();
String commandFeedback = "", commandFile = "", commandTask = "";
uint32_t feedbackStarted = 0;
// Shared command transport; web context is RAM-only and never writes GPIO or NVS.
bool webControlSeen891=false;
uint32_t webControlViewAt891=0;
const char* lastControlReport891="No command sent";
bool publishValidatedAction891(PrintAction action,int target);
PrintAction webAction891(const String& action);
// V8.9.4: Home/jog cooldown and fresh idle telemetry; no proof of position or completion.
constexpr uint32_t HOME_WAIT894=45000UL,JOG_WAIT894=3000UL;
bool motionHomeSent894=false;
uint32_t motionHomeSentAt894=0,motionGeneration892=0;
bool isMotion892(PrintAction a);
bool motionIdle892();
bool motionHomeCurrent892();
void serviceMotion892();
bool motionAllowed892();
uint32_t motionWait894();
bool publishMotion892(const String& action,uint32_t step);

void requestStatus();
void drawActivePage();
void drawRoomScreen();
void drawControlScreen();
void drawDiagnostics();
void showFeedback(const String& text);
void drawDashboard();
bool printerOnline();
void resetPreview();
void mergePreview(JsonObjectConst p);
void servicePreview();
bool previewReady();
void openControl();
bool canSend(PrintAction action);
void serviceCommand();
void dispatchAction(PrintAction action);
PrintAction togglePauseAction();
void serviceAnalytics();
void loadAnalytics();
void loadConnectedSettings();
void serviceTelegram();
void setupConnectedRoutes();
bool queueNotice(const char* event,bool photo);
bool telegramBusy=false, stopRequestedForJob=false;
uint32_t noticeQueued=0,noticeSent=0,noticeFailed=0,noticeDropped=0,noticeMuted=0;
bool tgMilestones=false,tgRecovery=false,tgResume=false;
uint8_t quickIndex=0,eventIndex=0;
bool manualSaver=false;
// V8.9 RAM-only display event latch: unknown/stale reports do not reset it.
int8_t observedJobPhase89=-1;
uint32_t saverWakeCount89=0,uiSaveErrors89=0;
bool uiSaveRetry89=false;
enum EventType : uint8_t { EV_BOOT, EV_ONLINE, EV_OFFLINE, EV_STATE, EV_WARNING, EV_CLEARED, EV_ROOM_WARN, EV_ROOM_OK, EV_COMMAND_SENT, EV_COMMAND_OK, EV_COMMAND_UNKNOWN, EV_COMMAND_FAILED, EV_MILESTONE, EV_COUNT };
void recordEvent(EventType type,const char* detail,int progress);
void recordCommand(EventType type,PrintAction action);
void serviceEventLog();
void loadEventLog();
void serviceEventSave();
void serviceReliability();
void drawEventLog();
void drawQuickSettings();
void quickAction();
void serviceExtraNotices();
void loadNoticeOptions();

portMUX_TYPE encMux = portMUX_INITIALIZER_UNLOCKED;
volatile uint8_t encPrevious = 0;
volatile int8_t encPartial = 0;
volatile int16_t encSteps = 0;
void IRAM_ATTR encoderISR();
// V6 UI state (no changes to the verified TFT or peripheral pin mapping).
constexpr uint16_t rgb65(uint8_t r,uint8_t g,uint8_t b){return (uint16_t)(((r&248)<<8)|((g&252)<<3)|(b>>3));}
constexpr uint8_t THEME_COUNT=6, THEME_WHITE=4, THEME_CUSTOM=5;
constexpr uint16_t THEME_BG[]={rgb65(9,14,19),rgb65(8,10,27),rgb65(17,17,17),rgb65(9,23,34),rgb65(235,240,245),rgb65(16,24,32)};
constexpr uint16_t THEME_CARD[]={rgb65(23,32,41),rgb65(23,28,52),rgb65(37,37,37),rgb65(21,46,62),rgb65(255,255,255),rgb65(32,45,59)};
constexpr uint16_t THEME_ACCENT[]={rgb65(66,224,173),rgb65(34,211,238),rgb65(251,191,36),rgb65(96,190,255),rgb65(0,111,82),rgb65(94,234,212)};
const char* THEME_NAME[]={"Obsidian","Cyber","Industrial","Ocean","White","Custom"};
static_assert(sizeof(THEME_BG)/sizeof(THEME_BG[0])==THEME_COUNT&&sizeof(THEME_CARD)/sizeof(THEME_CARD[0])==THEME_COUNT&&sizeof(THEME_ACCENT)/sizeof(THEME_ACCENT[0])==THEME_COUNT&&sizeof(THEME_NAME)/sizeof(THEME_NAME[0])==THEME_COUNT,"Theme table mismatch");
const char* CLOCK_STYLE_NAME[]={"Digital","Flip","Analog","Retro"};
uint8_t clockStyle=0;
// V7.2 personalization is separate from existing UI/LED preferences.
// Packed by fixed fields, versioned with magic, one bounded NVS blob.
constexpr uint32_t PERSONAL_MAGIC=0x72325031;
enum SaverEffect { SAVER_BOKEH,SAVER_STARS,SAVER_RINGS,SAVER_CLEAN,SAVER_EFFECT_COUNT };
constexpr uint8_t SHOW_SECONDS=1,SHOW_DATE=2,SHOW_PRINT=4,SHOW_ROOM=8;
const PersonalStyle defaultPersonal={PERSONAL_MAGIC,{0x101820,0x202d3b,0x5eead4,0xc084fc,0x60a5fa},0x5eead4,0x60a5fa,
  SAVER_BOKEH,14,2,100,0,15,1,"PRINTDECK"};
PersonalStyle personal=defaultPersonal;
bool themeLight=false;

#ifndef VISUAL_COLOR_DEPTH
#define VISUAL_COLOR_DEPTH 16
#endif
#ifndef VISUAL_PARTIAL_REDRAW
#define VISUAL_PARTIAL_REDRAW 1
#endif
void* visualFramebuffer=nullptr;
uint8_t visualColorDepth=8;
uint16_t ACCENT = THEME_ACCENT[0];
bool autoTheme=false;
uint8_t activeTheme=0;
uint8_t uiTheme = 0, brightnessPct = 100, autoDimMinutes = 5;
bool nightMode = false, backlightReady = false, settingsEditing = false, uiSavePending = false;
uint8_t settingsIndex = 0;
bool nightAuto=true, saverActive=false;
uint8_t nightStart=22, nightEnd=7, saverMinutes=3;
// GPIO21 is the onboard RGB LED. It is deliberately not driven by this firmware.
constexpr int RESERVED_BOARD_LED_PIN=pd_board::onboardReservedLed;
constexpr uint8_t STRIP_MAX=50; // configured count 4..50; existing default stays 10
bool stripEnabled=false,stripReady=false;
uint8_t stripCount=10,stripBrightness=25;
enum LedScene { LED_IDLE, LED_PREPARE, LED_PRINT, LED_PAUSE, LED_FINISH, LED_WARNING, LED_OFFLINE, LED_OTA, LED_SCENES };
enum LedEffect { LED_SOLID, LED_BREATHE, LED_CHASE, LED_PROGRESS, LED_RAINBOW, LED_EFFECTS };
const char* const LED_SCENE_NAMES[]={"Idle","Preparing","Printing","Paused","Finished","Warning","Offline","OTA"};
const char* const LED_EFFECT_NAMES[]={"Solid","Breathe","Chase","Progress","Rainbow Chase"};
constexpr uint32_t LED_STYLE_MAGIC=0x68384c31;
struct LedStyle {
  uint32_t magic,colors[LED_SCENES];
  uint8_t effects[LED_SCENES];
  uint16_t interval,currentMa;
  uint8_t reverse;
};
const LedStyle defaultLedStyle={LED_STYLE_MAGIC,{0x30343c,0xff9b12,0x00ef81,0xffa400,0x14e9d0,0xff2530,0x2864ff,0x25aaff},
  {LED_SOLID,LED_RAINBOW,LED_PROGRESS,LED_BREATHE,LED_SOLID,LED_BREATHE,LED_BREATHE,LED_CHASE},200,250,false};
LedStyle ledStyle=defaultLedStyle;
int8_t stripPreview=-1; uint32_t stripPreviewAt=0;
uint16_t stripEstimatedMa=0;
uint32_t stripFramesOk=0,stripFramesFailed=0,stripInitFailed=0,stripLastFrameAt=0;
uint8_t stripPixelsLit=0,stripOutputLevel=0;
LedScene stripShownScene=LED_OFFLINE;
bool validLedStyle(const LedStyle& v);
bool validLedStyle(const LedStyle& v){
  if(v.magic!=LED_STYLE_MAGIC||v.interval<100||v.interval>1000||v.currentMa<100||v.currentMa>600||v.reverse>1)return false;
  for(int i=0;i<LED_SCENES;i++)if(v.colors[i]>0xffffffUL||v.effects[i]>=LED_EFFECTS)return false;
  return true;
}
void loadLedStyle(){
  Preferences p;LedStyle v{};
  if(p.begin(NVS_NAMESPACE,true)){if(p.getBytesLength("led_style")==sizeof(v))p.getBytes("led_style",&v,sizeof(v));p.end();}
  ledStyle=validLedStyle(v)?v:defaultLedStyle;
}
// One-time upgrade of the original Preparing chase; all other LED settings stay intact.
// Called only at boot, so an intentional later selection of Chase or a restored backup is respected.
void migratePreparingRainbow(){
  Preferences p;if(!p.begin(NVS_NAMESPACE,false))return;
  if(!p.getBool("rainbow691",false)){
    bool ok=true;
    if(ledStyle.effects[LED_PREPARE]==LED_CHASE){
      ledStyle.effects[LED_PREPARE]=LED_RAINBOW;
      ok=p.putBytes("led_style",&ledStyle,sizeof(ledStyle))==sizeof(ledStyle);
    }
    if(ok)ok=p.putBool("rainbow691",true)>0;
    if(!ok)Serial.println("Rainbow migration NVS write failed");
  }
  p.end();
}
uint8_t analyticsPeriod=0,diagnosticsPage=0;
uint32_t minInternal=UINT32_MAX,minContiguous=UINT32_MAX,minPsram=UINT32_MAX,worstLoopGap=0,worstMqttConnect=0;
void sampleHealth(){
  static uint32_t sampled=0,previous=0; uint32_t now=millis();
  if(previous)worstLoopGap=max(worstLoopGap,(uint32_t)(now-previous));previous=now;
  if(sampled&&now-sampled<1000)return;sampled=now;
  minInternal=min(minInternal,(uint32_t)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
  minContiguous=min(minContiguous,(uint32_t)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
  minPsram=min(minPsram,(uint32_t)ESP.getFreePsram());
}
const char* resetReasonText(){
  switch(esp_reset_reason()){
    case ESP_RST_POWERON:return "Power on";case ESP_RST_EXT:return "External";case ESP_RST_SW:return "Software";
    case ESP_RST_PANIC:return "Panic";case ESP_RST_INT_WDT:case ESP_RST_TASK_WDT:case ESP_RST_WDT:return "Watchdog";
    case ESP_RST_DEEPSLEEP:return "Deep sleep";case ESP_RST_BROWNOUT:return "Brownout";default:return "Other / unknown";
  }
}
bool envEnabled=false,quietEnabled=false;
uint8_t quietStart=22,quietEnd=7;
int envTMin=15,envTMax=35,envHMin=20,envHMax=75;
int envAlarm=0,envCandidate=0;
uint32_t envCandidateAt=0;
// V8.6 optional local rules; no automatic printer writes. A single new NVS record.
constexpr uint32_t AUTO86_MAGIC=0x86304131;
struct Auto86 {
  uint32_t magic;
  uint16_t startMin,endMin,idleOffMin,envHoldSec,envRepeatMin;
  uint8_t schedule,quietPct,keepAwake,reserved;
};
const Auto86 defaultAuto86={AUTO86_MAGIC,1320,420,0,60,0,0,5,0,0};
Auto86 auto86=defaultAuto86;
bool idleTracked86=false,idleBlank86=false;
uint32_t idleAt86=0,idleActivity86=0,envLastNotice86=0,envReminders86=0;
const char* stripRule86="Normal";
bool validAuto86(const Auto86& v);
void loadAuto86();
bool saveAuto86(const Auto86& v);
bool keepAwake86();
bool quietLedNow86();
uint8_t ledLevel86(uint8_t level,LedScene scene,bool preview,bool scheduled,bool idleExpired,const char*& reason);
bool updateIdle86(bool observedIdle,uint32_t now,uint32_t activity);
bool parseAutoJson86(JsonObjectConst o,Auto86& v);
void exportAutoJson86(JsonObject o,const Auto86& v);

void serviceExternalStrip();
void serviceEnvironmentAlert();
void setupAutomationRoutes();
void loadAutomationSettings();
void queueAutomationNotice(const char* event);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
static_assert(!auxPin(EXTERNAL_WS2812_PIN)&&EXTERNAL_WS2812_PIN!=RESET_BUTTON_PIN&&EXTERNAL_WS2812_PIN!=RESERVED_BOARD_LED_PIN,"WS2812 GPIO conflict");
#if defined(TFT_BL)
static_assert(TFT_BL!=EXTERNAL_WS2812_PIN,"WS2812 pin conflicts with TFT_BL");
#endif
#if defined(TFT_MOSI)
static_assert(TFT_MOSI!=EXTERNAL_WS2812_PIN,"WS2812 pin conflicts with TFT_MOSI");
#endif
#if defined(TFT_SCLK)
static_assert(TFT_SCLK!=EXTERNAL_WS2812_PIN,"WS2812 pin conflicts with TFT_SCLK");
#endif
#if defined(TFT_CS)
static_assert(TFT_CS!=EXTERNAL_WS2812_PIN,"WS2812 pin conflicts with TFT_CS");
#endif
#if defined(TFT_DC)
static_assert(TFT_DC!=EXTERNAL_WS2812_PIN,"WS2812 pin conflicts with TFT_DC");
#endif
#if defined(TFT_RST)
static_assert(TFT_RST!=EXTERNAL_WS2812_PIN,"WS2812 pin conflicts with TFT_RST");
#endif
#if defined(TFT_MISO)
static_assert(TFT_MISO!=EXTERNAL_WS2812_PIN,"WS2812 pin conflicts with TFT_MISO");
#endif
#endif
bool nightActive();
bool hmsActive();
String hmsCode(uint32_t attr,uint32_t code);
void drawStatusScreen();
void drawScreensaver();
void serviceScreensaver();
uint32_t lastActivity = 0, lastUiEdit = 0;
int lastDuty = -1;
int slideDirection = 0;
uint32_t slideStarted = 0;
constexpr uint32_t SLIDE_MS = 180;
constexpr uint8_t HISTORY_COUNT = 60;
float tempHistory[HISTORY_COUNT], rhHistory[HISTORY_COUNT];
uint32_t roomSampleAt87[HISTORY_COUNT]={};
uint8_t historyHead = 0, historySize = 0;
uint32_t lastHistory = 0;

struct TrayView {
  String kind = "";
  uint16_t color = 0x52AA;
  uint32_t rgb = 0; // original RGB888, for exact hex label
  bool known = false, hasColor = false;
  int present = -1; // -1 unknown, 0 empty, 1 occupied
};
TrayView trays[4], externalTray;
bool amsKnown = false;
int amsPresent = -1, activeTray = -1;
uint32_t lastAmsReport = 0, lastExternalReport = 0;
constexpr uint32_t AMS_STALE_MS = 120000;

enum AlertKind { ALERT_NONE, ALERT_FINISH, ALERT_PAUSE, ALERT_FAIL, ALERT_OFFLINE, ALERT_HMS, ALERT_STOP };
AlertKind alertKind = ALERT_NONE;
bool alertInitialized = false, wasOnline = false;
String previousPrinterState;
uint32_t alertStarted = 0, seenHms=0;
// V8.6.1: bounded snapshot of the reported incident, retained until dismissed/new job.
// No guessed error-code meanings or inferred cancellation for an ambiguous IDLE.
struct AlertDetail861 {
  uint32_t printError=0;
  HmsNotice hms[2];
  uint8_t count=0;
  uint16_t total=0;
  int progress=-1;
  char job[96]={};
};
AlertDetail861 alertDetail861;
bool terminalAlert861(AlertKind kind);
void captureAlert861(bool newIncident);
String printErrorCode861(uint32_t code);

constexpr uint32_t OTA_ARM_MS = 120000;
uint32_t otaArmStarted = 0, otaLastDraw = 0;
bool otaArmedFlag = false, otaWriting = false, otaEnded = false, otaAuthorized = false;
bool otaAttempt = false, otaFailed = false, otaRestart = false;
size_t otaExpected = 0, otaBytes = 0;
char otaCode[7] = "";
String otaError = "";
void loadUiSettings();
void serviceUiSettings();
void beginBacklight();
void touchUi();
void pushFrame();
void drawAmsScreen();
void drawSettingsScreen();
void drawAlertScreen();
void serviceAlert();
void serviceHistory();
void resetAms();
void mergeAms(JsonObjectConst print);
bool otaArmed();
void toggleOtaArm();
bool otaSlotAvailable();
const char* otaBlockReason();
size_t otaSlotBytes();
void logOtaPartitions();
void setupOtaRoutes();
void serviceOtaArm();
void drawOtaProgress();
void handleOtaUpload();
void finishOtaUpload();


