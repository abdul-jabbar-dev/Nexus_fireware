#include <Arduino.h>
#include "GestureMapper.h"
#include <esp_task_wdt.h>
#include "NexusConfig.h"
#include "NexusState.h"
#include "StorageManager.h"
#include "DisplayManager.h"
#include "TouchManager.h"
#include "PersonalityManager.h"
#include "TimerManager.h"
#include "TimeManager.h"
#include "ConnectivityManager.h"
#include "WebDashboard.h"
#include "BluetoothManager.h"
#include "FeedManager.h"

NexusState nexus;
StorageManager storage;
DisplayManager displayManager;
TouchManager touchManager;
PersonalityManager personality;
TimerManager timers;
TimeManager timeManager;
ConnectivityManager connectivity;
WebDashboard dashboard;
BluetoothManager bluetooth;
FeedManager feeds;

static String serialLine;

void onGesture(TouchGesture gesture);
void onCommand(const String& command);

static GestureMapper gestureMapper;
static bool displayIdle = false;
void handleRemoteGesture(uint8_t code) {
  if (code < GESTURE_COUNT) onGesture(static_cast<TouchGesture>(code));
}

void setup() {
  Serial.begin(115200);
  delay(50);

  // Enable hardware watchdog (8s) for production stability (ESP-IDF v4 & v5 compatible)
#if defined(ESP_IDF_VERSION) && (ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0))
  esp_task_wdt_config_t wdt_config = {
    .timeout_ms = 8000,
    .idle_core_mask = (1 << portNUM_PROCESSORS) - 1,
    .trigger_panic = true
  };
  esp_task_wdt_reconfigure(&wdt_config);
#else
  esp_task_wdt_init(8, true);
#endif
  esp_task_wdt_add(NULL);

  storage.begin();
  storage.loadSession(nexus);

  if (!displayManager.begin()) {
    Serial.println("NEXUS: OLED init failed (check SDA 21, SCL 22)");
  }
  displayManager.applyHardwareSettings(nexus.settings);
  personality.automatic(nexus);
  displayManager.update(nexus, millis());

  timers.begin();
  timeManager.begin();
  feeds.begin();
  connectivity.begin(storage.loadSSID(), storage.loadPassword());
  dashboard.begin(connectivity);
  // Keep Classic Bluetooth off while isolating the boot-time panic.
  Serial.println("NEXUS: Bluetooth disabled; USB serial and Wi-Fi available");
  touchManager.begin(onGesture);

  nexus.lastEvent = "READY";
  Serial.println("NEXUS V2.1.0 READY (Send MSG:<text> via USB serial)");
}

void pollSerialBridge() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (serialLine.length() > 0) {
        onCommand(serialLine);
        serialLine.clear();
      }
    } else if (c >= 32 && c <= 126 && serialLine.length() < 120) {
      serialLine += c;
    }
  }
}

void loop() {
  esp_task_wdt_reset();
  const uint32_t now = millis();

  pollSerialBridge();
  connectivity.update();
  dashboard.update();
  bluetooth.update();
  touchManager.update(nexus.settings.tapSensitivity, gestureMapper.profile);

  if (timers.update()) {
    personality.react(EXPR_HAPPY, "Timer complete", 5000);
    displayManager.triggerInstantMessage(nexus, "TIMER DONE!");
  }

  const bool connected = connectivity.connected();
  if (connected && !nexus.wifiConnected) {
    personality.react(EXPR_SURPRISED, "Wi-Fi online", 2500);
    nexus.dirty = true;
  }
  nexus.wifiConnected = connected;
  // Show Bluetooth icon only while a remote Bluetooth client is connected.
  nexus.bluetoothReady = bluetooth.connected();

  const String ip = connectivity.ipAddress();
  if (ip != nexus.ipAddress) {
    nexus.ipAddress = ip;
    nexus.dirty = true;
  }

  timeManager.update(nexus, now);
  feeds.update(nexus, now);
  personality.update(nexus, now);

  nexus.timerText = timers.displayText();
  nexus.timerRunning = timers.isRunning();

  displayManager.update(nexus, now);
}

