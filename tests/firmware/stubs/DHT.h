#pragma once
#include "Arduino.h"
#define DHT22 22
extern float g_dht_t, g_dht_h; extern int g_dht_reads;
struct DHT {
  DHT(int, int) {}
  void begin() {}
  float readTemperature(bool = false, bool = false) { g_dht_reads++; return g_dht_t; }
  float readHumidity(bool = false) { return g_dht_h; }
};
