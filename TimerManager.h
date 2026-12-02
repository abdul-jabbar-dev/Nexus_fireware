#pragma once
#include <Arduino.h>

class TimerManager {
public:
  void begin();
  bool update();
  void startPomodoro();
  void startCountdown(uint32_t seconds);
  void pauseResume();
  void stop();
  bool idle() const;
  bool isRunning() const { return running_; }
  String displayText() const;

private:
  enum Mode : uint8_t { MODE_IDLE, MODE_POMODORO, MODE_COUNTDOWN };
  Mode mode_ = MODE_IDLE;
  bool running_ = false;
  bool work_ = true;
  uint32_t length_ = 0;
  uint32_t startedAt_ = 0;
  uint32_t accumulated_ = 0;
  uint32_t elapsedSeconds() const;
  uint32_t remainingSeconds() const;
};
