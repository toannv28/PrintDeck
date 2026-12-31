// ---- Display (V2 dashboard layout) ----
String numberText(int value) { return value < 0 ? String("--") : String(value); }
String temperatureText(float value) { return !isfinite(value)||value<0 ? String("--") : String(value, 0); }
// V9.0.1: distinguish an absent/old field from a valid zero. Unsigned time
// subtraction remains correct over millis rollover. No changes to job or command data.
// freshTemp901 is implemented in src/core/TelemetryRules.cpp.
float visualTemp901(bool nozzle,bool target,bool online,uint32_t now){
  float value=nozzle?(target?printer.nozzleTarget:printer.nozzle):(target?printer.bedTarget:printer.bed);
  uint32_t at=nozzle?(target?printer.nozzleTargetAt:printer.nozzleAt):(target?printer.bedTargetAt:printer.bedAt);
  return freshTemp901(value,now-at,target?(nozzle?NOZZLE_MAX_C:BED_MAX_C):400.0f,online);
}
bool visualStateFresh901(bool online,uint32_t now){
  return online&&stateSeen&&now-lastStateReport<STALE_MS;
}
String formatTime(int minutes) {
  if (minutes < 0) return "--";
  char buf[24];
  snprintf(buf, sizeof(buf), "%02dh %02dm", minutes / 60, minutes % 60);
  return String(buf);
}
// stg_cur values published by printer, observed in BambuStudio and community protocol references.
// No fault/pause, filament change or unknown numeric stage is treated as preparation.
const char* preparingStageLabel(int stage){
  switch(stage){
    case 1:case 40:case 47:case 48:return "BED LEVELING";
    case 2:case 54:return "HEATING BED";
    case 3:case 25:case 31:return "CALIBRATING";
    case 7:case 64:return "HEATING NOZZLE";
    case 8:case 19:return "FLOW CALIBRATION";
    case 9:return "BED SCANNING";
    case 11:return "CHECK BUILD PLATE";
    case 13:return "HOMING";
    case 14:return "CLEANING NOZZLE";
    case 15:return "CHECK NOZZLE TEMP";
    default:return nullptr;
  }
}
bool preparingVisual(const String& state,int stage,int progress,int layer){
  if(state=="PREPARE"||state=="PREPARING"||state=="SLICING")return true;
  if(state!="RUNNING")return false;
  // Explicit prep stages take priority, even if the printer reports a small percentage.
  if(preparingStageLabel(stage))return true;
  // If a stage is unknown/no-special-activity, 0% before the first layer is a visual-only fallback.
  // Never override a known non-preparation stage (pause, filament change, errors, etc.).
  return (stage==-1||stage==0||stage==255)&&progress==0&&layer<=0;
}
bool printerPreparingVisual(){
  return preparingVisual(printer.state,printer.stage,printer.progress,printer.layer);
}
String displayState() {
  if(printer.state=="SLICING")return "SLICING";
  if (printerPreparingVisual()) return "PREPARING";
  if (printer.state == "RUNNING") return "PRINTING";
  if (printer.state == "FINISH") return "FINISHED";
  if (printer.state == "PAUSE") return "PAUSED";
  if (printer.state == "PREPARE") return "PREPARING";
  return printer.state;
}
bool printerOnline() {
  if(demo80)return true; // isolated simulated telemetry, never enables commands
  return WiFi.status() == WL_CONNECTED && mqtt.connected() &&
         receivedData && millis() - lastReport < STALE_MS;
}
#include "src/assets/VisualFontAtlas.h"

