# Handheld mmWave Radar — “Heartbeat Sensor” with Probe

I wanted to build a “heartbeat sensor” from Modern Warfare 2, but ended
up building something a little different. In theory, the radar probe
will be able to detect up to 9 people in a 360° view — three sensors,
each tracking up to three targets, fused into one display. Real-world
ghost targets and seam duplicates will decide how close to 9 it gets.

A split handheld radar display built with real 24 GHz mmWave
(millimetre-wave) position-tracking hardware.

> **Honest scope:** this is a same-room position tracker and learning/demo
> project. The HLK-LD2450 sensors report target X/Y position and speed.
> They do **not** measure heartbeat or breathing, do not identify people,
> and do not reliably see through walls. This is not a medical device.
> Only track people who know about it and consent.

## Architecture

The build is split into two wireless devices, each with its own power:

1. **Viewer (handheld)** — Waveshare ESP32-S3-Touch-AMOLED-1.75C
   - Round 1.75-inch AMOLED (Active-Matrix Organic Light-Emitting Diode)
     display, 466×466 pixels
   - ESP32-S3R8 microcontroller, 8 MB PSRAM
     (Pseudo-Static Random-Access Memory), 32 MB flash
   - Capacitive touch, QMI8658 accelerometer/gyroscope
   - Draws the radar: reticle, range rings, one expanding pulse every
     1.5 seconds, target dots, and a status ring around the circumference
2. **Beacon / sensor pod (stationary)**
   - Three HLK-LD2450 24 GHz radar modules mounted 120° apart for
     360° coverage
   - One ESP32-S3 DevKitC-1 controller
   - One SC16IS752 dual-UART (Universal Asynchronous Receiver-Transmitter)
     expander, so one controller can read all three sensors
   - Powered by a 10,000 mAh (milliamp-hour) USB
     (Universal Serial Bus) power bank

The pod sends fused target positions to the viewer over ESP-NOW
(Espressif's peer-to-peer Wi-Fi protocol) using the boards' onboard
2.4 GHz antennas. No router, internet connection, or external antenna
is required.

## Display behaviour

- Sensor data refreshes constantly at the LD2450 frame rate (10 Hz).
- The 1.5-second pulse is visual only: a dot glows when the expanding
  pulse reaches its true distance, then fades before the next pulse
  reveals it at its updated location.
- Radar radius is 203 pixels inside the 466×466 round display, leaving
  a roughly 20-pixel circumference ring for battery, link status,
  range, and a true-north arrow.
- Planned themes include Matrix Green, Ice Cyan, Amber, Night Red, and
  Thermal, where dot trails cool from white-hot through yellow, orange,
  and red to black as movement ages.
- True north requires an external QMC5883L magnetometer; the viewer
  board does not include one.

## Current status

- [x] All parts in hand
- [x] Viewer screen and touch confirmed working
- [x] Arduino toolchain installed and configured
- [x] Waveshare `01_HelloWorld` example flashed successfully
- [x] Viewer MAC (Media Access Control) address read for ESP-NOW pairing
- [x] Radar draw engine with demo dots (thermal theme, sweep-reveal fade)
- [x] One LD2450 wired to the pod and verified over serial
- [x] Pod-to-viewer ESP-NOW link with one sensor
- [x] Three-sensor 360° fusion (2026-12-28)
- [ ] Magnetometer and true-north arrow
- [ ] Enclosure and final power packaging

See [docs/BUILD_LOG.md](docs/BUILD_LOG.md) for dated progress.

## Repository layout

```text
.
├── README.md
├── docs/
│   ├── SETUP.md              # Exact Arduino setup that worked
│   ├── HARDWARE.md           # Parts list and wiring notes
│   ├── STAGE1_BUILD_SHEET.md # Stage 1 design and test criteria
│   └── BUILD_LOG.md          # Dated build journal
├── firmware/
│   ├── viewer_mac_address/   # Prints the viewer's MAC address
│   ├── pod_ld2450_serial_test/ # One-sensor LD2450 serial test
│   ├── viewer_radar/         # Radar display firmware (in progress)
│   └── pod_beacon/           # Three-sensor pod firmware (in progress)
├── hardware/                 # Enclosure and mounting files
└── images/                   # Build photos and screenshots
```

## Getting started

Follow [docs/SETUP.md](docs/SETUP.md). The short version:

1. Install Arduino IDE (Integrated Development Environment).
2. Add Espressif's board index URL in Settings.
3. Install **esp32 by Espressif Systems version 3.3.11** in
   Boards Manager. Do not use core 4.0.0 for the Waveshare examples.
4. Copy Waveshare's bundled libraries into `~/Documents/Arduino/libraries`.
5. Select **ESP32S3 Dev Module** and the viewer's USB serial port.
6. Set OPI PSRAM, 16 MB flash, the 16M partition scheme, and
   USB CDC (Communications Device Class) On Boot = Enabled.
7. Flash Waveshare's `01_HelloWorld` example unchanged first.
8. Flash `firmware/viewer_mac_address` and record the printed MAC
   address locally for pod pairing. Do not publish your MAC address.

## Safety and privacy

- Demo and learning use only; not for medical decisions.
- Same-room use with consenting people only.
- Do not use this project to monitor or track anyone without their
  knowledge and consent.
- Verify each LD2450 module's printed pin order before applying 5 V.
  Reversed power and ground can destroy the module.
