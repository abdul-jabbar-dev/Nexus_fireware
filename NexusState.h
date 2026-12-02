#pragma once
#include <Arduino.h>
#include "NexusConfig.h"

enum NexusPage : uint8_t {
  PAGE_FACE = 0,
  PAGE_MENU,
  PAGE_PERSONALIZE,
  PAGE_LIVE_FEEDS,
  PAGE_SETTINGS,
  PAGE_TIMER,
  PAGE_CONNECTIVITY
};

enum SettingsSubPage : uint8_t {
  SET_ROOT = 0,
  SET_DISPLAY,
  SET_TOUCH,
  SET_SYSTEM
};

enum TopPanelId : uint8_t {
  PANEL_STATUS = 0,     // Connectivity & Quick Icons (Always reference base)
  PANEL_WEATHER,        // Live Internet Weather
  PANEL_DATETIME,       // Small Date & Time
  PANEL_TIMER_OR_MSG    // Timer or Active Instant Message
};

enum FacePresetId : uint8_t {
  PRESET_NORMAL = 0,
  PRESET_CAT,
  PRESET_TIGER,
  PRESET_PANDA,
  PRESET_CUSTOM,
  PRESET_TIME           // Dedicated Live Time preset (no facial expression)
};

enum ExpressionId : uint8_t {
  EXPR_HAPPY = 0,
  EXPR_CALM,
  EXPR_PLAYFUL,
  EXPR_SLEEPY,
  EXPR_SURPRISED,
  EXPR_SAD,
  EXPR_ANGRY,
  EXPR_THINKING,
  EXPRESSION_COUNT
};

enum PersonalityId : uint8_t {
  PERSONALITY_CALM = 0,
  PERSONALITY_HAPPY,
  PERSONALITY_PLAYFUL,
  PERSONALITY_SLEEPY,
  PERSONALITY_COUNT
};

enum FeedItemId : uint8_t {
  FEED_CRYPTO = 0,
  FEED_AQI,
  FEED_NEWS,
  FEED_QUOTE,
  FEED_COUNT
};

struct NexusSettings {
  uint8_t brightness = 80;         // 10 - 100
  bool nightMode = false;
  bool autoPanelRotate = true;
  uint8_t panelRotateSec = 8;      // 3 - 30s
  uint8_t tapSensitivity = 1;      // 0=Low, 1=Mid, 2=High
  bool reactionHigh = true;
  // Dhaka default coordinates for Open-Meteo (user can update via Web Dashboard)
  float latitude = 23.8103f;
  float longitude = 90.4125f;
};

struct NexusState {
  // Navigation
  NexusPage page = PAGE_FACE;
  SettingsSubPage settingsSub = SET_ROOT;
  uint8_t menuIndex = 0;
  uint8_t settingsIndex = 0;
  uint8_t personalizeIndex = 0;
  uint8_t feedIndex = 0;

  // Dynamic Home Top Panel
  TopPanelId topPanel = PANEL_STATUS;
  uint32_t lastPanelSwitchAt = 0;

  // Face & Preset Engine
  FacePresetId activePreset = PRESET_NORMAL;
  ExpressionId defaultExpression = EXPR_CALM;
  ExpressionId expression = EXPR_CALM;
  bool expressionAuto = true;
  const char* expressionReason = "Preset baseline";
  PersonalityId personality = PERSONALITY_CALM;

  // Instant Message & Scroll State (Right -> Left + 5s Hold)
  bool msgActive = false;
  String msgText = "";
  int16_t msgScrollX = 128;
  bool msgScrollDone = false;
  uint32_t msgHoldStartedAt = 0;
  uint32_t lastMsgScrollAt = 0;

  // Hourly Big Time State (:00 -> 1 minute big clock -> revert to Face + top Date/Time)
  bool hourlyBigActive = false;
  uint32_t hourlyBigStartedAt = 0;
  int8_t lastHourlyTriggeredHour = -1;

  // Connectivity & Live Data
  bool wifiConnected = false;
  bool bluetoothReady = false;
  String ipAddress = "0.0.0.0";
  String clockText = "--:--";
  String secondsText = "00";
  String dateText = "NOV 29";
  String timerText = "00:00";
  bool timerRunning = false;

  // Weather & Live Feeds
  String weatherTemp = "--C";
  String weatherCond = "SYNC";
  uint8_t weatherCode = 0;
  String btcPrice = "BTC --";
  String aqiValue = "AQI --";
  String newsHeadline = "NEXUS V2 LIVE READY";
  String dailyQuote = "STAY FOCUSED";

  // Settings & System
  NexusSettings settings;
  String lastEvent = "BOOT";
  bool dirty = true;
};
