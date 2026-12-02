#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <FS.h>
#include <Preferences.h>
#include "NexusState.h"
#include "PetReaction.h"

class DisplayManager {
public:
  bool begin();
  void setAwake(bool awake) { awake_ = awake; if (ready_) display_.ssd1306_command(awake ? SSD1306_DISPLAYON : SSD1306_DISPLAYOFF); }
  void applyHardwareSettings(const NexusSettings& settings);
  bool saveCustomFace(const uint8_t* data, size_t len);
  void useDefaultFace();
  bool hasCustomFace() const;

  void triggerInstantMessage(NexusState& state, const String& msg);
  void pet(NexusState& s, bool right, uint32_t now) { pet_.touch(right, s.page, s.personality, now); }
  void update(NexusState& state, uint32_t now);

private:
  Adafruit_SSD1306 display_{128, 64, &Wire, -1};
  bool ready_ = false;
  bool customFace_ = false;
  Preferences facePrefs_;
  bool customFaceMounted_ = false;
  uint8_t customBuffer_[768] = {}; // 128x48 blue-zone custom bitmap cache

  PetReaction pet_;
  bool petVisible_ = false;
  bool awake_ = true;
  uint32_t blinkInterval_ = 4200;
  uint32_t lastDraw_ = 0;
  uint8_t lastFrame_[128 * 64 / 8] = {};
  uint32_t lastBlink_ = 0;
  bool blink_ = false;

  // Top Yellow Zone (y: 0..15)
  void drawTopPanel(const NexusState& s);
  void drawYellowHeader(const char* title, uint8_t iconType);

  // Home Blue Zone (y: 16..63)
  void drawHomeZone(const NexusState& s);
  void drawMinimalistFace(FacePresetId preset, ExpressionId expr);
  void drawPresetEarsAndNose(FacePresetId preset);
  void drawTimePresetView(const NexusState& s);
  void drawHourlyBigClock(const NexusState& s);

  // Sub-pages
  void drawMenu(const NexusState& s);
  void drawPersonalize(const NexusState& s);
  void drawLiveFeeds(const NexusState& s);
  void drawSettings(const NexusState& s);
  void drawTimerPage(const NexusState& s);
  void drawConnectivityPage(const NexusState& s);

  // Small 10x10 / 12x12 crisp OLED icons
  void drawIconWifi(int x, int y, bool active);
  void drawIconBt(int x, int y, bool active);
  void drawIconMoon(int x, int y, bool active);
  void drawIconSun(int x, int y);
  void drawIconWeather(int x, int y, uint8_t code);
  void drawIconMail(int x, int y);
  void drawIconClock(int x, int y);
  void drawIconGear(int x, int y);
  void drawIconTouch(int x, int y);
  void drawIconFeed(int x, int y);
  void drawIconNexusHex(int x, int y);
};
