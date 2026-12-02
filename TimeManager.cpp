#include "TimeManager.h"
#include "NexusConfig.h"
#include <time.h>

static const char* const kMonths[] = {
  "JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"
};

void TimeManager::begin() {
  // Bangladesh Standard Time (UTC+6)
  configTime(6 * 3600, 0, "pool.ntp.org", "time.google.com");
}

void TimeManager::update(NexusState& state, uint32_t now) {
  if (now - lastCheck_ < 500) return;
  lastCheck_ = now;

  struct tm t;
  if (!getLocalTime(&t, 5)) {
    synced_ = false;
    return;
  }
  synced_ = true;

  char clk[8];
  snprintf(clk, sizeof(clk), "%02d:%02d", t.tm_hour, t.tm_min);
  String newClock(clk);
  if (newClock != state.clockText) {
    state.clockText = newClock;
    state.dirty = true;
  }

  char secBuf[4];
  snprintf(secBuf, sizeof(secBuf), "%02d", t.tm_sec);
  String newSec(secBuf);
  if (newSec != state.secondsText) {
    state.secondsText = newSec;
    if (state.activePreset == PRESET_TIME) state.dirty = true;
  }

  char dt[12];
  snprintf(dt, sizeof(dt), "%s %02d", kMonths[t.tm_mon % 12], t.tm_mday);
  String newDate(dt);
  if (newDate != state.dateText) {
    state.dateText = newDate;
    state.dirty = true;
  }

  // Hourly Big Time trigger: at minute 00 (e.g. 10:00, 13:00, 15:00)
  if (t.tm_min == 0 && state.lastHourlyTriggeredHour != t.tm_hour) {
    state.lastHourlyTriggeredHour = t.tm_hour;
    state.hourlyBigActive = true;
    state.hourlyBigStartedAt = now;
    state.dirty = true;
  }
}
