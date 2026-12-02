#pragma once
#include <Arduino.h>
#include <WiFi.h>

class ConnectivityManager {
public:
  void begin(const String& ssid, const String& password);
  void update();
  bool connected() const;
  bool setupAPActive() const;
  String ipAddress() const;
  int8_t rssi() const;
  void saveCredentials(const String& ssid, const String& password);

private:
  String ssid_, password_;
  bool apActive_ = false;
  uint32_t lastRetry_ = 0;
  void startSetupAP();
};
