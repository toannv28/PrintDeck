#include "src/core/TelemetryRules.h"
#include "src/core/CoreConfig.h"
#include "src/hardware/BoardMini.h"
#include <assert.h>
#include <cmath>
#include <cstdio>
#include <limits>
#include "User_Setup.reference.h"

constexpr int pins[]={pd_board::resetButton,pd_board::encoderA,pd_board::encoderB,
pd_board::encoderSwitch,pd_board::pauseResume,pd_board::stop,pd_board::shtSda,
pd_board::shtScl,pd_board::externalLed,pd_board::onboardReservedLed,
TFT_MOSI,TFT_SCLK,TFT_DC,TFT_RST,TFT_BL};
int main(){
  static_assert(pd_board::screenWidth==320 && pd_board::screenHeight==240,"display");
  static_assert(TFT_WIDTH==240 && TFT_HEIGHT==320,"native dimensions");
  static_assert(TFT_CS==-1 && TFT_MISO==-1,"write only");
  static_assert(pd_board::encoderEdgesPerStep==4 && pd_board::encoderDirection==1,"encoder");
  constexpr int expected[]={0,13,10,4,2,1,8,9,3,21,11,12,6,7,5};
  for(unsigned i=0;i<sizeof(pins)/sizeof(*pins);++i){
    assert(pins[i]==expected[i]);
    for(unsigned j=i+1;j<sizeof(pins)/sizeof(*pins);++j)assert(pins[i]!=pins[j]);
  }
  for(int i=-2;i<19;++i)assert(fanPercent(i)==(i<0||i>15?-1:(i*100+7)/15));
  assert(freshTemp901(0,0,300,true)==0);
  assert(freshTemp901(300,STALE_MS-1,300,true)==300);
  assert(freshTemp901(300,STALE_MS,300,true)==-1);
  assert(freshTemp901(300.1f,0,300,true)==-1);
  assert(freshTemp901(1,0,300,false)==-1);
  assert(freshTemp901(-1,0,300,true)==-1);
  assert(freshTemp901(std::nanf(""),0,300,true)==-1);
  assert(freshTemp901(std::numeric_limits<float>::infinity(),0,300,true)==-1);
  uint32_t age=uint32_t(50)-uint32_t(0xfffffff0);
  assert(age==66 && freshTemp901(27,age,300,true)==27);
  puts("PASS: native telemetry boundaries / rollover / fan range and Mini GPIO profile");
}
