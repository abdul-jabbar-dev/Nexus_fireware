#include "DisplayManager.h"
#include "NexusConfig.h"
#include "PersonalityManager.h"
#include <string.h>

bool DisplayManager::begin() {
  if (!Wire.begin(NEXUS_OLED_SDA, NEXUS_OLED_SCL)) return false;
  for (uint8_t address : {NEXUS_OLED_ADDRESS, uint8_t(0x3D)}) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() != 0) continue;
    ready_ = display_.begin(SSD1306_SWITCHCAPVCC, address, false, false);
    break;
  }
  if (ready_) {
    display_.setTextWrap(false);
    display_.clearDisplay();
    display_.display();
    customFaceMounted_ = facePrefs_.begin("nexus_face", false);
    if (customFaceMounted_ && facePrefs_.isKey("bitmap")) {
      customFace_ = facePrefs_.getBytes("bitmap", customBuffer_, sizeof(customBuffer_))
                    == sizeof(customBuffer_);
    }
  }
  return ready_;
}

void DisplayManager::applyHardwareSettings(const NexusSettings& cfg) {
  if (!ready_) return;
  display_.dim(cfg.nightMode || cfg.brightness < 35);
}

bool DisplayManager::saveCustomFace(const uint8_t* data, size_t len) {
  if (!customFaceMounted_ || !data || len != sizeof(customBuffer_)) return false;
  if (facePrefs_.putBytes("bitmap", data, len) != len) return false;
  memcpy(customBuffer_, data, len);
  customFace_ = true;
  return true;
}

void DisplayManager::useDefaultFace() {
  if (customFaceMounted_) facePrefs_.remove("bitmap");
  customFace_ = false;
}

bool DisplayManager::hasCustomFace() const { return customFace_; }

void DisplayManager::triggerInstantMessage(NexusState& s, const String& msg) {
  String clean = msg;
  clean.trim();
  if (clean.isEmpty()) return;
  s.msgText = clean;
  s.msgActive = true;
  s.msgScrollX = 128;
  s.msgScrollDone = false;
  s.msgHoldStartedAt = 0;
  s.lastMsgScrollAt = millis();
  s.dirty = true;
}

// --- Crisp Pixel Icons (Yellow & Blue zones) ---
void DisplayManager::drawIconNexusHex(int x, int y) {
  display_.drawLine(x+4, y, x+8, y, SSD1306_WHITE);
  display_.drawLine(x+8, y, x+11, y+5, SSD1306_WHITE);
  display_.drawLine(x+11, y+5, x+8, y+10, SSD1306_WHITE);
  display_.drawLine(x+8, y+10, x+4, y+10, SSD1306_WHITE);
  display_.drawLine(x+4, y+10, x+1, y+5, SSD1306_WHITE);
  display_.drawLine(x+1, y+5, x+4, y, SSD1306_WHITE);
  display_.drawPixel(x+4, y+4, SSD1306_WHITE);
  display_.drawPixel(x+8, y+4, SSD1306_WHITE);
  display_.drawLine(x+5, y+7, x+7, y+7, SSD1306_WHITE);
}

void DisplayManager::drawIconWifi(int x, int y, bool active) {
  if (!active) {
    display_.drawLine(x+1, y+2, x+9, y+10, SSD1306_WHITE);
    display_.drawLine(x+9, y+2, x+1, y+10, SSD1306_WHITE);
    return;
  }
  display_.drawPixel(x+5, y+10, SSD1306_WHITE);
  display_.drawCircleHelper(x+5, y+10, 3, 1, SSD1306_WHITE);
  display_.drawCircleHelper(x+5, y+10, 3, 2, SSD1306_WHITE);
  display_.drawCircleHelper(x+5, y+10, 6, 1, SSD1306_WHITE);
  display_.drawCircleHelper(x+5, y+10, 6, 2, SSD1306_WHITE);
}

void DisplayManager::drawIconBt(int x, int y, bool active) {
  display_.drawLine(x+4, y+1, x+4, y+11, SSD1306_WHITE);
  display_.drawLine(x+4, y+1, x+8, y+4, SSD1306_WHITE);
  display_.drawLine(x+8, y+4, x+2, y+8, SSD1306_WHITE);
  display_.drawLine(x+4, y+11, x+8, y+8, SSD1306_WHITE);
  display_.drawLine(x+8, y+8, x+2, y+4, SSD1306_WHITE);
  if (!active) display_.drawPixel(x+10, y+10, SSD1306_WHITE);
}

