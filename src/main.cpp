// Demo field node: wake → measure → sync-or-queue → deep-sleep.
//
// This is the whole lifecycle of a battery-powered reporting node. Replace
// readSensorsDemo() with your actual measurement and you have a field device.
#include <Arduino.h>
#include <SPIFFS.h>
#include "fieldkit_config.h"
#include "config_store.h"
#include "power.h"
#include "offline_queue.h"
#include "wifi_link.h"
#include "sync.h"

// Stand-in for your real measurement (thermocouples, DS18B20 scan, ADC...).
static String readSensorsDemo(float vbat, unsigned long round) {
  String json = "{";
  json += "\"device_id\":\"" + cfg.deviceId + "\",";
  json += "\"round\":" + String(round) + ",";
  json += "\"ts\":" + String((unsigned long)time(nullptr)) + ",";
  json += "\"vbat\":" + String(vbat, 2) + ",";
  json += "\"wake_reason\":\"" + String(wakeReasonFor(vbat)) + "\",";
  json += "\"value\":" + String(analogRead(PIN_VBAT_ADC));   // demo payload
  json += "}";
  return json;
}

void setup() {
  Serial.begin(115200);
  powerSetup();
  if (!SPIFFS.begin(true)) Serial.println("[fs] SPIFFS mount failed");
  loadConfig();

  // 1. Battery first — it decides how long we sleep afterwards.
  float vbat = readVbat();
  Serial.printf("[node] vbat=%.2fV (%s)\n", vbat, wakeReasonFor(vbat));

  // 2. Measure with the sensor rail on only as long as needed.
  unsigned long round = nextRound();
  powerRailOn();
  String payload = readSensorsDemo(vbat, round);
  powerRailOff();

  // 3. Network: STA first, SoftAP inherits the channel (see wifi_link.h).
  bool online = linkUp("fieldkit-node");
  if (online) ntpSync(NTP_WAIT_MS);

  // 4. Deliver or queue — never lose a round, never block on the backend.
  syncSendOrQueue(payload, round);
  Serial.printf("[node] pending in queue: %d\n", queueCount());

  // 5. Sleep. Cadence stretches automatically on low battery.
  wifiOff();
  powerDeepSleep(sleepSecondsFor(vbat, cfg.wakeH));
}

void loop() {}   // never reached: every cycle ends in deep-sleep