void onGesture(TouchGesture gesture) {
  using A = GestureAction;
  if (gesture >= GESTURE_COUNT) return;
  Serial.printf("Touch: %u at %lu ms\n", unsigned(gesture), (unsigned long)millis());
  if (gestureMapper.profile == GestureMapper::Off) return;
  if (displayIdle) {
    if (gesture == GESTURE_BOTH_LONG) {
      displayIdle = false;
      displayManager.setAwake(true);
      nexus.dirty = true;
    }
    return;
  }
  const auto action = gestureMapper.resolve(nexus.page, gesture);
  switch (action) {
    case A::PetRight:
    case A::PetLeft:
      displayManager.pet(nexus, action == A::PetRight, millis());
      return;
    case A::None: return;
    case A::Forward: gesture = GESTURE_SINGLE; break;
    case A::Select: gesture = GESTURE_LONG; break;
    case A::Shortcut: gesture = GESTURE_DOUBLE; break;
    case A::Home: gesture = GESTURE_VERY_LONG; break;
    case A::Back:
      if (nexus.page == PAGE_MENU) nexus.page = PAGE_FACE;
      else if (nexus.page == PAGE_SETTINGS && nexus.settingsSub != SET_ROOT) nexus.settingsSub = SET_ROOT;
      else if (nexus.page != PAGE_FACE) nexus.page = PAGE_MENU;
      nexus.dirty = true; return;
    case A::Reverse:
      if (nexus.page == PAGE_MENU) nexus.menuIndex = (nexus.menuIndex + MENU_COUNT - 1) % MENU_COUNT;
      else if (nexus.page == PAGE_FACE) {
        nexus.topPanel = TopPanelId((nexus.topPanel + TOP_PANEL_COUNT - 1) % TOP_PANEL_COUNT);
        nexus.lastPanelSwitchAt = millis();
      }
      nexus.dirty = true; return;
    case A::Connectivity: nexus.page = PAGE_CONNECTIVITY; nexus.dirty = true; return;
    case A::QuickSettings: nexus.page = PAGE_SETTINGS; nexus.settingsSub = SET_ROOT; nexus.dirty = true; return;
    case A::Expression: {
      auto next = ExpressionId((nexus.expression + 1) % EXPRESSION_COUNT);
      personality.react(next, "Touch expression", 3500);
      break;
    }
    case A::Playful: personality.react(EXPR_PLAYFUL, "Touch reaction", 2200); break;
    case A::Dismiss: nexus.msgActive = false; break;
    case A::StopTimer: timers.stop(); break;
    case A::Idle: displayIdle = true; displayManager.setAwake(false); return;
    default: return;
  }
  nexus.dirty = true;

  if (gesture == GESTURE_SINGLE) {
    if (nexus.page == PAGE_FACE) {
      // Dismiss active message early OR swap top panel + trigger expression reaction
      if (nexus.msgActive) {
        nexus.msgActive = false;
      } else if (nexus.hourlyBigActive) {
        nexus.hourlyBigActive = false;
      } else {
        nexus.topPanel = static_cast<TopPanelId>((nexus.topPanel + 1) % TOP_PANEL_COUNT);
        nexus.lastPanelSwitchAt = millis();
        if (nexus.activePreset != PRESET_TIME && nexus.activePreset != PRESET_CUSTOM) {
          personality.react(EXPR_PLAYFUL, "Tap reaction", 2200);
        }
      }
    } else if (nexus.page == PAGE_MENU) {
      nexus.menuIndex = (nexus.menuIndex + 1) % MENU_COUNT;
    } else if (nexus.page == PAGE_PERSONALIZE) {
      if (nexus.personalizeIndex == 0) {
        FacePresetId nextP = static_cast<FacePresetId>((nexus.activePreset + 1) % PRESET_COUNT);
        personality.setPresetId(nexus, nextP, PersonalityManager::presetDefaultExpression(nextP));
        storage.saveSession(nexus);
      } else {
        PersonalityId nextM = static_cast<PersonalityId>((nexus.personality + 1) % PERSONALITY_COUNT);
        personality.setPersonalityId(nexus, nextM);
        storage.saveSession(nexus);
      }
    } else if (nexus.page == PAGE_LIVE_FEEDS) {
      nexus.feedIndex = (nexus.feedIndex + 1) % 2;
    } else if (nexus.page == PAGE_SETTINGS) {
      if (nexus.settingsSub == SET_ROOT) {
        nexus.settingsIndex = (nexus.settingsIndex + 1) % SETTINGS_COUNT;
      } else if (nexus.settingsSub == SET_DISPLAY) {
        nexus.settings.brightness = (nexus.settings.brightness >= 100) ? 20 : (nexus.settings.brightness + 20);
        displayManager.applyHardwareSettings(nexus.settings);
        storage.saveSettings(nexus.settings);
      } else if (nexus.settingsSub == SET_TOUCH) {
        nexus.settings.tapSensitivity = (nexus.settings.tapSensitivity + 1) % 3;
        storage.saveSettings(nexus.settings);
      }
    } else {
      nexus.page = PAGE_FACE;
    }
  } else if (gesture == GESTURE_DOUBLE) {
    if (nexus.page == PAGE_PERSONALIZE) {
      nexus.personalizeIndex = (nexus.personalizeIndex + 1) % 2;
    } else if (nexus.page == PAGE_SETTINGS && nexus.settingsSub == SET_DISPLAY) {
      nexus.settings.nightMode = !nexus.settings.nightMode;
      displayManager.applyHardwareSettings(nexus.settings);
      storage.saveSettings(nexus.settings);
    } else if (nexus.page == PAGE_TIMER) {
      timers.pauseResume();
    } else if (nexus.page == PAGE_FACE) {
      nexus.topPanel = PANEL_STATUS;
    }
  } else if (gesture == GESTURE_LONG) {
    if (nexus.page == PAGE_FACE) {
      nexus.page = PAGE_MENU;
    } else if (nexus.page == PAGE_MENU) {
      switch (nexus.menuIndex) {
        case 0: nexus.page = PAGE_FACE; break;
        case 1: nexus.page = PAGE_PERSONALIZE; break;
        case 2: nexus.page = PAGE_LIVE_FEEDS; break;
        case 3: nexus.page = PAGE_SETTINGS; nexus.settingsSub = SET_ROOT; break;
        case 4: nexus.page = PAGE_TIMER; break;
        case 5: nexus.page = PAGE_CONNECTIVITY; break;
      }
    } else if (nexus.page == PAGE_SETTINGS) {
      if (nexus.settingsSub == SET_ROOT) {
        nexus.settingsSub = static_cast<SettingsSubPage>(nexus.settingsIndex + 1);
      } else {
        nexus.settingsSub = SET_ROOT;
      }
    } else if (nexus.page == PAGE_TIMER) {
      if (timers.idle()) timers.startPomodoro();
      else timers.pauseResume();
    } else {
      nexus.page = PAGE_MENU;
    }
  } else if (gesture == GESTURE_VERY_LONG) {
    nexus.page = PAGE_FACE;
    nexus.settingsSub = SET_ROOT;
  }
}

