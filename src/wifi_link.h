#ifndef FIELDKIT_WIFI_LINK_H
#define FIELDKIT_WIFI_LINK_H

// AP_STA done in the right ORDER.
//
// The bug this file exists for: in AP_STA mode the ESP32 has ONE radio. If
// you start the SoftAP first, it comes up on channel 1; when the STA then
// joins a router on, say, channel 11, the radio time-slices between both
// channels and the STA link degrades catastrophically. Measured on a bench
// unit: >85% packet loss with RSSI -34 dBm — a "perfect signal" that couldn't
// hold an HTTP request. Nothing in the logs says "channel conflict"; you just
// see timeouts and blame the router.
//
// Fix: connect the STA FIRST, then start the SoftAP on WiFi.channel() so both
// share the channel. If the STA fails (offline mode), channel 1 is fine —
// there's no STA link left to protect. Bench result: 87% → 16% packet loss.
#include <WiFi.h>
#include <time.h>
#include "fieldkit_config.h"
#include "config_store.h"

inline bool g_apUp = false;

// Has the clock been set by NTP? (epoch above the 2025-01-01 sanity floor)
inline bool timeValid() { return time(nullptr) > TIME_VALID_EPOCH; }

// STA first. Blocking with timeout — on a deep-sleep node there is nothing
// useful to do until the link is up or declared dead.
inline bool staConnectBlocking(uint32_t timeoutMs) {
  if (!cfgValid()) return false;
  WiFi.mode(g_apUp ? WIFI_AP_STA : WIFI_STA);
  WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < timeoutMs) delay(100);
  bool ok = (WiFi.status() == WL_CONNECTED);
  Serial.printf("[wifi] STA \"%s\": %s\n", cfg.ssid.c_str(),
                ok ? WiFi.localIP().toString().c_str() : "timeout");
  return ok;
}

// SoftAP for local config/diagnostics UI. Call AFTER the STA attempt and pass
// WiFi.channel() when connected, or 1 when offline.
inline void startSoftAP(const char* ssid, int channel) {
  WiFi.mode(WIFI_AP_STA);
  IPAddress ip(AP_IP_0, AP_IP_1, AP_IP_2, AP_IP_3);
  IPAddress mask(255, 255, 255, 0);
  WiFi.softAPConfig(ip, ip, mask);
  const char* pass = strlen(AP_PASSWORD) >= 8 ? AP_PASSWORD : nullptr;
  if (WiFi.softAP(ssid, pass, channel)) {
    g_apUp = true;
    Serial.printf("[wifi] AP \"%s\" at %s (channel %d)\n",
                  ssid, WiFi.softAPIP().toString().c_str(), channel);
  } else {
    Serial.println("[wifi] SoftAP failed to start");
  }
}

// Convenience: STA first, then AP on the inherited (or fallback) channel.
inline bool linkUp(const char* apSsid) {
  bool sta = staConnectBlocking(STA_TIMEOUT_MS);
  startSoftAP(apSsid, sta ? WiFi.channel() : 1);
  return sta;
}

// NTP with a bounded wait; if it doesn't arrive the payload ships with ts=0
// and the backend stamps arrival time instead. Never block sleep on NTP.
inline bool ntpSync(uint32_t waitMs) {
  if (timeValid()) return true;
  configTime(0, 0, "pool.ntp.org");   // UTC epoch; the backend localizes
  uint32_t t0 = millis();
  while (!timeValid() && millis() - t0 < waitMs) delay(100);
  return timeValid();
}

// Radio off before sleep. g_apUp is intentionally NOT reset: in config mode
// the AP must survive consecutive rounds, and every code path ends in
// deep-sleep (full reset) anyway.
inline void wifiOff() {
  WiFi.disconnect(true);
  if (!g_apUp) WiFi.mode(WIFI_OFF);
}

#endif
