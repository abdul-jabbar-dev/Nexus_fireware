#include "BluetoothManager.h"
#include "NexusConfig.h"

bool BluetoothManager::begin(BluetoothCommandCallback cb) {
  callback_ = cb;
#if defined(CONFIG_BT_ENABLED) && defined(CONFIG_BLUEDROID_ENABLED)
  ready_ = serial_.begin(NEXUS_BT_NAME);
#else
  ready_ = false;
#endif
  return ready_;
}

void BluetoothManager::update() {
  if (!ready_) return;
  const bool client = serial_.hasClient();
  if (client != hadClient_) {
    line_.clear();
    overflow_ = false;
    hadClient_ = client;
  }
  if (!client) return;

  for (int i = 0; i < 64 && serial_.available(); ++i) {
    const int c = serial_.read();
    if (c == '\r' || c == '\n') {
      if (overflow_) {
        serial_.println("ERR: max 120 chars");
      } else if (line_.length() > 0 && callback_) {
        callback_(line_);
        serial_.println("OK");
      }
      line_.clear();
      overflow_ = false;
    } else if (c >= 32 && c <= 126 && !overflow_) {
      if (line_.length() < 120) line_ += char(c);
      else overflow_ = true;
    }
  }
}

bool BluetoothManager::ready() const { return ready_; }
bool BluetoothManager::connected() { return ready_ && serial_.hasClient(); }
