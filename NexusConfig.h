#pragma once
#include <Arduino.h>

// Hardware Pinout (ESP32-WROOM-32 + 128x64 Dual-Color OLED + TTP223 Touch)
static constexpr uint8_t NEXUS_OLED_SDA = 21;
static constexpr uint8_t NEXUS_OLED_SCL = 22;
static constexpr uint8_t NEXUS_OLED_ADDRESS = 0x3C;
static constexpr uint8_t NEXUS_TOUCH_PIN = 27;
static constexpr uint8_t NEXUS_TOUCH_B_PIN = 32;

// Display Geometry (Yellow zone: 0..15, Blue zone: 16..63)
static constexpr uint16_t NEXUS_SCREEN_WIDTH = 128;
static constexpr uint16_t NEXUS_SCREEN_HEIGHT = 64;
static constexpr uint8_t NEXUS_YELLOW_HEIGHT = 16;

// Touch Timings
static constexpr uint32_t NEXUS_TOUCH_DEBOUNCE_MS = 35;
static constexpr uint32_t NEXUS_DOUBLE_TAP_MS = 320;
static constexpr uint32_t NEXUS_LONG_PRESS_MS = 800;
static constexpr uint32_t NEXUS_CHORD_WINDOW_MS = 150;
static constexpr uint32_t NEXUS_CHORD_HOLD_MS = 1500;
static constexpr uint32_t NEXUS_TOUCH_STARTUP_MS = 1000;
static constexpr uint32_t NEXUS_MIN_TAP_MS = 60;

// UI & Dynamic Behavior Timings
static constexpr uint32_t NEXUS_DISPLAY_REFRESH_MS = 50;      // 20 FPS smooth scroll/anim
static constexpr uint32_t NEXUS_PANEL_ROTATE_DEFAULT_MS = 8000;
static constexpr uint32_t NEXUS_MSG_HOLD_AFTER_SCROLL_MS = 5000;
static constexpr uint32_t NEXUS_MSG_SCROLL_STEP_MS = 35;
static constexpr uint32_t NEXUS_HOURLY_BIG_DURATION_MS = 60000; // 1 minute big time on :00

// Network & API Refresh Timings
static constexpr uint32_t NEXUS_WIFI_RETRY_MS = 25000;
static constexpr uint32_t NEXUS_WEATHER_UPDATE_MS = 600000;   // 10 min
static constexpr uint32_t NEXUS_FEEDS_UPDATE_MS = 300000;     // 5 min

static constexpr char NEXUS_SETUP_SSID[] = "NEXUS-SETUP";
static constexpr char NEXUS_BT_NAME[] = "NEXUS-V2";
static constexpr char NEXUS_FW_VERSION[] = "2.1.0";

static constexpr uint8_t MENU_COUNT = 6;
static constexpr uint8_t SETTINGS_COUNT = 4;
static constexpr uint8_t PRESET_COUNT = 6;
static constexpr uint8_t TOP_PANEL_COUNT = 4;

static constexpr uint32_t NEXUS_VERY_LONG_PRESS_MS = 2500;
static constexpr uint32_t NEXUS_TOUCH_STUCK_MS = 8000;