void DisplayManager::drawIconMoon(int x, int y, bool active) {
  display_.fillCircle(x+5, y+6, 4, SSD1306_WHITE);
  if (active) display_.fillCircle(x+7, y+4, 3, SSD1306_BLACK);
}

void DisplayManager::drawIconSun(int x, int y) {
  display_.fillCircle(x+5, y+6, 3, SSD1306_WHITE);
  display_.drawPixel(x+5, y+1, SSD1306_WHITE);
  display_.drawPixel(x+5, y+11, SSD1306_WHITE);
  display_.drawPixel(x+0, y+6, SSD1306_WHITE);
  display_.drawPixel(x+10, y+6, SSD1306_WHITE);
}

void DisplayManager::drawIconWeather(int x, int y, uint8_t code) {
  if (code == 0) { drawIconSun(x, y); return; }
  display_.fillCircle(x+4, y+7, 3, SSD1306_WHITE);
  display_.fillCircle(x+8, y+6, 4, SSD1306_WHITE);
  display_.fillRect(x+3, y+7, 7, 3, SSD1306_WHITE);
  if (code >= 51) {
    display_.drawPixel(x+4, y+11, SSD1306_WHITE);
    display_.drawPixel(x+8, y+11, SSD1306_WHITE);
  }
}

void DisplayManager::drawIconMail(int x, int y) {
  display_.drawRect(x, y+2, 12, 8, SSD1306_WHITE);
  display_.drawLine(x, y+2, x+6, y+6, SSD1306_WHITE);
  display_.drawLine(x+6, y+6, x+11, y+2, SSD1306_WHITE);
}

void DisplayManager::drawIconClock(int x, int y) {
  display_.drawCircle(x+5, y+6, 5, SSD1306_WHITE);
  display_.drawLine(x+5, y+6, x+5, y+3, SSD1306_WHITE);
  display_.drawLine(x+5, y+6, x+8, y+6, SSD1306_WHITE);
}

void DisplayManager::drawIconGear(int x, int y) {
  display_.drawCircle(x+5, y+6, 4, SSD1306_WHITE);
  display_.drawCircle(x+5, y+6, 1, SSD1306_WHITE);
  display_.drawPixel(x+5, y+1, SSD1306_WHITE);
  display_.drawPixel(x+5, y+11, SSD1306_WHITE);
  display_.drawPixel(x+0, y+6, SSD1306_WHITE);
  display_.drawPixel(x+10, y+6, SSD1306_WHITE);
}

void DisplayManager::drawIconTouch(int x, int y) {
  display_.drawRoundRect(x+3, y+3, 5, 8, 2, SSD1306_WHITE);
  display_.drawCircle(x+5, y+2, 3, SSD1306_WHITE);
}

void DisplayManager::drawIconFeed(int x, int y) {
  display_.fillCircle(x+2, y+9, 1, SSD1306_WHITE);
  display_.drawCircleHelper(x+2, y+9, 4, 2, SSD1306_WHITE);
  display_.drawCircleHelper(x+2, y+9, 7, 2, SSD1306_WHITE);
}

// --- Yellow Zone (Rows 0..15) ---
void DisplayManager::drawYellowHeader(const char* title, uint8_t iconType) {
  if (iconType == 1) drawIconNexusHex(2, 2);
  else if (iconType == 2) drawIconGear(2, 2);
  else if (iconType == 3) drawIconFeed(2, 2);
  else drawIconClock(2, 2);

  display_.setTextSize(1);
  display_.setCursor(18, 4);
  display_.print(title);
  display_.drawFastHLine(0, 15, 128, SSD1306_WHITE);
}

