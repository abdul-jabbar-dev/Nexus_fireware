#include "TimerManager.h"

void TimerManager::begin() {}

uint32_t TimerManager::elapsedSeconds() const {
  uint32_t ms = accumulated_ + (running_ ? (millis() - startedAt_) : 0);
  return ms / 1000;
}

uint32_t TimerManager::remainingSeconds() const {
  uint32_t e = elapsedSeconds();
  return (e >= length_) ? 0 : (length_ - e);
}

void TimerManager::startPomodoro() {
  mode_ = MODE_POMODORO;
  work_ = true;
  length_ = 25 * 60;
  accumulated_ = 0;
  startedAt_ = millis();
  running_ = true;
}

void TimerManager::startCountdown(uint32_t seconds) {
  mode_ = MODE_COUNTDOWN;
  length_ = seconds;
  accumulated_ = 0;
  startedAt_ = millis();
  running_ = true;
}

void TimerManager::pauseResume() {
  if (running_) {
    accumulated_ += millis() - startedAt_;
    running_ = false;
  } else if (mode_ != MODE_IDLE) {
    startedAt_ = millis();
    running_ = true;
  }
}

void TimerManager::stop() {
  mode_ = MODE_IDLE;
  running_ = false;
  accumulated_ = 0;
  length_ = 0;
}

bool TimerManager::idle() const { return mode_ == MODE_IDLE; }

bool TimerManager::update() {
  if (!running_) return false;
  if (remainingSeconds() == 0) {
    if (mode_ == MODE_POMODORO) {
      work_ = !work_;
      length_ = work_ ? (25 * 60) : (5 * 60);
      accumulated_ = 0;
      startedAt_ = millis();
      running_ = true;
    } else {
      stop();
    }
    return true;
  }
  return false;
}

String TimerManager::displayText() const {
  uint32_t s = (mode_ == MODE_POMODORO || mode_ == MODE_COUNTDOWN) ? remainingSeconds() : elapsedSeconds();
  char b[8];
  snprintf(b, sizeof(b), "%02lu:%02lu", (unsigned long)((s / 60) % 100), (unsigned long)(s % 60));
  return String(b);
}
