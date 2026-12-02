#pragma once
#include "TouchManager.h"
#include "NexusState.h"

// Main-loop only. Bindings are per screen; unmapped inputs have no effect.
enum class GestureAction : uint8_t {
  None, Forward, Back, Select, Shortcut, Home, Connectivity, Reverse,
  Expression, Playful, Dismiss, StopTimer, QuickSettings, Idle, PetRight, PetLeft, Count
};
class GestureMapper {
public:
  enum Profile : uint8_t { Basic, Advanced, Accessible, Custom, Off };
  Profile profile = Advanced;
  bool bind(unsigned page, unsigned gesture, unsigned action);
  GestureAction resolve(NexusPage page, TouchGesture gesture) const;
private:
  // Zero is no override; store action + 1 to permit explicitly unbinding.
  uint8_t bindings_[PAGE_CONNECTIVITY + 1][GESTURE_COUNT] = {};
};
