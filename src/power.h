#ifndef FIELDKIT_POWER_H
#define FIELDKIT_POWER_H

// Adaptive deep-sleep for battery-powered field nodes.
//
// Pattern: every header splits into a PURE part (plain C++, unit-testable on
// your dev machine with `pio test -e native`) and a HARDWARE part compiled
// only for the target. The pure part holds every decision worth testing.

// ── PURE part (native-testable) ────────────────────────────
#include <stdint.h>
#ifdef UNIT_TEST
  #ifndef VBAT_DIVIDER
    #define VBAT_DIVIDER    2.0f
    #define VBAT_CRIT_V     3.3f
    #define VBAT_SLEEP_MULT 4
  #endif
#else
  #include "fieldkit_config.h"
#endif

inline float vbatFromMilliVolts(int mv) { return mv * VBAT_DIVIDER / 1000.0f; }

// vbat <= 0.1 V = invalid reading (divider not connected): treat as normal,
// otherwise a missing wire would silently put the node in low-power cadence.
inline bool vbatCritical(float vbat) { return vbat > 0.1f && vbat < VBAT_CRIT_V; }

// Normal cadence, or ×N when the battery is critical. The node keeps
// reporting on low battery — just less often — instead of dying silently.
inline uint32_t sleepSecondsFor(float vbat, int wakeH) {
  uint32_t s = (uint32_t)wakeH * 3600UL;
  return vbatCritical(vbat) ? s * VBAT_SLEEP_MULT : s;
}

// Reported in the payload so the backend can tell scheduled wakes from
// low-battery backoff without inferring it from voltage thresholds.
inline const char* wakeReasonFor(float vbat) {
  return vbatCritical(vbat) ? "low_battery" : "timer";
}

// ── HARDWARE part (target only) ────────────────────────────
#ifndef UNIT_TEST
#include <Arduino.h>
#include <driver/gpio.h>

inline void powerSetup() {
  pinMode(PIN_SENSOR_PWR, OUTPUT);
  digitalWrite(PIN_SENSOR_PWR, LOW);   // sensor rail off until needed
}

// Power the sensor rail only while measuring — on a 6 h cadence the sensors
// are energized for seconds per day.
inline void powerRailOn() {
  digitalWrite(PIN_SENSOR_PWR, HIGH);
  delay(5);   // let the rail settle before the first sensor transaction
}

inline void powerRailOff() { digitalWrite(PIN_SENSOR_PWR, LOW); }

// Average of 16 calibrated ADC reads of the divider midpoint.
inline float readVbat() {
  long acc = 0;
  for (int i = 0; i < 16; i++) acc += analogReadMilliVolts(PIN_VBAT_ADC);
  return vbatFromMilliVolts((int)(acc / 16));
}

// Timer deep-sleep. Hold the power pins during sleep so they don't float —
// a floating FET gate can leave the sensor rail half-on for the whole night.
inline void powerDeepSleep(uint32_t seconds) {
  powerRailOff();
  gpio_hold_en((gpio_num_t)PIN_SENSOR_PWR);
  gpio_deep_sleep_hold_en();
  Serial.printf("[power] sleeping %lu s\n", (unsigned long)seconds);
  Serial.flush();
  esp_sleep_enable_timer_wakeup((uint64_t)seconds * 1000000ULL);
  esp_deep_sleep_start();
}
#endif  // !UNIT_TEST

#endif