void onCommand(const String& command) {
  String raw = command;
  raw.trim();
  if (raw.isEmpty()) return;

  String upper = raw;
  upper.toUpperCase();

  if (upper.startsWith("GESTURE ")) {
    String mode = upper.substring(8);
    if (mode == "BASIC") gestureMapper.profile = GestureMapper::Basic;
    else if (mode == "ADVANCED") gestureMapper.profile = GestureMapper::Advanced;
    else if (mode == "ACCESSIBLE") gestureMapper.profile = GestureMapper::Accessible;
    else if (mode == "CUSTOM") gestureMapper.profile = GestureMapper::Custom;
    else if (mode == "OFF") { gestureMapper.profile = GestureMapper::Off; displayIdle = false; displayManager.setAwake(true); }
    else Serial.println("Use GESTURE BASIC, ADVANCED, ACCESSIBLE, CUSTOM or OFF");
  } else if (upper.startsWith("BIND ")) {
    unsigned page, event, action;
    char extra;
    if (sscanf(upper.c_str() + 5, "%u %u %u %c", &page, &event, &action, &extra) != 3 ||
        !gestureMapper.bind(page, event, action)) Serial.println("Invalid BIND page event action");
    else Serial.println("Binding saved for this session");
  } else if (upper.startsWith("MSG:")) {
    displayManager.triggerInstantMessage(nexus, raw.substring(4));
  } else if (upper == "HOME") {
    nexus.page = PAGE_FACE;
  } else if (upper == "MENU") {
    nexus.page = PAGE_MENU;
  } else if (upper == "POMODORO") {
    timers.startPomodoro();
  } else if (upper == "PAUSE") {
    timers.pauseResume();
  } else if (upper == "STOP") {
    timers.stop();
  } else if (upper.startsWith("PRESET ")) {
    personality.setPreset(nexus, upper.substring(7));
    storage.saveSession(nexus);
  } else if (upper.startsWith("EXPR ")) {
    personality.setByName(nexus, upper.substring(5));
    storage.saveSession(nexus);
  } else if (upper.startsWith("PERSON ")) {
    personality.setPersonality(nexus, upper.substring(7));
    storage.saveSession(nexus);
  } else {
    // Any plain text over Serial/BT is displayed as an instant notification
    displayManager.triggerInstantMessage(nexus, raw);
  }
  nexus.dirty = true;
}