void DisplayManager::drawTopPanel(const NexusState& s) {
  // Priority 1: Instant Message Scroll (Right -> Left + 5s Hold)
  if (s.msgActive) {
    drawIconMail(2, 2);
    display_.setTextSize(1);
    display_.setCursor(max(16, (int)s.msgScrollX), 4);
    display_.print(s.msgText);
    return;
  }

  // Priority 2: Hourly Big Clock indicator in yellow bar
  if (s.hourlyBigActive) {
    drawIconClock(2, 2);
    display_.setTextSize(1);
    display_.setCursor(18, 4);
    display_.print(s.dateText);
    return;
  }

  // Normal Dynamic Top Panels
  switch (s.topPanel) {
    case PANEL_STATUS: {
      // Connection-only status row: hide disconnected services completely.
      // Center the remaining icons so the yellow strip stays minimal.
      const bool wifiOn = s.wifiConnected;
      const bool btOn = s.bluetoothReady;
      if (wifiOn && btOn) {
        drawIconWifi(51, 2, true);
        drawIconBt(69, 2, true);
      } else if (wifiOn) {
        drawIconWifi(59, 2, true);
      } else if (btOn) {
        drawIconBt(59, 2, true);
      }
      // No disconnected icon, placeholder, label, or decorative status text.
      break;
    }

    case PANEL_WEATHER:
      drawIconWeather(4, 2, s.weatherCode);
      display_.setTextSize(1);
      display_.setCursor(22, 4);
      display_.print(s.weatherCond);
      display_.setCursor(92, 4);
      display_.print(s.weatherTemp);
      break;

    case PANEL_DATETIME:
      drawIconClock(4, 2);
      display_.setTextSize(1);
      display_.setCursor(22, 4);
      display_.print(s.dateText);
      display_.setCursor(92, 4);
      display_.print(s.clockText);
      break;

    case PANEL_TIMER_OR_MSG:
      drawIconClock(4, 2);
      display_.setTextSize(1);
      display_.setCursor(22, 4);
      display_.print(s.timerRunning ? "FOCUS" : "IDLE");
      display_.setCursor(90, 4);
      display_.print(s.timerText);
      break;
  }
}

// --- Blue Zone (Rows 16..63): Minimalist Face & Presets ---
void DisplayManager::drawPresetEarsAndNose(FacePresetId preset) {
  if (preset == PRESET_CAT) {
    // Simple minimalist triangle ears + tiny nose
    display_.drawTriangle(26, 23, 33, 17, 40, 23, SSD1306_WHITE);
    display_.drawTriangle(88, 23, 95, 17, 102, 23, SSD1306_WHITE);
    display_.fillTriangle(62, 39, 66, 39, 64, 42, SSD1306_WHITE);
  } else if (preset == PRESET_TIGER) {
    // Bold ears + nose + minimal cheek marks
    display_.fillTriangle(26, 23, 33, 17, 40, 23, SSD1306_WHITE);
    display_.fillTriangle(88, 23, 95, 17, 102, 23, SSD1306_WHITE);
    display_.fillTriangle(61, 39, 67, 39, 64, 43, SSD1306_WHITE);
    display_.drawFastHLine(24, 38, 7, SSD1306_WHITE);
    display_.drawFastHLine(97, 38, 7, SSD1306_WHITE);
  } else if (preset == PRESET_PANDA) {
    // Round ears + oval nose
    display_.fillCircle(33, 21, 5, SSD1306_WHITE);
    display_.fillCircle(95, 21, 5, SSD1306_WHITE);
    display_.fillRoundRect(61, 39, 7, 4, 2, SSD1306_WHITE);
  }
}

