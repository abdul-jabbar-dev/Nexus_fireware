#pragma once
#include <Arduino.h>
#include "NexusState.h"

class FeedManager {
public:
  void begin();
  void update(NexusState& state, uint32_t now);
  void forceRefresh(NexusState& state);

private:
  uint32_t lastWeatherAt_ = 0;
  uint32_t lastFeedsAt_ = 0;
  uint8_t step_ = 0;

  void fetchWeather(NexusState& state);
  void fetchAQI(NexusState& state);
  void fetchCrypto(NexusState& state);
  void fetchNewsOrQuote(NexusState& state);
};
