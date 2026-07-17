#ifndef FIELDKIT_CONFIG_STORE_H
#define FIELDKIT_CONFIG_STORE_H

// Device config persisted in NVS (Preferences). Survives deep-sleep, power
// loss AND SPIFFS reflashes — that last one is why it lives in NVS and not in
// a JSON file: re-uploading the filesystem image would wipe field settings.
#include <Arduino.h>
#include <Preferences.h>
#include "fieldkit_config.h"

struct DeviceConfig {
  String deviceId;        // e.g. "node-03"
  String ssid, pass;      // field hotspot the node uploads through
  String url;             // backend endpoint, e.g. https://example.com/api/rounds
  String token;           // sent as X-Device-Token
  int    wakeH = WAKE_H_DEFAULT;
};

inline DeviceConfig cfg;

inline bool cfgValid() { return cfg.ssid.length() > 0 && cfg.url.length() > 0; }

inline void loadConfig() {
  Preferences p;
  p.begin("fieldkit", true);   // read-only
  cfg.deviceId = p.getString("device_id", "node-unset");
  cfg.ssid     = p.getString("ssid", "");
  cfg.pass     = p.getString("pass", "");
  cfg.url      = p.getString("url", "");
  cfg.token    = p.getString("token", "");
  cfg.wakeH    = p.getInt("wake_h", WAKE_H_DEFAULT);
  p.end();
}

inline bool saveConfig() {
  Preferences p;
  if (!p.begin("fieldkit", false)) return false;
  p.putString("device_id", cfg.deviceId);
  p.putString("ssid", cfg.ssid);
  p.putString("pass", cfg.pass);
  p.putString("url", cfg.url);
  p.putString("token", cfg.token);
  p.putInt("wake_h", cfg.wakeH);
  p.end();
  return true;
}

// Monotonic round counter (survives total power loss). At a 6 h cadence this
// is ~4 NVS writes/day — no wear concern for the flash.
inline unsigned long nextRound() {
  Preferences p;
  p.begin("fieldkit", false);
  unsigned long r = p.getULong("round", 0) + 1;
  p.putULong("round", r);
  p.end();
  return r;
}

#endif
