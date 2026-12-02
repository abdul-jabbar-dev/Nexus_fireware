#pragma once
#include <Arduino.h>
#include "BluetoothSerial.h"

typedef void (*BluetoothCommandCallback)(const String&);

class BluetoothManager {
public:
  bool begin(BluetoothCommandCallback callback);
  void update();
  bool ready() const;
  bool connected();

private:
  BluetoothSerial serial_;
  BluetoothCommandCallback callback_ = nullptr;
  bool ready_ = false;
  String line_;
  bool overflow_ = false;
  bool hadClient_ = false;
};
