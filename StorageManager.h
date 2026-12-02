#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "NexusState.h"

class StorageManager {
public:
  void begin();
  String loadSSID();
  String loadPassword();
  void saveWiFi(const String& ssid, const String& password);

  void loadSession(NexusState& state);
  void saveSession(const NexusState& state);
  void saveSettings(const NexusSettings& settings);
  void resetFactory(NexusState& state);

private:
  bool ready_ = false;
  Preferences prefs_;
};
