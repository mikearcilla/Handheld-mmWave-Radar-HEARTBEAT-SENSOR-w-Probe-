# Stage 1 — Prove it: 1-sensor split-wireless radar

Goal: viewer + 1-sensor pod, pulse + dot + north arrow working, before buying the other 2 radars or the UART expander.
Locked decisions this sheet builds on (from Michael, Oct 17, 2026):
- Split: handheld AMOLED viewer (display + controls only) + sensor pod (sensing + fusion, no display).
- Round display (as bought, arrived Dec 17, 2026, screen + touch confirmed working): Waveshare ESP32-S3-Touch-AMOLED-1.75C, 466×466, radius 233px. Radar max radius ~203px centred. Outer 20px ring (radius ~213–233px) = battery arc + link + north arrow. Pulse expands 0 → 203px in 1.5s, never clipped. (Earlier 2.16"/480×480/210px constants superseded.) Beacon/pod power: Michael confirmed Dec 17 he has the 10,000 mAh USB power bank bought separately for the pod; viewer internal-battery (unplugged) check still pending. List / Settings are full-screen pages or overlays, never side-by-side.
- Data pipeline constant at 10Hz; visual pipeline pulse-gated: dot is invisible until the expanding pulse reaches its true distance, flashes bright, fades to black over ~0.4s before the next pulse refreshes it at its new location.
- Thermal theme (replaces Ghost White): dot + trail colour = hot-to-cold by recency / movement (white-hot <100ms or fast-moving → yellow → orange → red → dark red → black).
- True north arrow on the circumference ring via a magnetometer on the viewer (QMC5883L), tilt-compensated with the onboard QMI8658 accel/gyro. Magnetic declination — verify for wherever the build is actually used (relocating to Comox Valley; Toronto figure ≈10° West no longer assumed) with a current calculator before hard-coding; it drifts slowly.
- Demo / learning only, not a medical device. No through-wall tracking: same-room only.

## Stage 1 shopping (subset of the full list)

Viewer: Waveshare ESP32-S3-Touch-AMOLED-1.75C (x1, in hand Dec 17, 2026), QMC5883L magnetometer module GY-273 (x1 for viewer only in Stage 1).
Pod: HLK-LD2450 24GHz radar module (x1), ESP32-S3 DevKitC-1 N16R8 (x1).
Bench: breadboard 830-point (x1–2), Dupont jumper wires, USB-C data cables 480Mbps (x2, must say data/sync, not charge-only), 1.5mm 4-pin JST wire spares for the LD2450.
Do NOT buy in Stage 1: the other 2× LD2450, the SC16IS752 dual-UART expander, the 2nd magnetometer, LiPo, power bank, enclosure, perfboard. Those are Stage 2 / Stage 3.

## Wiring — pod (1 sensor)

LD2450 (verified from the Hi-Link manual / protocol doc):
- Supply: 5V (typical). Serial: 256000 baud, 1 stop bit, no parity. UART logic is 3.3V TTL.
- Pins on the common breakout: 5V, GND, TX, RX (4-pin, 1.5mm pitch). Wire LD2450 TX → ESP32-S3 RX, LD2450 RX → ESP32-S3 TX. Common GND is mandatory.
- Pod ESP32-S3: use a hardware UART (NOT software serial — 256000 baud is too fast to bit-bang reliably). UART0 is USB/debug; use UART1 or UART2 for the sensor. Exact GPIO numbers depend on the DevKitC-1 board — pick any free GPIOs and set them in code; do not reuse the USB UART pins.
- Power the pod from USB (5V) on the bench. The LD2450 draws from the same 5V rail.

## Wiring — viewer

- Waveshare ESP32-S3-Touch-AMOLED-1.75C: display, touch, QMI8658 IMU (Inertial Measurement Unit: accelerometer + gyroscope) and battery charging (MX1.25 header, 3.7V LiPo) are onboard. Use the Waveshare wiki / schematic for this exact board to confirm the free GPIO / I2C (Inter-Integrated Circuit) header pins before wiring anything — pin numbers were NOT verified in this sheet, and search results mix up several different Waveshare boards. Do not copy pins from the 1.91" or 2.1" LCD boards.
- QMC5883L (GY-273): I2C (Inter-Integrated Circuit). Connect SDA → viewer SDA, SCL → viewer SCL, VCC → 3.3V, GND → GND. Keep it away from the battery, magnets, and any motor — they distort the magnetic field. Figure-8 calibration on first use (hard-iron / soft-iron).
- Viewer power on the bench: USB-C. LiPo is Stage 3.

## LD2450 frame format (verified)

- Output: 30-byte frames at 10 frames/second (10Hz).
- Frame: header `AA FF 03 00`, then 3 target blocks of 8 bytes each, then tail `55 CC`.
- Per target (8 bytes): X (mm), Y (mm), speed (cm/s), distance resolution (uint16, mm). X/Y/speed are sign-magnitude with inverted sign bit: MSB 1 = positive, MSB 0 = negative, low 15 bits = magnitude — NOT two's-complement int16. Manual example 0E 03 B1 86 10 00 40 01 = x -782, y +1713, speed -16. Fixed in pod_ld2450_serial_test.ino Dec 17, 2026 (was readI16, would have printed garbage).
- No target = header + length + tail only. A target block of all zeros = no target in that slot.
- Detection: up to 3 targets, ±60° field of view, planning range 6m (sources disagree on 6m tracking vs 8m max — use 6m for range rings in Stage 1).
- Config commands use a different framing (header `FD FC FB FA … 04 03 02 01`); Stage 1 does not need them — the sensor streams by default. Do not send config frames unless you have the protocol doc open.

## Firmware skeleton — pod (ESP32-S3)

1. Open hardware UART at 256000 baud for the LD2450.
2. Loop: hunt for `AA FF 03 00`, read the remaining 26 bytes, check tail `55 CC`, parse up to 3 targets (skip all-zero slots).
3. Convert each target: distance_mm = sqrt(x² + y²), angle_deg = atan2(x, y) in degrees (0° = straight ahead of the sensor).
4. Send one ESP-NOW packet every 100ms: `{timestamp, target_count, [{id, x_mm, y_mm, dist_mm, angle_deg, speed_mm_s}]}`. ESP-NOW latency is ~1–10ms — the 100ms rate is the sensor's limit, not the wireless link's.
5. If no valid frame for >500ms, send target_count = 0 (do not keep re-sending stale dots).

## Firmware skeleton — viewer (Waveshare AMOLED)

1. Bring-up first, in this order: USB flash test → display driver → black screen + "hello" → touch button → battery read. Get that working before any radar code.
2. ESP-NOW listener: receive the pod packet, store latest target list with receive timestamp. If no packet for 2s → show "NO SIGNAL", keep last dots greyed.
3. Draw at 60fps: reticle + range rings + measurement lines (static), one pulse, dots on top.
   - Pulse: `pulse_progress = (now % 1500ms) / 1500ms`, `pulse_radius = 203px * pulse_progress`.
   - Per dot: `dot_dist_norm = dot_distance / maxRange`. Brightness peaks when `pulse_radius` crosses the dot's radius, then fades over ~0.4s. Dots do not slide — they blink into existence at their new spot each pulse, like real phosphor radar.
   - Thermal colour by age / speed: white-hot (<100ms or >1000 mm/s) → yellow (200ms) → orange (500ms) → red (1000ms) → dark red (1500ms) → black. Trails: keep last ~10 positions per target, colour each by age.
4. Circumference ring (outer 20px): battery arc, pod-link indicator (solid = linked, blinking = no signal), range tick, north arrow.
   - North: `heading = atan2(mag_y, mag_x) + declination`. Tilt-compensate with the QMI8658 accelerometer. `arrow_angle_on_screen = true_north_bearing − device_heading` so the arrow always points to true north in the world while radar dots stay relative to the pod.
5. Controls: range 3m / 6m / 8m (rescues rings), pulse period slider 0.8–3.0s (default 1.5s), brightness slider, trails on/off, rings/reticle toggles, freeze (tap). Save settings to flash so they survive reboot. Themes: Matrix Green (default), Ice Cyan, Amber, Night Red, Thermal.
6. OTA (Over-The-Air) updates for both boards, so you can reflash without USB once the bench build works.

## Test checklist (Stage 1 pass criteria)

- [ ] Viewer: black screen + "hello" + touch button, battery % reads.
- [ ] Pod alone: serial monitor shows 30-byte frames at 10Hz, X/Y/speed change when you walk.
- [ ] Viewer + pod: pod on table, walk slowly at 1–3m in front of it — dot appears at the right distance / angle each pulse, no dots when the room is empty.
- [ ] Pulse gating: dot flashes as the pulse passes its distance, fades before the next pulse — no sliding dots.
- [ ] North arrow: rotate the viewer 90° — arrow moves 90° the other way around the ring, still pointing true north (check against a phone compass).
- [ ] Failsafe: power off the pod — viewer shows "NO SIGNAL" within 2s, dots grey out.
- [ ] No ghosts: empty room for 30s → zero dots (if ghosts appear, note them — Stage 2 fusion filters them).
- Only when all boxes pass: order Stage 2 (2 more LD2450s + SC16IS752 + 2nd magnetometer).

## Known unknowns / do not guess

- Waveshare 1.75C free GPIO / I2C header pins — verify from the Waveshare wiki / schematic for ESP32-S3-Touch-AMOLED-1.75C before wiring the QMC5883L.
- Magnetic declination — verify for the build's actual location at build time (drifts slowly; do not hard-code the old Toronto ≈10° West).
- LD2450 max range — sources say 6m tracking / 8m max; Stage 1 uses 6m.
- LD2450 breakout pin order varies by seller — confirm 5V / GND / TX / RX printed on YOUR module before powering it. Reversed 5V/GND will kill it.

## Viewer bring-up (1.75C, checked Dec 17, 2026)
- Waveshare Arduino docs for this exact board: install `esp32 by Espressif Systems` **3.3.11** in Board Manager; download the ESP32-S3-Touch-AMOLED-1.75C source archive and copy its `examples/arduino/libraries` folders (GFX_Library_for_Arduino v1.6.4 with CO5300 driver, SensorLib, XPowersLib, lvgl, board_config) into Arduino libraries. Use the package's `board_config` pin macros — do not copy pins from other Waveshare boards.
- First flash = their `01_HelloWorld` example unchanged (proves toolchain + display) — DONE Dec 26, 2026. Viewer STA MAC = XX:XX:XX:XX:XX:XX (record yours locally; do not publish it) (read Dec 26, 2026) — hardcode as pod ESP-NOW peer: {0x00, 0x00, 0x00, 0x00, 0x00, 0x00} // replace with your viewer MAC. Next: radar draw engine at 466×466.
- Source: https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75C/Arduino