void DisplayManager::drawMinimalistFace(FacePresetId preset, ExpressionId expr) {
  if (preset == PRESET_CUSTOM && customFace_) {
    display_.drawBitmap(0, 16, customBuffer_, 128, 48, SSD1306_WHITE);
    return;
  }

  drawPresetEarsAndNose(preset);

  // Minimalist flat-shape eyes (y ~ 30)
  const int lx = 38, rx = 74, ey = 30, ew = 16;
  if (blink_) {
    display_.fillRect(lx, ey + 2, ew, 2, SSD1306_WHITE);
    display_.fillRect(rx, ey + 2, ew, 2, SSD1306_WHITE);
  } else {
    switch (expr) {
      case EXPR_HAPPY:
        display_.drawCircleHelper(lx + 8, ey + 5, 7, 1, SSD1306_WHITE);
        display_.drawCircleHelper(lx + 8, ey + 5, 7, 2, SSD1306_WHITE);
        display_.drawCircleHelper(rx + 8, ey + 5, 7, 1, SSD1306_WHITE);
        display_.drawCircleHelper(rx + 8, ey + 5, 7, 2, SSD1306_WHITE);
        break;
      case EXPR_PLAYFUL:
        display_.fillRoundRect(lx, ey, ew, 5, 2, SSD1306_WHITE);
        display_.fillRect(rx, ey + 2, ew, 2, SSD1306_WHITE);
        break;
      case EXPR_SLEEPY:
        display_.fillRect(lx, ey + 3, ew, 2, SSD1306_WHITE);
        display_.fillRect(rx, ey + 3, ew, 2, SSD1306_WHITE);
        break;
      case EXPR_SURPRISED:
        display_.drawCircle(lx + 8, ey + 2, 5, SSD1306_WHITE);
        display_.drawCircle(rx + 8, ey + 2, 5, SSD1306_WHITE);
        break;
      case EXPR_ANGRY:
        display_.drawLine(lx, ey, lx + ew, ey + 4, SSD1306_WHITE);
        display_.drawLine(rx, ey + 4, rx + ew, ey, SSD1306_WHITE);
        break;
      case EXPR_SAD:
        display_.drawLine(lx, ey + 4, lx + ew, ey, SSD1306_WHITE);
        display_.drawLine(rx, ey, rx + ew, ey + 4, SSD1306_WHITE);
        break;
      default: // CALM / THINKING
        display_.fillRoundRect(lx, ey, ew, 5, 2, SSD1306_WHITE);
        display_.fillRoundRect(rx, ey, ew, 5, 2, SSD1306_WHITE);
        break;
    }
  }

  // Minimalist curved/line mouth (y ~ 50)
  const int mx = 64, my = 49;
  switch (expr) {
    case EXPR_HAPPY:
    case EXPR_PLAYFUL:
    case EXPR_CALM:
      display_.drawCircleHelper(mx, my - 3, 8, 4, SSD1306_WHITE);
      display_.drawCircleHelper(mx, my - 3, 8, 8, SSD1306_WHITE);
      break;
    case EXPR_SAD:
    case EXPR_ANGRY:
      display_.drawCircleHelper(mx, my + 5, 7, 1, SSD1306_WHITE);
      display_.drawCircleHelper(mx, my + 5, 7, 2, SSD1306_WHITE);
      break;
    case EXPR_SURPRISED:
      display_.drawCircle(mx, my, 4, SSD1306_WHITE);
      break;
    default:
      display_.fillRect(mx - 6, my, 12, 2, SSD1306_WHITE);
      break;
  }
}

void DisplayManager::drawTimePresetView(const NexusState& s) {
  // Dedicated Live Time preset: NO facial expression
  display_.setTextSize(3);
  display_.setCursor(10, 26);
  display_.print(s.clockText);
  display_.setTextSize(1);
  display_.setCursor(104, 38);
  display_.print(":");
  display_.print(s.secondsText);
}

void DisplayManager::drawHourlyBigClock(const NexusState& s) {
  // Large hour:minute display for 1 minute at :00
  display_.setTextSize(3);
  display_.setCursor(19, 28);
  display_.print(s.clockText);
}

void DisplayManager::drawHomeZone(const NexusState& s) {
  drawTopPanel(s);
  if (s.hourlyBigActive) {
    drawHourlyBigClock(s);
  } else if (s.activePreset == PRESET_TIME) {
    drawTimePresetView(s);
  } else {
    drawMinimalistFace(s.activePreset, s.expression);
  }
}

// --- Large Text Menu & Icon-Driven Sub-Pages ---
void DisplayManager::drawMenu(const NexusState& s) {
  drawYellowHeader("MENU", 1);
  static const char* const items[] = {
    "HOME", "PERSONALIZE", "LIVE FEEDS", "SETTINGS", "TIMER", "NETWORK"
  };
  display_.setTextSize(2);
  uint8_t startIdx = (s.menuIndex >= 2) ? (s.menuIndex - 1) : 0;
  for (uint8_t row = 0; row < 2; row++) {
    uint8_t idx = startIdx + row;
    if (idx >= MENU_COUNT) break;
    int y = 22 + row * 21;
    bool sel = (idx == s.menuIndex);
    display_.setCursor(2, y);
    display_.print(sel ? ">" : " ");
    display_.print(items[idx]);
  }
}

