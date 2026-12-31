// ---- Bounded print analytics (local observations only) ----
constexpr uint32_t STATS_MAGIC=0x64323031;
constexpr uint8_t PRINT_HISTORY_MAX=20;
struct PrintRecord { char name[65];uint32_t seconds,ended;uint8_t outcome; };
struct Analytics {uint32_t magic,serialHash,done,failed,stopped,seconds;uint8_t head,count;PrintRecord history[PRINT_HISTORY_MAX];};
Analytics stats{};
constexpr uint32_t DAILY_MAGIC=0x68384431;
constexpr uint8_t DAILY_SLOTS=32;
struct DailyBin {uint32_t day,done,failed,stopped,seconds,longest;};
struct DailyStats {uint32_t magic,serialHash,longest; DailyBin bins[DAILY_SLOTS];};
DailyStats daily{};
struct PeriodMetrics {uint32_t done,failed,stopped,seconds,longest;};
uint32_t localDay(uint32_t epoch){return epoch>=1577836800UL?(epoch+7UL*3600)/86400:0;}
void addDaily(const PrintRecord& r);
void addDaily(const PrintRecord& r){
  if(r.outcome<1||r.outcome>3)return;
  daily.longest=max(daily.longest,r.seconds);
  uint32_t day=localDay(r.ended);if(!day)return;
  DailyBin& b=daily.bins[day%DAILY_SLOTS];
  if(b.day>day)return;
  if(b.day!=day){b=DailyBin{};b.day=day;}
  if(r.outcome==1)b.done++;else if(r.outcome==2)b.failed++;else b.stopped++;
  b.seconds+=r.seconds;b.longest=max(b.longest,r.seconds);
}
void saveDaily(){
  if(active88)return; // secondary daily bins reconstructed from retained jobs
  Preferences p;if(p.begin(NVS_NAMESPACE,false)){if(p.putBytes("daily68",&daily,sizeof(daily))!=sizeof(daily))Serial.println("Daily NVS write failed");p.end();}
}
uint32_t secondaryLongest88=0;
void loadDaily(){
  if(active88){daily=DailyStats{};daily.magic=DAILY_MAGIC;daily.serialHash=stats.serialHash;daily.longest=secondaryLongest88;
    for(int i=0;i<stats.count;i++)addDaily(stats.history[(stats.head+PRINT_HISTORY_MAX-stats.count+i)%PRINT_HISTORY_MAX]);return;}
  Preferences p;DailyStats saved{};
  if(p.begin(NVS_NAMESPACE,true)){if(p.getBytesLength("daily68")==sizeof(saved))p.getBytes("daily68",&saved,sizeof(saved));p.end();}
  if(saved.magic==DAILY_MAGIC&&saved.serialHash==stats.serialHash){daily=saved;return;}
  daily=DailyStats{};daily.magic=DAILY_MAGIC;daily.serialHash=stats.serialHash;
  for(int i=0;i<stats.count;i++)addDaily(stats.history[(stats.head+PRINT_HISTORY_MAX-stats.count+i)%PRINT_HISTORY_MAX]);
  saveDaily();
}
PeriodMetrics periodMetrics(uint8_t period);
PeriodMetrics periodMetrics(uint8_t period){
  if(period==2)return {stats.done,stats.failed,stats.stopped,stats.seconds,daily.longest};
  PeriodMetrics m{};if(!clockReady())return m;
  uint32_t today=localDay((uint32_t)time(nullptr));uint8_t days=period==0?7:30;
  for(const DailyBin& b:daily.bins)if(b.day&&b.day<=today&&today-b.day<days){
    m.done+=b.done;m.failed+=b.failed;m.stopped+=b.stopped;m.seconds+=b.seconds;m.longest=max(m.longest,b.longest);
  }
  return m;
}
String observedDuration(uint32_t seconds){return String(seconds/3600)+"h "+String(seconds/60%60)+"m";}
String successRate(const PeriodMetrics& m);
String successRate(const PeriodMetrics& m){
  uint32_t total=m.done+m.failed+m.stopped;return total?String((uint32_t)((uint64_t)m.done*100/total))+"%":String("--");
}
uint32_t summaryAlertSeq=0;
bool trackingJob=false;String trackedTask,trackedSubtask,trackedName;
uint32_t trackedSeconds=0,trackedTick=0,trackedRemainder=0;
bool trackedRunning=false,recordedOutcomeThisLoop=false;
uint32_t hashSerial(){uint32_t h=2166136261u;for(const char* p=SERIAL_NUMBER;*p;p++)h=(h^(uint8_t)*p)*16777619u;return h;}
uint32_t jobSequence(){return stats.done+stats.failed+stats.stopped;}
void loadSecondaryStats88();
void loadAnalytics(){
  if(active88){loadSecondaryStats88();return;}
  Preferences p;Analytics old{};
  if(p.begin(NVS_NAMESPACE,true)){if(p.getBytesLength("print_stats")==sizeof(old))p.getBytes("print_stats",&old,sizeof(old));p.end();}
  if(old.magic==STATS_MAGIC&&old.serialHash==hashSerial()&&old.head<PRINT_HISTORY_MAX&&old.count<=PRINT_HISTORY_MAX)stats=old;
  else {stats=Analytics{};stats.magic=STATS_MAGIC;stats.serialHash=hashSerial();}
}
void commitStats(){
  if(active88)return; // written together with phase detail when job ends
  Preferences p;if(p.begin(NVS_NAMESPACE,false)){if(p.putBytes("print_stats",&stats,sizeof(stats))!=sizeof(stats))Serial.println("History NVS write failed");p.end();}
}
float nozzleSeries[60],bedSeries[60];uint8_t machineSeriesHead=0,machineSeriesCount=0;uint32_t machineSample=0;
// V8.7: sampled in RAM; persist only bounded incident and finished-job details.
// No changes to PrintRecord, Analytics, EventJournal or their existing NVS formats.
constexpr uint8_t THERMAL_N87=120, PHASE_N87=6, ERROR_N87=16;
constexpr int16_t MISSING87=INT16_MIN;
constexpr uint32_t JOB_MAGIC87=0x87304A31,ERROR_MAGIC87=0x87304531;
struct Thermal87 {uint32_t at;int16_t value[4];};
Thermal87 thermal87[THERMAL_N87]={};
uint8_t thermalHead87=0,thermalCount87=0;
uint32_t thermalAt87=0;
struct Phase87 {uint64_t ms[PHASE_N87];uint32_t at;uint8_t previous;};
Phase87 phase87{};
struct Job87 {uint32_t seq,ended,nameHash,seconds[PHASE_N87];int16_t layer,totalLayer;int8_t progress;uint8_t valid;};
struct JobStore87 {uint32_t magic,serialHash;Job87 items[PRINT_HISTORY_MAX];};
JobStore87 jobStore87{};
struct Error87 {uint32_t epoch,uptime,printError;HmsNotice hms[HMS_LIMIT];uint16_t total;uint8_t count;int8_t progress;uint8_t state;};
struct ErrorStore87 {uint32_t magic,serialHash;uint8_t head,count;Error87 items[ERROR_N87];};
ErrorStore87 errorStore87{};
// Primary retains 20 jobs / 16 codes; secondary slots retain 5 jobs / 4 reports across reboot.
// Existing buffers and all-time outcome totals remain independently scoped to the active serial.
constexpr uint8_t SECONDARY_JOB_N88=5,SECONDARY_ERROR_N88=4;
constexpr uint32_t HISTORY_MAGIC88=0x88304A31,HMS_MAGIC88=0x88304531;
struct SecondaryHistory88 {
  uint32_t magic,serialHash,done,failed,stopped,seconds,longest;
  uint8_t count;PrintRecord records[SECONDARY_JOB_N88];Job87 details[SECONDARY_JOB_N88];
};
struct SecondaryErrors88 {uint32_t magic,serialHash;uint8_t count;Error87 records[SECONDARY_ERROR_N88];};
bool readSecondary88(SecondaryHistory88& v);
void saveSecondary88();
void loadSecondaryIntel88();
bool saveSecondaryErrors88();
bool errorsDirty87=false;
uint32_t errorsFirst87=0,errorsSaved87=0;
bool validJobs87(const JobStore87& v);
bool validErrors87(const ErrorStore87& v);
void advancePhase87(Phase87& p,uint32_t now,uint8_t phase);
const Job87* detailJob87(uint8_t index);
void storeJob87(const PrintRecord& r,uint8_t slot);
void captureError87();
void setupIntelligence87();
uint32_t nameHash87(const char* name){
  uint32_t h=2166136261u;for(;*name;name++)h=(h^(uint8_t)*name)*16777619u;return h;
}
bool validJobs87(const JobStore87& v){
  if(v.magic!=JOB_MAGIC87||v.serialHash!=hashSerial())return false;
  for(const Job87& j:v.items)if(j.valid>1||(j.valid&&(j.progress< -1||j.progress>100||j.layer< -1||j.totalLayer< -1)))return false;
  return true;
}
bool validErrors87(const ErrorStore87& v){
  if(v.magic!=ERROR_MAGIC87||v.serialHash!=hashSerial()||v.head>=ERROR_N87||v.count>ERROR_N87)return false;
  for(uint8_t i=0;i<v.count;i++){
    const Error87& e=v.items[(v.head+ERROR_N87-1-i)%ERROR_N87];
    if(e.count>HMS_LIMIT||e.count>e.total||e.progress< -1||e.progress>100||e.state>4)return false;
  }
  return true;
}
void loadIntelligence87(){
  if(active88){loadSecondaryIntel88();return;}
  Preferences p;
  if(p.begin(NVS_NAMESPACE,true)){
    if(p.getBytesLength("jobs87")==sizeof(jobStore87))p.getBytes("jobs87",&jobStore87,sizeof(jobStore87));
    if(p.getBytesLength("errors87")==sizeof(errorStore87))p.getBytes("errors87",&errorStore87,sizeof(errorStore87));p.end();
  }
  if(!validJobs87(jobStore87)){memset(&jobStore87,0,sizeof(jobStore87));jobStore87.magic=JOB_MAGIC87;jobStore87.serialHash=hashSerial();}
  if(!validErrors87(errorStore87)){memset(&errorStore87,0,sizeof(errorStore87));errorStore87.magic=ERROR_MAGIC87;errorStore87.serialHash=hashSerial();}
}
int16_t thermalValue87(float v,bool fresh,float maxV){
  return fresh&&isfinite(v)&&v>=0&&v<=maxV?(int16_t)lroundf(v*10):MISSING87;
}
void sampleThermal87(uint32_t now,bool online){
  if(thermalCount87&&now-thermalAt87<15000)return;
  thermalAt87=now;Thermal87& t=thermal87[thermalHead87];t.at=now;
  t.value[0]=thermalValue87(printer.nozzle,online&&now-printer.nozzleAt<CONTROL_FRESH_MS,350);
  t.value[1]=thermalValue87(printer.nozzleTarget,online&&now-printer.nozzleTargetAt<CONTROL_FRESH_MS,350);
  t.value[2]=thermalValue87(printer.bed,online&&now-printer.bedAt<CONTROL_FRESH_MS,150);
  t.value[3]=thermalValue87(printer.bedTarget,online&&now-printer.bedTargetAt<CONTROL_FRESH_MS,150);
  thermalHead87=(thermalHead87+1)%THERMAL_N87;if(thermalCount87<THERMAL_N87)thermalCount87++;
}
// Heat, calibration, other preparation, printing, pause, unobserved/transition.
uint8_t phaseCode87(const String& state,int stage,bool preparing,bool fresh){
  if(!fresh)return 5;
  if(state=="PAUSE")return 4;
  if(preparing){
    switch(stage){
      case 2:case 7:case 15:case 54:case 64:return 0;
      case 1:case 3:case 8:case 9:case 19:case 25:case 31:case 40:case 47:case 48:return 1;
      default:return 2;
    }
  }
  return state=="RUNNING"?3:5;
}
void advancePhase87(Phase87& p,uint32_t now,uint8_t phase){
  uint32_t dt=now-p.at;
  // Do not attribute a long blocking period, a transition or missing telemetry to printing.
  uint8_t bucket=(dt<3000&&phase==p.previous&&phase<5)?phase:5;
  p.ms[bucket]+=dt;p.at=now;p.previous=phase;
}
const Job87* detailJob87(uint8_t index){
  if(index>=stats.count)return nullptr;
  uint8_t slot=(stats.head+PRINT_HISTORY_MAX-1-index)%PRINT_HISTORY_MAX;
  const Job87& j=jobStore87.items[slot];const PrintRecord& r=stats.history[slot];
  return j.valid==1&&j.seq==jobSequence()-index&&j.ended==r.ended&&j.nameHash==nameHash87(r.name)?&j:nullptr;
}
void storeJob87(const PrintRecord& r,uint8_t slot){
  Job87& j=jobStore87.items[slot];j=Job87{};j.seq=jobSequence();j.ended=r.ended;j.nameHash=nameHash87(r.name);j.valid=1;
  for(uint8_t i=0;i<PHASE_N87;i++)j.seconds[i]=(uint32_t)min(phase87.ms[i]/1000,(uint64_t)UINT32_MAX);
  j.progress=printer.progress>=0&&printer.progress<=100?printer.progress:-1;
  j.layer=printer.layer>=0&&printer.layer<=32767?printer.layer:-1;
  j.totalLayer=printer.totalLayer>0&&printer.totalLayer<=32767?printer.totalLayer:-1;
  if(active88){saveSecondary88();return;}
  Preferences p;if(p.begin(NVS_NAMESPACE,false)){if(p.putBytes("jobs87",&jobStore87,sizeof(jobStore87))!=sizeof(jobStore87))Serial.println("Job details NVS write failed");p.end();}
}
uint8_t errorState87(const String& state){
  return state=="FAILED"?1:state=="STOPPED"?2:state=="PAUSE"?3:state=="RUNNING"?4:0;
}
void captureError87(){
  Error87& e=errorStore87.items[errorStore87.head];e=Error87{};
  e.epoch=clockReady()?(uint32_t)time(nullptr):0;e.uptime=millis()/1000;
  e.printError=printer.printError;e.total=printer.hmsTotal;e.count=min(printer.hmsCount,(uint8_t)HMS_LIMIT);
  for(uint8_t i=0;i<e.count;i++)e.hms[i]=printer.hms[i];
  e.progress=printer.progress>=0&&printer.progress<=100?printer.progress:-1;e.state=errorState87(printer.state);
  errorStore87.head=(errorStore87.head+1)%ERROR_N87;if(errorStore87.count<ERROR_N87)errorStore87.count++;
  if(!errorsDirty87)errorsFirst87=millis();errorsDirty87=true;
}
void saveErrors87(){
  uint32_t now=millis();
  if(!errorsDirty87||now-errorsFirst87<15000||now-errorsSaved87<30000||otaArmed()||otaWriting||telegramBusy||previewBusy||inFlight!=PRINT_NONE)return;
  errorsSaved87=now;if(active88){if(saveSecondaryErrors88())errorsDirty87=false;return;}
  Preferences p;bool ok=p.begin(NVS_NAMESPACE,false);
  if(ok){ok=p.putBytes("errors87",&errorStore87,sizeof(errorStore87))==sizeof(errorStore87);p.end();}
  if(ok)errorsDirty87=false;else Serial.println("Error history NVS write failed");
}
const char* jobKey88(){static const char* keys[]={"","hist88_1","hist88_2","hist88_3"};return keys[active88<FLEET_N88?active88:0];}
const char* errorKey88(){static const char* keys[]={"","err88_1","err88_2","err88_3"};return keys[active88<FLEET_N88?active88:0];}
bool readSecondary88(SecondaryHistory88& v){
  if(!active88)return false;
  Preferences p;if(!p.begin(NVS_NAMESPACE,true))return false;
  bool ok=p.getBytesLength(jobKey88())==sizeof(v)&&p.getBytes(jobKey88(),&v,sizeof(v))==sizeof(v);p.end();
  if(!ok||v.magic!=HISTORY_MAGIC88||v.serialHash!=hashSerial()||v.count>SECONDARY_JOB_N88||v.count>v.done+v.failed+v.stopped)return false;
  for(uint8_t i=0;i<v.count;i++){
    const PrintRecord& r=v.records[i];if(!memchr(r.name,0,sizeof(r.name))||r.outcome<1||r.outcome>3)return false;
  }
  return true;
}
void loadSecondaryStats88(){
  stats=Analytics{};stats.magic=STATS_MAGIC;stats.serialHash=hashSerial();secondaryLongest88=0;
  SecondaryHistory88 h{};if(!readSecondary88(h))return;
  stats.done=h.done;stats.failed=h.failed;stats.stopped=h.stopped;stats.seconds=h.seconds;stats.count=stats.head=h.count;secondaryLongest88=h.longest;
  for(uint8_t i=0;i<h.count;i++)stats.history[i]=h.records[i];
}
void saveSecondary88(){
  SecondaryHistory88 h{};h.magic=HISTORY_MAGIC88;h.serialHash=hashSerial();h.done=stats.done;h.failed=stats.failed;h.stopped=stats.stopped;h.seconds=stats.seconds;h.longest=daily.longest;
  h.count=min(stats.count,SECONDARY_JOB_N88);
  for(uint8_t i=0;i<h.count;i++){
    uint8_t newest=h.count-1-i;uint8_t slot=(stats.head+PRINT_HISTORY_MAX-1-newest)%PRINT_HISTORY_MAX;
    h.records[i]=stats.history[slot];const Job87* j=detailJob87(newest);if(j)h.details[i]=*j;
  }
  Preferences p;if(p.begin(NVS_NAMESPACE,false)){if(p.putBytes(jobKey88(),&h,sizeof(h))!=sizeof(h))Serial.println("Secondary history NVS write failed");p.end();}
}
void loadSecondaryIntel88(){
  jobStore87=JobStore87{};jobStore87.magic=JOB_MAGIC87;jobStore87.serialHash=hashSerial();
  SecondaryHistory88 h{};if(readSecondary88(h))for(uint8_t i=0;i<h.count;i++){
    const Job87& j=h.details[i];if(j.valid==1&&j.progress>=-1&&j.progress<=100&&j.layer>=-1&&j.totalLayer>=-1)jobStore87.items[i]=j;
  }
  errorStore87=ErrorStore87{};errorStore87.magic=ERROR_MAGIC87;errorStore87.serialHash=hashSerial();
  SecondaryErrors88 e{};Preferences p;bool ok=false;
  if(p.begin(NVS_NAMESPACE,true)){ok=p.getBytesLength(errorKey88())==sizeof(e)&&p.getBytes(errorKey88(),&e,sizeof(e))==sizeof(e);p.end();}
  if(ok&&e.magic==HMS_MAGIC88&&e.serialHash==hashSerial()&&e.count<=SECONDARY_ERROR_N88){
    for(uint8_t i=0;i<e.count;i++)errorStore87.items[i]=e.records[i];errorStore87.count=errorStore87.head=e.count;
    if(!validErrors87(errorStore87)){errorStore87=ErrorStore87{};errorStore87.magic=ERROR_MAGIC87;errorStore87.serialHash=hashSerial();}
  }
}
bool saveSecondaryErrors88(){
  SecondaryErrors88 e{};e.magic=HMS_MAGIC88;e.serialHash=hashSerial();e.count=min(errorStore87.count,SECONDARY_ERROR_N88);
  for(uint8_t i=0;i<e.count;i++)e.records[i]=errorStore87.items[(errorStore87.head+ERROR_N87-e.count+i)%ERROR_N87];
  Preferences p;if(!p.begin(NVS_NAMESPACE,false))return false;
  bool ok=p.putBytes(errorKey88(),&e,sizeof(e))==sizeof(e);p.end();if(!ok)Serial.println("Secondary error history NVS write failed");return ok;
}
struct RoomStats87 {float lo,hi,avg;uint8_t count;};
RoomStats87 roomStats87(const float* values);
RoomStats87 roomStats87(const float* values){
  RoomStats87 r{NAN,NAN,NAN,0};float sum=0;
  for(uint8_t i=0;i<historySize;i++){
    float v=values[(historyHead+HISTORY_COUNT-historySize+i)%HISTORY_COUNT];if(!isfinite(v))continue;
    if(!r.count)r.lo=r.hi=v;else {r.lo=fminf(r.lo,v);r.hi=fmaxf(r.hi,v);}sum+=v;r.count++;
  }
  if(r.count)r.avg=sum/r.count;return r;
}

