#include "FeedManager.h"
#include "NexusConfig.h"

// ArduinoDroid builds sometimes omit the ESP32 HTTPClient / TLS implementation
// from the final link, producing undefined-reference errors. Keep the HTTPS
// provider available for compatible ESP32 Arduino core builds, but default it
// OFF so the sketch links cleanly in ArduinoDroid.
#ifndef NEXUS_ENABLE_HTTPS_FEEDS
#define NEXUS_ENABLE_HTTPS_FEEDS 0
#endif

#if NEXUS_ENABLE_HTTPS_FEEDS
  #include <WiFi.h>
  #include <HTTPClient.h>
  #include <WiFiClientSecure.h>
  #include <ArduinoJson.h>
#endif

void FeedManager::begin() {
  lastWeatherAt_ = 0;
  lastFeedsAt_ = 0;
}

void FeedManager::forceRefresh(NexusState& state) {
  if (!state.wifiConnected) return;
#if NEXUS_ENABLE_HTTPS_FEEDS
  fetchWeather(state);
  fetchAQI(state);
  fetchCrypto(state);
  fetchNewsOrQuote(state);
#else
  state.weatherCond = "FEEDS OFF";
  state.weatherTemp = "--C";
  state.aqiValue = "AQI --";
  state.btcPrice = "BTC --";
#endif
  state.dirty = true;
}

void FeedManager::update(NexusState& state, uint32_t now) {
#if NEXUS_ENABLE_HTTPS_FEEDS
  if (!state.wifiConnected) return;
  if (lastWeatherAt_ == 0 || (now - lastWeatherAt_ >= NEXUS_WEATHER_UPDATE_MS)) {
    lastWeatherAt_ = now;
    fetchWeather(state);
  }
  if (lastFeedsAt_ == 0 || (now - lastFeedsAt_ >= NEXUS_FEEDS_UPDATE_MS)) {
    lastFeedsAt_ = now;
    if (step_ == 0) fetchAQI(state);
    else if (step_ == 1) fetchCrypto(state);
    else fetchNewsOrQuote(state);
    step_ = (step_ + 1) % 3;
  }
#else
  (void)state;
  (void)now;
#endif
}

#if NEXUS_ENABLE_HTTPS_FEEDS
void FeedManager::fetchWeather(NexusState& state) {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(3500);

  char url[160];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&current=temperature_2m,weather_code",
           state.settings.latitude, state.settings.longitude);

  if (http.begin(client, url)) {
    int code = http.GET();
    if (code == 200) {
      JsonDocument doc;
      if (!deserializeJson(doc, http.getStream())) {
        float temp = doc["current"]["temperature_2m"] | 0.0f;
        int wcode = doc["current"]["weather_code"] | 0;
        char buf[12];
        snprintf(buf, sizeof(buf), "%dC", (int)roundf(temp));
        state.weatherTemp = String(buf);
        state.weatherCode = (uint8_t)wcode;
        if (wcode == 0) state.weatherCond = "CLEAR";
        else if (wcode <= 3) state.weatherCond = "CLOUD";
        else if (wcode >= 51 && wcode <= 82) state.weatherCond = "RAIN";
        else state.weatherCond = "MIST";
        state.dirty = true;
      }
    }
    http.end();
  }
}

void FeedManager::fetchAQI(NexusState& state) {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(3500);

  char url[160];
  snprintf(url, sizeof(url),
           "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=%.4f&longitude=%.4f&current=us_aqi",
           state.settings.latitude, state.settings.longitude);

  if (http.begin(client, url)) {
    int code = http.GET();
    if (code == 200) {
      JsonDocument doc;
      if (!deserializeJson(doc, http.getStream())) {
        int aqi = doc["current"]["us_aqi"] | -1;
        if (aqi >= 0) {
          state.aqiValue = "AQI " + String(aqi);
          state.dirty = true;
        }
      }
    }
    http.end();
  }
}

void FeedManager::fetchCrypto(NexusState& state) {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(3500);

  if (http.begin(client, "https://api.coinbase.com/v2/prices/BTC-USD/spot")) {
    int code = http.GET();
    if (code == 200) {
      JsonDocument doc;
      if (!deserializeJson(doc, http.getStream())) {
        const char* amt = doc["data"]["amount"] | "";
        if (strlen(amt) > 0) {
          float val = atof(amt);
          char buf[16];
          snprintf(buf, sizeof(buf), "BTC $%.1fK", val / 1000.0f);
          state.btcPrice = String(buf);
          state.dirty = true;
        }
      }
    }
    http.end();
  }
}

void FeedManager::fetchNewsOrQuote(NexusState& state) {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(3500);

  // Lightweight HackerNews top story ID -> title
  if (http.begin(client, "https://hacker-news.firebaseio.com/v0/topstories.json?limitToFirst=1&orderBy=%22$key%22")) {
    int code = http.GET();
    long topId = 0;
    if (code == 200) {
      JsonDocument doc;
      if (!deserializeJson(doc, http.getStream())) {
        topId = doc[0] | 0L;
      }
    }
    http.end();

    if (topId > 0) {
      char itemUrl[96];
      snprintf(itemUrl, sizeof(itemUrl), "https://hacker-news.firebaseio.com/v0/item/%ld.json", topId);
      if (http.begin(client, itemUrl)) {
        if (http.GET() == 200) {
          JsonDocument itemDoc;
          if (!deserializeJson(itemDoc, http.getStream())) {
            const char* title = itemDoc["title"] | "";
            if (strlen(title) > 0) {
              String t(title);
              t.toUpperCase();
              if (t.length() > 64) t = t.substring(0, 64);
              state.newsHeadline = t;
              state.dirty = true;
            }
          }
        }
        http.end();
      }
    }
  }
}

#endif // NEXUS_ENABLE_HTTPS_FEEDS