void DisplayManager::drawPersonalize(const NexusState& s) {
  drawYellowHeader("PERSONALIZE", 1);
  display_.setTextSize(2);
  display_.setCursor(4, 21);
  display_.print(PersonalityManager::presetName(s.activePreset));
  display_.setCursor(4, 43);
  display_.print(PersonalityManager::personalityName(s.personality));
}

void DisplayManager::drawLiveFeeds(const NexusState& s) {
  drawYellowHeader("LIVE FEEDS", 3);
  display_.setTextSize(2);
  if (s.feedIndex == 0) {
    display_.setCursor(4, 22);
    display_.print(s.btcPrice);
    display_.setCursor(4, 44);
    display_.print(s.aqiValue);
  } else {
    display_.setTextSize(1);
    display_.setCursor(4, 24);
    display_.print("NEWS:");
    display_.setCursor(4, 38);
    display_.print(s.newsHeadline.substring(0, 20));
    display_.setCursor(4, 50);
    if (s.newsHeadline.length() > 20) display_.print(s.newsHeadline.substring(20, 40));
  }
}

void DisplayManager::drawSettings(const NexusState& s) {
  if (s.settingsSub == SET_ROOT) {
    drawYellowHeader("SETTINGS", 2);
    // Icon-first large visual tiles for Display, Touch, Network, Backup
    const int xs[4] = {12, 42, 72, 102};
    for (uint8_t i = 0; i < 4; i++) {
      if (s.settingsIndex == i) {
        display_.drawRoundRect(xs[i] - 4, 24, 22, 26, 4, SSD1306_WHITE);
      }
    }
    drawIconSun(xs[0] + 1, 31);
    drawIconTouch(xs[1] + 1, 31);
    drawIconWifi(xs[2] + 1, 31, s.wifiConnected);
    drawIconGear(xs[3] + 1, 31);
  } else if (s.settingsSub == SET_DISPLAY) {
    drawYellowHeader("DISPLAY", 2);
    drawIconSun(6, 24);
    // Visual brightness bar
    display_.drawRect(26, 25, 92, 10, SSD1306_WHITE);
    int fillW = map(s.settings.brightness, 10, 100, 10, 88);
    display_.fillRect(28, 27, fillW, 6, SSD1306_WHITE);

    drawIconMoon(6, 44, s.settings.nightMode);
    display_.setTextSize(2);
    display_.setCursor(28, 43);
    display_.print(s.settings.nightMode ? "NIGHT ON" : "DAY MODE");
  } else if (s.settingsSub == SET_TOUCH) {
    drawYellowHeader("TOUCH", 2);
    drawIconTouch(6, 30);
    display_.setTextSize(2);
    display_.setCursor(28, 24);
    display_.print(s.settings.tapSensitivity == 2 ? "HIGH" : (s.settings.tapSensitivity == 0 ? "LOW" : "MID"));
    display_.setTextSize(1);
    display_.setCursor(28, 48);
    display_.print("TAP:SWAP HOLD:MENU");
  } else {
    drawYellowHeader("SYSTEM", 2);
    display_.setTextSize(1);
    display_.setCursor(4, 22);
    display_.print("RAM: ");
    display_.print(ESP.getFreeHeap() / 1024);
    display_.print("KB  FW ");
    display_.print(NEXUS_FW_VERSION);
    display_.setCursor(4, 36);
    display_.print("IP: ");
    display_.print(s.ipAddress);
    display_.setCursor(4, 50);
    display_.print("B HOLD: HOME");
  }
}

void DisplayManager::drawTimerPage(const NexusState& s) {
  drawYellowHeader("FOCUS TIMER", 0);
  display_.setTextSize(3);
  display_.setCursor(19, 26);
  display_.print(s.timerText);
}

void DisplayManager::drawConnectivityPage(const NexusState& s) {
  drawYellowHeader("NETWORK", 1);
  display_.setTextSize(1);
  display_.setCursor(4, 22);
  display_.print("WIFI: ");
  display_.print(s.wifiConnected ? "OK" : "AP MODE");
  display_.setCursor(4, 36);
  display_.print("IP: ");
  display_.print(s.ipAddress);
  display_.setCursor(4, 50);
  display_.print("BT: ");
  display_.print(s.bluetoothReady ? NEXUS_BT_NAME : "OFF");
}