// Visual font renderer: 4-bit alpha bitmaps, no extra framebuffer.
const VisualFont& visualFont(int f);
int visualGlyphIndex(const VisualFont& f,uint16_t c);
const VisualFont& visualFont(int f){return f==1?vf_tiny:f==4?vf_title:f==5?vf_number:f==8?vf_clock:vf_body;}
int visualGlyphIndex(const VisualFont& f,uint16_t c){
  if(f.digitsOnly){if(c>='0'&&c<='9')return c-'0';switch(c){case ':':return 10;case '-':return 11;case '.':return 12;case '%':return 13;default:return 14;}}
  if(c==176)return 95;
  return c>=32&&c<=126?c-32:'?'-32;
}
uint16_t nextVisualChar(const String& s,size_t& i){
  uint8_t c=s[i++];if(c<128)return c;
  if(c==0xc2&&i<s.length()&&(uint8_t)s[i]==0xb0){i++;return 176;}
  // TFT bitmap subset supports Latin ASCII + degree, not full UTF-8 shaping.
  while(i<s.length()&&((uint8_t)s[i]&0xc0)==0x80)i++;
  return '?';
}
uint16_t mix565(uint16_t fg,uint16_t bg,int a){
  a=constrain(a,0,15);
  int r=(((fg>>11)*a+(bg>>11)*(15-a)+7)/15);
  int g=((((fg>>5)&63)*a+((bg>>5)&63)*(15-a)+7)/15);
  int b=(((fg&31)*a+(bg&31)*(15-a)+7)/15);
  return (uint16_t)((r<<11)|(g<<5)|b);
}
int visualWidth(const String& s,int f){
  const VisualFont& font=visualFont(f);int w=0;
  for(size_t i=0;i<s.length();){uint16_t c=nextVisualChar(s,i);w+=font.glyph[visualGlyphIndex(font,c)].advance;}
  return w;
}
void visualText(const String& s,int x,int y,uint16_t color,int f){
  const VisualFont& font=visualFont(f);
  for(size_t i=0;i<s.length();){
    uint16_t c=nextVisualChar(s,i);const VisualGlyph& g=font.glyph[visualGlyphIndex(font,c)];
    for(int yy=0;yy<g.h;yy++){
      int py=y+g.dy+yy;if(py<0||py>=SCREEN_H)continue;
      for(int xx=0;xx<g.w;xx++){
        int px=x+g.dx+xx;if(px<0||px>=SCREEN_W)continue;
        uint32_t n=yy*g.w+xx;uint8_t q=pgm_read_byte(font.pixels+g.off+(n>>1));int a=(n&1)?q&15:q>>4;
        if(a==15)spr.drawPixel(px,py,color);
        else if(a)spr.drawPixel(px,py,mix565(color,spr.readPixel(px,py),a));
      }
    }
    x+=g.advance;if(x>=SCREEN_W)break;
  }
}
void textAt(const String& value,int x,int y,uint16_t color,int font){visualText(value,x,y,color,font);}
void centerText(const String& value,int x,int y,uint16_t color,int font){
  visualText(value,x-visualWidth(value,font)/2,y-visualFont(font).height/2,color,font);
}
String fitText(String value,int width,int font){
  if(visualWidth(value,font)<=width)return value;
  String ellipsis="...";
  if(visualWidth(ellipsis,font)>width)return "";
  while(value.length()&&visualWidth(value+ellipsis,font)>width){
    size_t n=value.length()-1;
    while(n>0&&((uint8_t)value[n]&0xc0)==0x80)n--;
    value.remove(n);
  }
  return value+ellipsis;
}

void drawMessage(const String& title, const String& line1, const String& line2) {
  if (!spriteReady) {
    tft.fillScreen(BG);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FG, BG);
    tft.drawString(title, tft.width()/2, 65, 2);
    tft.drawString(line1, tft.width()/2, 100, 2);
    tft.drawString(line2, tft.width()/2, 125, 2);
    return;
  }
  spr.fillSprite(BG);
  centerText(title, 160, 75, GREEN, 4);
  centerText(line1, 160, 113, FG, 2);
  centerText(line2, 160, 137, GRAY, 2);
  pushFrame();
}
// PrintDeck mark, aligned with the embedded web/app icon (no decoded bitmap).
void drawBrand90(int x,int y,int size){
  auto X=[=](int v){return x+v*size/512;};
  auto Y=[=](int v){return y+v*size/512;};
  auto L=[=](int v){return max(1,v*size/512);};
  auto rect=[&](int a,int b,int c,int d,int r,uint16_t color){
    spr.fillRoundRect(X(a),Y(b),max(1,X(c)-X(a)),max(1,Y(d)-Y(b)),L(r),color);
  };
  auto diamond=[&](int mid,uint16_t c){
    spr.fillTriangle(X(256),Y(mid-27),X(342),Y(mid+12),X(170),Y(mid+12),c);
    spr.fillTriangle(X(170),Y(mid+12),X(342),Y(mid+12),X(256),Y(mid+51),c);
  };
  const uint16_t mint=0x4EF7,white=0xE7BE;
  rect(0,0,512,512,75,0x08A4);
  rect(80,80,432,432,80,0x1146);
  rect(124,112,388,136,12,mint);rect(232,132,280,164,8,mint);
  rect(196,156,316,218,16,white);
  spr.fillTriangle(X(208),Y(212),X(304),Y(212),X(279),Y(247),white);
  spr.fillTriangle(X(208),Y(212),X(279),Y(247),X(233),Y(247),white);
  rect(248,247,264,265,4,mint);
  diamond(338,0x23AD);diamond(312,0x3573);diamond(286,0x6718);
  rect(144,396,368,407,5,mint);
}

void drawStartupAnimation(){
  if(!spriteReady||!personal.bootStyle||digitalRead(RESET_BUTTON_PIN)==LOW)return;
  int frames=personal.bootStyle==1?10:1;
  for(int i=0;i<frames;i++){
    if(digitalRead(RESET_BUTTON_PIN)==LOW)break;
    spr.fillSprite(BG);
    drawBrand90(120,24,80);
    centerText(fitText(String(personal.brand),300,4),160,132,FG,4);
    centerText("V10.0 A1 / MODULAR",160,163,GRAY,1);
    spr.fillRoundRect(60,193,200,6,3,TRACK);
    spr.fillRoundRect(60,193,200*(i+1)/frames,6,3,ACCENT);
    pushFrame();
    delay(personal.bootStyle==1?65:180);
  }
}
