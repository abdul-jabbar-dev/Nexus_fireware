#pragma once
#include <Arduino.h>
#include "NexusState.h"

class TimeManager {
public:
  void begin();
  void update(NexusState& state, uint32_t now);
  bool isSynced() const { return synced_; }

private:
  bool synced_ = false;
  uint32_t lastCheck_ = 0;
};
