#include "TouchManager.h"
#include "NexusConfig.h"

void TouchManager::begin(GestureCallback callback) {
  callback_ = callback;
  pinMode(NEXUS_TOUCH_PIN, INPUT_PULLDOWN);
  pinMode(NEXUS_TOUCH_B_PIN, INPUT_PULLDOWN);
  started_ = millis();
  events_ = xQueueCreate(12, sizeof(TouchGesture));
  if (!events_) { Serial.println("Touch queue unavailable"); return; }
  if (xTaskCreate([](void* arg) {
    auto* self = static_cast<TouchManager*>(arg);
    for (;;) {
      self->sample(millis());
      vTaskDelay(pdMS_TO_TICKS(5) + 1);
    }
  }, "touch", 3072, this, 2, nullptr) != pdPASS) {
    vQueueDelete(events_);
    events_ = nullptr;
    Serial.println("Touch task unavailable");
  }
}

void TouchManager::update(uint8_t sensitivity, uint8_t profile) {
  sensitivity_.store(sensitivity);
  profile_.store(profile);
  TouchGesture event;
  // Dispatch application actions on the main loop, never on the sampling task.
  for (int i = 0; events_ && i < 4 && xQueueReceive(events_, &event, 0); ++i)
    if (callback_) callback_(event);
}

void TouchManager::emit(TouchGesture gesture) {
  xQueueSend(events_, &gesture, 0); // Drop newest if the application falls behind.
}
void TouchManager::single(int pad) { emit(pad ? GESTURE_B_SHORT : GESTURE_SINGLE); }

void TouchManager::sample(uint32_t now) {
  const auto profile = profile_.load();
  const bool pairs = profile == 1 || profile == 3;
  const uint32_t hold = NEXUS_LONG_PRESS_MS + (profile == 2 ? 400 : 0);
  const uint32_t veryLong = NEXUS_VERY_LONG_PRESS_MS + (profile == 2 ? 600 : 0);
  const uint8_t sensitivity = sensitivity_.load();
  const uint32_t debounce = sensitivity == 2 ? 20 : sensitivity == 0 ? 55 : NEXUS_TOUCH_DEBOUNCE_MS;
  const uint8_t pins[] = {NEXUS_TOUCH_PIN, NEXUS_TOUCH_B_PIN};
  for (int i = 0; i < 2; ++i) {
    auto& p = pads_[i];
    bool raw = digitalRead(pins[i]) == HIGH;
    if (raw != p.raw) { p.raw = raw; p.changed = now; }
    if (now - p.changed >= debounce) p.down = p.raw;
  }
  const bool a = pads_[0].down, b = pads_[1].down;
  const bool any = a || b, both = a && b;
  const uint32_t elapsed = now - since_;
  switch (state_) {
    case ARM:
      if (now - started_ >= NEXUS_TOUCH_STARTUP_MS && !any && !pads_[0].raw && !pads_[1].raw)
        state_ = IDLE;
      break;
    case IDLE:
      if (any) { active_ = a ? 0 : 1; since_ = now; state_ = both ? CHORD : PRESS; }
      break;
    case WAIT:
      if (elapsed > NEXUS_DOUBLE_TAP_MS) {
        single(first_); state_ = IDLE;
      } else if (any) {
        active_ = a ? 0 : 1; since_ = now;
        state_ = both ? CHORD : SECOND;
      }
      break;
    case PRESS:
    case SECOND:
      if (both) {
        state_ = elapsed <= NEXUS_CHORD_WINDOW_MS ? CHORD : LOCK;
        since_ = now;
      } else if (!pads_[active_].down) {
        if (any) { state_ = LOCK; break; } // Ambiguous edge crossover.
        if (elapsed >= veryLong) {
          emit(active_ ? GESTURE_B_VERY_LONG : GESTURE_VERY_LONG); state_ = IDLE;
        } else if (elapsed >= hold) {
          emit(active_ ? GESTURE_B_LONG : GESTURE_LONG); state_ = IDLE;
        } else if (elapsed < NEXUS_MIN_TAP_MS) {
          if (state_ == SECOND) single(first_);
          state_ = IDLE;
        } else if (state_ == SECOND) {
          emit(first_ == active_ ? (active_ ? GESTURE_B_DOUBLE : GESTURE_DOUBLE)
                                : (first_ ? GESTURE_BA : GESTURE_AB));
          state_ = IDLE;
        } else if (!pairs) {
          single(active_); state_ = IDLE;
        } else {
          first_ = active_; since_ = now; state_ = WAIT;
        }
      } else if (elapsed >= NEXUS_TOUCH_STUCK_MS) {
        state_ = LOCK;
      }
      break;
    case CHORD:
      if (!both) {
        if (elapsed >= NEXUS_MIN_TAP_MS) emit(GESTURE_BOTH);
        state_ = LOCK;
      } else if (elapsed >= NEXUS_CHORD_HOLD_MS) {
        emit(GESTURE_BOTH_LONG); state_ = LOCK;
      }
      break;
    case LOCK:
      if (!any) state_ = IDLE;
      break;
  }
}
