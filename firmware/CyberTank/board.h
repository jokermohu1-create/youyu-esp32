#pragma once
// 0 = bare, 1 = ST7789, 2 = ST7789 + button, 3 = landscape ILI9341.
// See docs/hardware.md for our ILI9341 wiring. Verify your own module first.
#ifndef TANK_PROFILE
#define TANK_PROFILE 0
#endif
#ifndef TANK_PHONE
#define TANK_PHONE 0
#endif
#ifndef TANK_GESTURES
#define TANK_GESTURES 0
#endif
static_assert(TANK_PROFILE>=0 && TANK_PROFILE<=3, "Bad TANK_PROFILE");
namespace board {
constexpr int Sck=4, Mosi=5, Reset=6, Dc=7, Cs=15;
constexpr int Key=17;  // momentary switch to GND, active low
constexpr int PairKey=0; // Onboard BOOT, sampled only after startup on phone builds.
// Optional ESP32-S3 test harness. Confirm the actual board before wiring.
constexpr int TouchPad=1, Vibration=2;
// Backlight is intentionally not assigned. Confirm module circuit first.
constexpr unsigned SpiHz=16000000;
constexpr int PanelRotation=TANK_PROFILE==3?1:0;
constexpr int Offset=TANK_PROFILE==3?40:0;
constexpr const char* DisplayKey=TANK_PROFILE==3?"iliView":"display1";
constexpr unsigned FrameMs=50;
}
