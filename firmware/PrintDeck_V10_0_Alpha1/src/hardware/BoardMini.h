#pragma once
// PrintDeck Mini: Waveshare ESP32-S3-Zero / ST7789.
// TFT_eSPI User_Setup remains the exclusive owner of TFT SPI pin mapping.
#ifndef EXTERNAL_WS2812_PIN
#define EXTERNAL_WS2812_PIN 3  // GPIO3 strapping pin; keep high impedance at reset
#endif
namespace pd_board {
constexpr int screenWidth=320, screenHeight=240;
constexpr int resetButton=0, encoderA=13, encoderB=10, encoderSwitch=4;
constexpr int pauseResume=2, stop=1, shtSda=8, shtScl=9;
constexpr int onboardReservedLed=21, externalLed=EXTERNAL_WS2812_PIN;
constexpr int encoderEdgesPerStep=4, encoderDirection=1;
}
