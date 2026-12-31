#include <stdint.h>
#include <cstring>
#include <cassert>
#include <cstdio>
#define PROGMEM
#include "src/assets/VisualFontAtlas.h"
#include "src/assets/WebIcons.h"
static void pages(){
#include "src/web/generated/dashboard.h"
#include "src/web/generated/personalization.h"
#include "src/web/generated/intelligence.h"
  assert(std::strstr(DASHBOARD_HTML,"PrintDeck V10.0 Alpha 1"));
  assert(std::strstr(PERSONAL_HTML,"V10.0 A1 / MODULAR"));
  assert(std::strstr(page87,"Print Intelligence"));
}
int main(){
  assert(vf_tiny.height==13 && vf_body.height==18 && vf_title.height==28);
  assert(vf_number.height==35 && vf_clock.height==73);
  assert(vf_tiny.glyph && vf_clock.pixels);
  const uint8_t magic[]={0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a};
  assert(!std::memcmp(icon894_180,magic,8));
  assert(!std::memcmp(icon894_192,magic,8));
  assert(!std::memcmp(icon894_512,magic,8));
  assert(std::strstr(manifest894,"PrintDeck"));
  pages();
  puts("PASS: C++ syntax of extracted font / icon / web headers and asset signatures");
}