void serviceAnalytics(){
  recordedOutcomeThisLoop=false;uint32_t now=millis();bool online=printerOnline()&&stateSeen;
  sampleThermal87(now,online);
  if(!machineSeriesCount||now-machineSample>=15000){
    machineSample=now;nozzleSeries[machineSeriesHead]=visualTemp901(true,false,online,now);
    bedSeries[machineSeriesHead]=visualTemp901(false,false,online,now);machineSeriesHead=(machineSeriesHead+1)%60;if(machineSeriesCount<60)machineSeriesCount++;
  }
  bool active=online&&(isPreviewJob(printer.state)||printer.state=="PREPARING");
  bool fresh=online&&now-lastStateReport<CONTROL_FRESH_MS;
  uint8_t phase=phaseCode87(printer.state,printer.stage,printerPreparingVisual(),fresh);
  bool running=fresh&&printer.state=="RUNNING";
  bool changed=trackingJob&&(active||printer.state=="FINISH"||printer.state=="STOPPED"||printer.state=="FAILED")&&((trackedTask.length()&&previewTask.length()&&trackedTask!=previewTask)||
      (trackedSubtask.length()&&previewSubtask.length()&&trackedSubtask!=previewSubtask)||
      (trackedName!="--"&&printer.filename!="--"&&trackedName!=printer.filename&&(!trackedTask.length()||!previewTask.length())));
  if(trackingJob&&!changed)advancePhase87(phase87,now,phase);
  uint32_t elapsed=now-trackedTick;
  if(trackingJob&&!changed&&trackedRunning&&running&&elapsed<3000){
    trackedRemainder+=now-trackedTick;trackedSeconds+=trackedRemainder/1000;trackedRemainder%=1000;
  }
  trackedTick=now;trackedRunning=running;
  if(!online)return; // do not invent outcomes on disconnect
  if(active){
    if(!trackingJob||changed){
      phase87=Phase87{};phase87.at=now;phase87.previous=phase;
      trackingJob=true;stopRequestedForJob=false;trackedSeconds=trackedRemainder=0;trackedTask=previewTask;trackedSubtask=previewSubtask;trackedName=printer.filename;
    }
    if(!trackedTask.length())trackedTask=previewTask;
    if(!trackedSubtask.length())trackedSubtask=previewSubtask;
    if(trackedName=="--")trackedName=printer.filename;
    return;
  }
  if(!trackingJob)return;
  if(changed){trackingJob=false;stopRequestedForJob=false;return;} // terminal report belongs to another known job
  uint8_t result=printer.state=="FINISH"?1:printer.state=="STOPPED"||(printer.state=="FAILED"&&stopRequestedForJob)?3:printer.state=="FAILED"?2:0;
  // Unclassified IDLE ends the observation without pretending it succeeded or failed.
  if(printer.state=="IDLE"&&stopRequestedForJob)result=3;
  if(result){
    PrintRecord& r=stats.history[stats.head];memset(&r,0,sizeof(r));trackedName.toCharArray(r.name,sizeof(r.name));
    r.seconds=trackedSeconds;r.ended=clockReady()?(uint32_t)time(nullptr):0;r.outcome=result;
    stats.head=(stats.head+1)%PRINT_HISTORY_MAX;if(stats.count<PRINT_HISTORY_MAX)stats.count++;
    if(result==1)stats.done++;else if(result==2)stats.failed++;else stats.stopped++;
    stats.seconds+=trackedSeconds;
    trackingJob=false;recordedOutcomeThisLoop=true;addDaily(r);commitStats();saveDaily();
    storeJob87(r,(stats.head+PRINT_HISTORY_MAX-1)%PRINT_HISTORY_MAX);stopRequestedForJob=false;
  }else if(printer.state=="IDLE"){trackingJob=false;stopRequestedForJob=false;}
}
const char* outcomeName(uint8_t result){return result==1?"Completed":result==2?"Failed":result==3?"Stopped":"Unknown";}