void DisplayManager::update(NexusState& s, uint32_t now) {
  if (!ready_) return;

  // Handle Instant Message Scrolling (Right -> Left + 5s Hold after finish)
  if (s.msgActive) {
    if (!s.msgScrollDone) {
      if (now - s.lastMsgScrollAt >= NEXUS_MSG_SCROLL_STEP_MS) {
        s.lastMsgScrollAt = now;
        int16_t textPx = (int16_t)s.msgText.length() * 6;
        if (textPx <= 108) {
          s.msgScrollX = 18;
          s.msgScrollDone = true;
          s.msgHoldStartedAt = now;
        } else {
          s.msgScrollX -= 2;
          if (s.msgScrollX + textPx <= 124) {
            s.msgScrollDone = true;
            s.msgHoldStartedAt = now;
          }
        }
        s.dirty = true;
      }
    } else if (now - s.msgHoldStartedAt >= NEXUS_MSG_HOLD_AFTER_SCROLL_MS) {
      s.msgActive = false;
      s.msgScrollDone = false;
      s.dirty = true;
    }
  }

  // Handle 1-minute Hourly Big Time expiration -> return to Face + top Date/Time
  if (s.hourlyBigActive && (now - s.hourlyBigStartedAt >= NEXUS_HOURLY_BIG_DURATION_MS)) {
    s.hourlyBigActive = false;
    s.topPanel = PANEL_DATETIME;
    s.dirty = true;
  }

  // Auto-rotate Top Panel when on Home Page (if not overridden by active message)
  if (s.page == PAGE_FACE && !s.msgActive && !s.hourlyBigActive && s.settings.autoPanelRotate) {
    uint32_t interval = (uint32_t)s.settings.panelRotateSec * 1000UL;
    if (now - s.lastPanelSwitchAt >= interval) {
      s.lastPanelSwitchAt = now;
      s.topPanel = static_cast<TopPanelId>((s.topPanel + 1) % TOP_PANEL_COUNT);
      s.dirty = true;
    }
  }

  // Natural Blinking for Face Presets
  if (s.page == PAGE_FACE && s.activePreset != PRESET_TIME && s.activePreset != PRESET_CUSTOM) {
    if (!blink_ && (now - lastBlink_ > blinkInterval_)) {
      blink_ = true;
      lastBlink_ = now;
      s.dirty = true;
    } else if (blink_ && (now - lastBlink_ > 120)) {
      blink_ = false;
      blinkInterval_ = random(2800, 6200) + (s.personality == PERSONALITY_SLEEPY ? 1500 : 0);
      s.dirty = true;
    }
  }

  const bool pet = pet_.active(s.page, now) && awake_ && !s.msgActive && !s.hourlyBigActive;
  if (!awake_) return;
  if (pet == petVisible_) {
    if (pet && now - lastDraw_ < 66) return;
    if (!pet && !s.dirty && now - lastDraw_ < 250) return;
  }
  petVisible_ = pet;
  lastDraw_ = now;
  s.dirty = false;

  display_.clearDisplay();
  display_.setTextColor(SSD1306_WHITE);

  if (pet) {
    if (s.page == PAGE_FACE) drawTopPanel(s);
    else drawYellowHeader("PERSONALIZE", 1);
    pet_.draw(display_, now);
  } else switch (s.page) {
    case PAGE_FACE:         drawHomeZone(s); break;
    case PAGE_MENU:         drawMenu(s); break;
    case PAGE_PERSONALIZE:  drawPersonalize(s); break;
    case PAGE_LIVE_FEEDS:   drawLiveFeeds(s); break;
    case PAGE_SETTINGS:     drawSettings(s); break;
    case PAGE_TIMER:        drawTimerPage(s); break;
    case PAGE_CONNECTIVITY: drawConnectivityPage(s); break;
  }

  auto* frame = display_.getBuffer();
  if (memcmp(lastFrame_, frame, sizeof(lastFrame_)) != 0) {
    memcpy(lastFrame_, frame, sizeof(lastFrame_));
    display_.display();
  }
}
