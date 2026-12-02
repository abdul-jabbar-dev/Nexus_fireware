#include "ConnectivityManager.h"
#include "NexusConfig.h"
#include "StorageManager.h"

void ConnectivityManager::startSetupAP() {
  WiFi.mode(WIFI_AP_STA);
  apActive_ = WiFi.softAP(NEXUS_SETUP_SSID);
  if (apActive_) {
    Serial.printf("NEXUS: Setup AP '%s' -> http://%s\n", NEXUS_SETUP_SSID, WiFi.softAPIP().toString().c_str());
  }
}

void ConnectivityManager::begin(const String& ssid, const String& password) {
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  lastRetry_ = millis();
  ssid_ = ssid;
  password_ = password;
  startSetupAP();
  if (ssid_.length() > 0) {
    WiFi.begin(ssid_.c_str(), password_.c_str());
  }
}

void ConnectivityManager::update() {
  if (connected() && apActive_) {
    WiFi.softAPdisconnect(true);
    apActive_ = false;
  }
  if (!connected() && (millis() - lastRetry_ > NEXUS_WIFI_RETRY_MS)) {
    if (!apActive_) startSetupAP();
    lastRetry_ = millis();
    if (!ssid_.isEmpty() && WiFi.softAPgetStationNum() == 0) {
      WiFi.disconnect();
      WiFi.begin(ssid_.c_str(), password_.c_str());
    }
  }
}

bool ConnectivityManager::connected() const { return WiFi.status() == WL_CONNECTED; }
bool ConnectivityManager::setupAPActive() const { return apActive_; }

int8_t ConnectivityManager::rssi() const {
  return connected() ? WiFi.RSSI() : -100;
}

String ConnectivityManager::ipAddress() const {
  if (connected()) return WiFi.localIP().toString();
  if (apActive_) return WiFi.softAPIP().toString();
  return "0.0.0.0";
}

void ConnectivityManager::saveCredentials(const String& ssid, const String& password) {
  ssid_ = ssid;
  password_ = password;
  StorageManager store;
  store.begin();
  store.saveWiFi(ssid, password);
  lastRetry_ = millis();
  WiFi.disconnect();
  WiFi.begin(ssid_.c_str(), password_.c_str());
}
