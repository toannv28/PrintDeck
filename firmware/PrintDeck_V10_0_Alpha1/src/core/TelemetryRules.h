#pragma once
#include <stdint.h>
// Platform-independent, shared by the Arduino sketch and native tests.
float freshTemp901(float value,uint32_t age,float maxValue,bool online);
int fanPercent(int raw);
