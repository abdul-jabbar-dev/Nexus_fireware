#include "NexusConfig.h"
#include "StorageManager.h"

void StorageManager::begin() {
  ready_ = prefs_.begin("nexus_v2", false);
  if (!ready_) Serial.println("NEXUS: NVS storage failed");
}

String StorageManager::loadSSID() { return ready_ ? prefs_.getString("ssid", "") : String(); }
String StorageManager::loadPassword() { return ready_ ? prefs_.getString("pass", "") : String(); }

void StorageManager::saveWiFi(const String& ssid, const String& password) {
  if (!ready_) return;
  prefs_.putString("ssid", ssid);
  prefs_.putString("pass", password);
}

void StorageManager::loadSession(NexusState& s) {
  if (!ready_) return;
  uint8_t p = prefs_.getUChar("pers", PERSONALITY_CALM);
  s.personality = (p < PERSONALITY_COUNT) ? static_cast<PersonalityId>(p) : PERSONALITY_CALM;

  uint8_t pr = prefs_.getUChar("preset", PRESET_NORMAL);
  s.activePreset = (pr < PRESET_COUNT) ? static_cast<FacePresetId>(pr) : PRESET_NORMAL;

  uint8_t ex = prefs_.getUChar("defExpr", EXPR_CALM);
  s.defaultExpression = (ex < EXPRESSION_COUNT) ? static_cast<ExpressionId>(ex) : EXPR_CALM;
  s.expression = s.defaultExpression;

  uint8_t tp = prefs_.getUChar("topPanel", PANEL_STATUS);
  s.topPanel = (tp < TOP_PANEL_COUNT) ? static_cast<TopPanelId>(tp) : PANEL_STATUS;

  s.settings.brightness = prefs_.getUChar("bright", 80);
  s.settings.nightMode = prefs_.getBool("night", false);
  s.settings.autoPanelRotate = prefs_.getBool("autoRot", true);
  s.settings.panelRotateSec = prefs_.getUChar("rotSec", 8);
  s.settings.tapSensitivity = prefs_.getUChar("tapSens", 1);
  s.settings.reactionHigh = prefs_.getBool("reactHi", true);
  s.settings.latitude = prefs_.getFloat("lat", 23.8103f);
  s.settings.longitude = prefs_.getFloat("lon", 90.4125f);
}

void StorageManager::saveSession(const NexusState& s) {
  if (!ready_) return;
  prefs_.putUChar("pers", static_cast<uint8_t>(s.personality));
  prefs_.putUChar("preset", static_cast<uint8_t>(s.activePreset));
  prefs_.putUChar("defExpr", static_cast<uint8_t>(s.defaultExpression));
  prefs_.putUChar("topPanel", static_cast<uint8_t>(s.topPanel));
}

void StorageManager::saveSettings(const NexusSettings& cfg) {
  if (!ready_) return;
  prefs_.putUChar("bright", cfg.brightness);
  prefs_.putBool("night", cfg.nightMode);
  prefs_.putBool("autoRot", cfg.autoPanelRotate);
  prefs_.putUChar("rotSec", cfg.panelRotateSec);
  prefs_.putUChar("tapSens", cfg.tapSensitivity);
  prefs_.putBool("reactHi", cfg.reactionHigh);
  prefs_.putFloat("lat", cfg.latitude);
  prefs_.putFloat("lon", cfg.longitude);
}

void StorageManager::resetFactory(NexusState& s) {
  if (ready_) {
    String savedSsid = loadSSID();
    String savedPass = loadPassword();
    prefs_.clear();
    saveWiFi(savedSsid, savedPass);
  }
  s.personality = PERSONALITY_CALM;
  s.activePreset = PRESET_NORMAL;
  s.defaultExpression = EXPR_CALM;
  s.expression = EXPR_CALM;
  s.topPanel = PANEL_STATUS;
  s.settings = NexusSettings();
  saveSession(s);
  saveSettings(s.settings);
  s.dirty = true;
}
