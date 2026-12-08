// Dublê com as MESMAS assinaturas usadas do PubSubClient 2.8 real
// (verificadas contra src/PubSubClient.h do repositório oficial).
#pragma once
#include "Arduino.h"
#include "WiFi.h"
#include <vector>
struct Pub { std::string topic, payload; bool retained; unsigned long t; };
struct ConnAttempt { unsigned long t; std::string id, user, pass, will, willMsg; int qos; bool retain; bool withUser; };
class PubSubClient {
 public:
  PubSubClient(WiFiClient&) {}
  bool connectOk = true, isUp = false;
  std::vector<Pub> pubs; std::vector<ConnAttempt> conns;
  std::string host; uint16_t port = 0; uint16_t keepalive = 0, sockTimeout = 0, bufsize = 0;
  PubSubClient& setServer(const char* d, uint16_t p) { host = d; port = p; return *this; }
  PubSubClient& setKeepAlive(uint16_t k) { keepalive = k; return *this; }
  PubSubClient& setSocketTimeout(uint16_t t) { sockTimeout = t; return *this; }
  bool setBufferSize(uint16_t s) { bufsize = s; return true; }
  bool connect(const char* id, const char* user, const char* pass, const char* wt, uint8_t q, bool r, const char* wm) {
    conns.push_back({g_now_ms, id, user, pass, wt, wm, q, r, true}); isUp = connectOk; return connectOk; }
  bool connect(const char* id, const char* wt, uint8_t q, bool r, const char* wm) {
    conns.push_back({g_now_ms, id, "", "", wt, wm, q, r, false}); isUp = connectOk; return connectOk; }
  bool publish(const char* t, const char* p) { return publish(t, p, false); }
  bool publish(const char* t, const char* p, bool retained) {
    if (!isUp) return false;
    pubs.push_back({t, p, retained, g_now_ms});
    return true; }
  bool connected() { return isUp; }
  int state() { return -2; }
  bool loop() { return isUp; }
};
