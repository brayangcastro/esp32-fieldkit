#ifndef FIELDKIT_SYNC_H
#define FIELDKIT_SYNC_H

// POST rounds to the backend; anything that can't be delivered goes to the
// offline queue. A dead backend and a dead WiFi link are the same case:
// queue it, sleep, retry next wake.
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "fieldkit_config.h"
#include "config_store.h"
#include "offline_queue.h"

// POST a body to cfg.url. True on HTTP 2xx.
// Note: setInsecure() skips cert validation — acceptable for private-LAN
// backends; pin the certificate if your endpoint crosses the open internet.
inline bool syncPost(const String& body) {
  HTTPClient http;
  http.setTimeout(SYNC_HTTP_TIMEOUT_MS);
  int code = -1;
  if (cfg.url.startsWith("https")) {
    WiFiClientSecure client;
    client.setInsecure();
    if (!http.begin(client, cfg.url)) return false;
    http.addHeader("Content-Type", "application/json");
    if (cfg.token.length()) http.addHeader("X-Device-Token", cfg.token);
    code = http.POST(body);
    http.end();
  } else {
    WiFiClient client;
    if (!http.begin(client, cfg.url)) return false;
    http.addHeader("Content-Type", "application/json");
    if (cfg.token.length()) http.addHeader("X-Device-Token", cfg.token);
    code = http.POST(body);
    http.end();
  }
  Serial.printf("[sync] POST -> HTTP %d\n", code);
  return code >= 200 && code < 300;
}

// With the STA up: drain the backlog first, then send the current round
// (queueing it on failure). Without STA: straight to the queue.
inline void syncSendOrQueue(const String& json, unsigned long round) {
  if (WiFi.status() == WL_CONNECTED) {
    queueDrain(syncPost);
    if (!syncPost(json)) queueAppend(json, round);
  } else {
    queueAppend(json, round);
  }
}

#endif
