#include "TelemetryRules.h"
#include "CoreConfig.h"
#include <math.h>

float freshTemp901(float value,uint32_t age,float maxValue,bool online){
  return online&&age<STALE_MS&&isfinite(value)&&value>=0&&value<=maxValue?value:-1.0f;
}

int fanPercent(int raw){return raw>=0&&raw<=15?(raw*100+7)/15:-1;}
