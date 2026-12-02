#pragma once
#include <Adafruit_GFX.h>
#include "NexusState.h"

// Main-loop only: no timers, heap allocation, or radio calls.
class PetReaction {
public:
  void touch(bool right, NexusPage page, PersonalityId mood, uint32_t now);
  bool active(NexusPage page, uint32_t now);
  void draw(Adafruit_GFX& oled, uint32_t now) const;
private:
  enum Face : uint8_t { Happy, Blush, Love, Purr, Play, Sleep, Surprise, Beg };
  uint32_t started_ = 0;
  NexusPage page_ = PAGE_FACE;
  uint8_t streak_ = 0;
  Face face_ = Happy;
  bool running_ = false, right_ = true;
};
