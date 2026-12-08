// Stub mínimo do Arduino para testar o sketch no PC (NÃO é o core real).
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <string>

#define HIGH 1
#define LOW 0
#define INPUT 0
#define INPUT_PULLUP 2
typedef bool boolean;

// ---- relógio e pinos simulados (controlados pelos testes) ----
extern unsigned long g_now_ms;
extern int g_pin[64];
extern int g_analog;
inline unsigned long millis() { return g_now_ms; }
inline void delay(unsigned long ms) { g_now_ms += ms; }
inline void pinMode(int, int) {}
inline int digitalRead(int p) { return g_pin[p]; }
inline int analogRead(int) { return g_analog; }
inline void analogReadResolution(int) {}
inline long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
inline long random(long m) { return rand() % m; }
using std::min; using std::max; using std::isnan;

struct SerialStub {
  std::string buf;
  void begin(int) {}
  void print(const char* s) { buf += s; fputs(s, stdout); }
  void print(int v) { char t[24]; snprintf(t, sizeof t, "%d", v); print(t); }
  void print(unsigned long v) { char t[24]; snprintf(t, sizeof t, "%lu", v); print(t); }
  void println(const char* s) { print(s); print("\n"); }
  void println(int v) { print(v); print("\n"); }
};
extern SerialStub Serial;
