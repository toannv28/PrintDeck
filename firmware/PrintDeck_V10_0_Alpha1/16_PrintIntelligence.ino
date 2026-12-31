// V8.7: manual refresh of bounded read-only data, no background network worker.
void setupIntelligence87(){
  webServer.on("/intelligence-data",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();
    if(otaArmed()||otaWriting||heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<24000){
      webServer.send(503,"text/plain","Monitor busy; retry later");return;
    }
    String kind=webServer.arg("kind");JsonDocument d;uint32_t now=millis();
    if(kind=="thermal"){
      JsonArray a=d["samples"].to<JsonArray>();
      for(uint8_t i=0;i<thermalCount87;i++){
        const Thermal87& t=thermal87[(thermalHead87+THERMAL_N87-thermalCount87+i)%THERMAL_N87];
        uint32_t age=now-t.at;if(age>1800000UL)continue;
        JsonArray row=a.add<JsonArray>();row.add(age/1000);
        for(int16_t v:t.value){if(v==MISSING87)row.add(nullptr);else row.add(v/10.0f);}
      }
    }else if(kind=="room"){
      JsonArray a=d["samples"].to<JsonArray>();
      for(uint8_t i=0;i<historySize;i++){
        uint8_t at=(historyHead+HISTORY_COUNT-historySize+i)%HISTORY_COUNT;
        uint32_t age=now-roomSampleAt87[at];if(age>3600000UL)continue;
        JsonArray row=a.add<JsonArray>();row.add(age/1000);
        if(isfinite(tempHistory[at]))row.add(tempHistory[at]);else row.add(nullptr);
        if(isfinite(rhHistory[at]))row.add(rhHistory[at]);else row.add(nullptr);
      }
      d["sensorValid"]=sensorValid;
    }else if(kind=="jobs"){
      d["tracking"]=trackingJob;d["online"]=printerOnline()&&stateSeen;d["slot"]=active88+1;d["retained"]=active88?SECONDARY_JOB_N88:PRINT_HISTORY_MAX;
      if(trackingJob){
        d["current"]=trackedName;d["progress"]=printerOnline()?printer.progress:-1;JsonArray a=d["phases"].to<JsonArray>();
        for(uint64_t v:phase87.ms)a.add((uint32_t)min(v/1000,(uint64_t)UINT32_MAX));
      }
      JsonArray a=d["jobs"].to<JsonArray>();
      for(uint8_t i=0;i<stats.count;i++){
        const PrintRecord& rec=stats.history[(stats.head+PRINT_HISTORY_MAX-1-i)%PRINT_HISTORY_MAX];
        JsonObject o=a.add<JsonObject>();o["name"]=rec.name;o["result"]=outcomeName(rec.outcome);
        o["when"]=rec.ended?timeText(rec.ended,"%d/%m/%Y %H:%M"):String("Time unknown");o["running"]=rec.seconds;
        const Job87* j=detailJob87(i);if(!j)continue;
        o["progress"]=j->progress;o["layer"]=j->layer;o["totalLayer"]=j->totalLayer;
        JsonArray p=o["phases"].to<JsonArray>();for(uint32_t v:j->seconds)p.add(v);
      }
    }else if(kind=="errors"){
      d["pending"]=errorsDirty87;d["retained"]=active88?SECONDARY_ERROR_N88:ERROR_N87;JsonArray a=d["errors"].to<JsonArray>();
      const char* states[]={"Other","Failed","Stopped","Paused","Running"};
      for(uint8_t i=0;i<errorStore87.count;i++){
        const Error87& e=errorStore87.items[(errorStore87.head+ERROR_N87-1-i)%ERROR_N87];
        JsonObject o=a.add<JsonObject>();o["when"]=e.epoch?timeText(e.epoch,"%d/%m/%Y %H:%M"):String("Boot +")+String(e.uptime/60)+"m";
        o["state"]=states[e.state<=4?e.state:0];o["progress"]=e.progress;
        if(e.printError)o["print"]=printErrorCode861(e.printError);
        JsonArray codes=o["codes"].to<JsonArray>();for(uint8_t k=0;k<e.count;k++)codes.add(hmsCode(e.hms[k].attr,e.hms[k].code));
        o["more"]=e.total>e.count?e.total-e.count:0;
      }
    }else{webServer.send(400,"text/plain","Unknown data section");return;}
    if(d.overflowed()){webServer.send(503,"text/plain","Memory busy");return;}
    String body;if(!body.reserve(measureJson(d)+1)){webServer.send(503,"text/plain","Memory busy");return;}
    serializeJson(d,body);webServer.send(200,"application/json",body);
  });
  webServer.on("/intelligence",HTTP_GET,[](){
    if(!webAuthenticated())return;webHeaders();
#include "src/web/generated/intelligence.h"
    webServer.send_P(200,"text/html; charset=utf-8",page87);
  });
}

