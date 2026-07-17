#ifndef FIELDKIT_CONFIG_H
#define FIELDKIT_CONFIG_H

// ── Pins (adjust to your board/wiring) ─────────────────────
#define PIN_SENSOR_PWR   47   // P-FET gate: powers the sensor rail only while measuring
#define PIN_VBAT_ADC     2    // battery divider midpoint

// ── Battery ────────────────────────────────────────────────
// Divider of 2x equal resistors: node voltage = VBAT/2.
#define VBAT_DIVIDER     2.0f
// Below this the node sleeps longer instead of dying mid-measurement.
#define VBAT_CRIT_V      3.3f
// Sleep multiplier when battery is critical (6h wake → 24h wake).
#define VBAT_SLEEP_MULT  4

// ── Wake cadence ───────────────────────────────────────────
#define WAKE_H_DEFAULT   6

// ── Offline queue ──────────────────────────────────────────
// Max rounds kept in SPIFFS when the backend is unreachable (ring buffer:
// overflow drops the oldest round, never blocks sleep).
#define QUEUE_MAX        50

// ── Networking ─────────────────────────────────────────────
#define AP_PASSWORD      ""          // open AP for field config; set 8+ chars to protect
#define AP_IP_0 192
#define AP_IP_1 168
#define AP_IP_2 4
#define AP_IP_3 1
#define STA_TIMEOUT_MS   15000
#define NTP_WAIT_MS      8000
#define SYNC_HTTP_TIMEOUT_MS 10000
// Epoch sanity floor: any time() above this means NTP has run (2025-01-01).
#define TIME_VALID_EPOCH 1735689600UL

#endif
