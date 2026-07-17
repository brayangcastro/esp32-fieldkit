#ifndef FIELDKIT_QUEUE_H
#define FIELDKIT_QUEUE_H
// Gotcha: this guard must NOT be named QUEUE_H — it collides with the include
// guard of freertos/queue.h (which also defines QUEUE_H) and the Arduino core
// includes that one first. With the same name, the #ifndef here evaluates
// false and this whole file is silently skipped: every function ends up
// undeclared and the errors point everywhere except the real cause.

// Offline queue: ONE round per SPIFFS file ("/q_00000148.json").
// - Zero-padded names: lexicographic order == chronological order.
// - QUEUE_MAX cap: overflow drops the OLDEST round (ring). Never blocks sleep.
// - File-per-round avoids rewriting one giant JSONL in RAM (tight heap on
//   PSRAM-less boards) and makes drop/drain atomic per round.

// ── PURE helpers (native-testable) ─────────────────────────
#include <stdio.h>
#include <string.h>

#define QNAME_LEN 20   // "/q_00000148.json" = 16 chars + null

inline void qNameFor(char out[QNAME_LEN], unsigned long round) {
  snprintf(out, QNAME_LEN, "/q_%08lu.json", round);
}

inline bool qIsQueueFile(const char* name) {
  return strncmp(name, "/q_", 3) == 0 && strstr(name, ".json") != nullptr;
}

// ── SPIFFS part (target only) ──────────────────────────────
#ifndef UNIT_TEST
#include <Arduino.h>
#include <SPIFFS.h>
#include "fieldkit_config.h"

// Lists queue files in ascending order. Returns how many were found.
inline int queueList(String* out, int cap) {
  int n = 0;
  File root = SPIFFS.open("/");
  File f = root.openNextFile();
  while (f && n < cap) {
    String name = String(f.name());
    if (!name.startsWith("/")) name = "/" + name;   // SPIFFS sometimes omits the slash
    if (qIsQueueFile(name.c_str())) out[n++] = name;
    f = root.openNextFile();
  }
  // insertion sort (n <= QUEUE_MAX, tiny)
  for (int i = 1; i < n; i++) {
    String k = out[i]; int j = i - 1;
    while (j >= 0 && out[j] > k) { out[j + 1] = out[j]; j--; }
    out[j + 1] = k;
  }
  return n;
}

inline int queueCount() {
  static String names[QUEUE_MAX];
  return queueList(names, QUEUE_MAX);
}

// Enqueue one round. If the queue is full, drop the OLDEST round first.
inline void queueAppend(const String& json, unsigned long round) {
  static String names[QUEUE_MAX];
  int n = queueList(names, QUEUE_MAX);
  while (n >= QUEUE_MAX) {                 // ring: drop oldest
    SPIFFS.remove(names[0]);
    Serial.printf("[queue] full — dropped %s\n", names[0].c_str());
    n = queueList(names, QUEUE_MAX);
  }
  char name[QNAME_LEN]; qNameFor(name, round);
  if (SPIFFS.exists(name))   // NVS counter was reset while old rounds remained
    Serial.printf("[queue] %s already existed — overwritten (old round lost)\n", name);
  File f = SPIFFS.open(name, "w");
  if (!f) { Serial.printf("[queue] could not write %s\n", name); return; }
  f.print(json);
  f.close();
  Serial.printf("[queue] queued %s (%d pending)\n", name, n + 1);
}

// Drain pending rounds in order through post(). Stops at the first failure
// and keeps the rest for the next wake (they upload with their original ts).
inline void queueDrain(bool (*post)(const String&)) {
  static String names[QUEUE_MAX];
  int n = queueList(names, QUEUE_MAX);
  for (int i = 0; i < n; i++) {
    File f = SPIFFS.open(names[i], "r");
    if (!f) { SPIFFS.remove(names[i]); continue; }   // unreadable: discard
    String body = f.readString(); f.close();
    if (!post(body)) return;                          // failed: retry next wake
    SPIFFS.remove(names[i]);
    Serial.printf("[queue] drained %s\n", names[i].c_str());
  }
}
#endif  // !UNIT_TEST

#endif
