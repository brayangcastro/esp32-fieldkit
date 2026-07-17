# esp32-fieldkit

> Battle-tested patterns for battery-powered ESP32 field nodes: adaptive
> deep-sleep, an offline round queue, and AP_STA networking done in the
> right order.

Extracted from production agricultural-monitoring devices that live on
grain-storage sites with flaky hotspots, no maintenance visits, and batteries
that must survive months. Every pattern here earned its place by failing
first in the field.

Four patterns, one demo node, native unit tests, CI.

---

## The patterns

### 1. AP_STA in the right order — or lose 85% of your packets

The ESP32 has **one radio**. In `AP_STA` mode, if you start the SoftAP first
it comes up on channel 1; when the STA then joins a router on channel 11, the
radio time-slices between both channels and the STA link degrades
catastrophically.

Measured on a bench unit: **>85% packet loss at RSSI -34 dBm** — a "perfect
signal" that couldn't complete an HTTP request. Nothing logs "channel
conflict"; you just see timeouts and blame the router.

The fix ([`src/wifi_link.h`](src/wifi_link.h)): connect the **STA first**,
then start the SoftAP on `WiFi.channel()`. If the STA fails (offline mode),
channel 1 is fine — there's no uplink left to protect.

Bench result after the fix: **87% → 16% packet loss**, HTTP solid.

### 2. Offline queue: one round per SPIFFS file

([`src/offline_queue.h`](src/offline_queue.h)) When the backend or the hotspot
is down, rounds queue as individual files — `/q_00000148.json` — instead of
appending to one big JSONL:

- **Zero-padded names** make lexicographic order chronological for free.
- **File-per-round** keeps RAM flat on PSRAM-less boards and makes drop/drain
  atomic.
- **Ring cap**: when full, the *oldest* round is dropped. The node never
  refuses to sleep because storage filled up.
- Drain stops at the first failed POST and retries next wake — queued rounds
  upload with their original timestamps.

Bonus gotcha, preserved in the header comment: the include guard must NOT be
called `QUEUE_H`, because `freertos/queue.h` already defines it — and your
entire header gets silently skipped. That one cost an afternoon.

### 3. Adaptive deep-sleep: degrade cadence, not existence

([`src/power.h`](src/power.h)) On low battery the node doesn't die — it
stretches its wake cadence (6 h → 24 h) and reports `wake_reason:
"low_battery"` so the backend knows why data got sparse. Invalid battery
readings (unplugged divider) are treated as *normal*, so a loose wire can't
silently throttle a healthy node.

Power pins are GPIO-held through deep-sleep — a floating FET gate can leave
your sensor rail half-on all night.

### 4. Config in NVS, not in a file

([`src/config_store.h`](src/config_store.h)) Device config (SSID, endpoint,
token, cadence) lives in NVS Preferences, not SPIFFS — so re-flashing the
filesystem image never wipes field settings. A monotonic round counter also
survives total power loss (~4 NVS writes/day at 6 h cadence: no wear concern).

## The pure/hardware split

Every header separates PURE logic (plain C++, no Arduino) from HARDWARE code
behind `#ifndef UNIT_TEST`. The pure part holds every decision worth testing —
sleep math, queue naming, battery thresholds — and runs on your dev machine:

```bash
pio test -e native      # no board needed, runs in CI
```

## Demo node

[`src/main.cpp`](src/main.cpp) wires it all together — the full lifecycle in
~50 lines:

```
wake → read battery → measure (rail on only while measuring)
     → STA first, AP inherits channel → NTP (bounded wait)
     → deliver or queue → deep-sleep (cadence adapted to battery)
```

Replace `readSensorsDemo()` with your real measurement and it's a field
device.

```bash
pio run -e esp32s3            # build
pio run -e esp32s3 -t upload  # flash
```

## What this is not

Not a framework — five headers you can read in one sitting and copy into your
project. The value is in the decisions and their reasons, which live in the
comments.

## Author

Built by [Brayan Castro](https://brayancastro.com) — mechatronics engineer
running production IoT + AI platforms from Sinaloa, Mexico. See also
[mcp-industrial-agent](https://github.com/brayangcastro/mcp-industrial-agent),
an MCP server that lets LLMs touch industrial infrastructure safely.

## License

MIT — see [LICENSE](LICENSE).
