#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

enum TouchGesture : uint8_t {
  GESTURE_SINGLE = 0, GESTURE_DOUBLE, GESTURE_LONG, GESTURE_VERY_LONG, // remote IDs preserved
  GESTURE_B_SHORT, GESTURE_B_DOUBLE, GESTURE_B_LONG,
  GESTURE_AB, GESTURE_BA, GESTURE_BOTH, GESTURE_BOTH_LONG, GESTURE_B_VERY_LONG, GESTURE_COUNT
};
using GestureCallback = void (*)(TouchGesture);

class TouchManager {
public:
  void begin(GestureCallback callback);
  void update(uint8_t sensitivity = 1, uint8_t profile = 1);
private:
  struct Pad { bool raw = false, down = false; uint32_t changed = 0; } pads_[2];
  enum State { ARM, IDLE, PRESS, WAIT, SECOND, CHORD, LOCK } state_ = ARM;
  int active_ = 0, first_ = 0;
  uint32_t since_ = 0, started_ = 0;
  std::atomic<uint8_t> sensitivity_{1};
  std::atomic<uint8_t> profile_{1};
  QueueHandle_t events_ = nullptr;
  GestureCallback callback_ = nullptr;
  void sample(uint32_t now);
  void emit(TouchGesture gesture);
  void single(int pad);
};
