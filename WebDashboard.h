#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "ConnectivityManager.h"

class WebDashboard {
public:
  void begin(ConnectivityManager& connectivity);
  void update();

private:
  WebServer server_{80};
  ConnectivityManager* connectivity_ = nullptr;
};
