#pragma once
#include "Arduino.h"
#define WL_CONNECTED 3
#define WL_DISCONNECTED 6
#define WIFI_STA 1
struct WiFiStub {
  bool up = false, connectOnBegin = true;
  int beginCalls = 0, disconnectCalls = 0;
  int status() { return up ? WL_CONNECTED : WL_DISCONNECTED; }
  void begin(const char*, const char*) { beginCalls++; if (connectOnBegin) up = true; }
  void disconnect() { disconnectCalls++; up = false; }
  void mode(int) {}
  void setAutoReconnect(bool) {}
  int RSSI() { return -61; }
  const char* localIP() { return "10.0.0.2"; }
};
extern WiFiStub WiFi;
struct WiFiClient {};
struct WiFiClientSecure : WiFiClient { void setCACert(const char*) {} };
inline void configTime(long, long, const char*) {}
