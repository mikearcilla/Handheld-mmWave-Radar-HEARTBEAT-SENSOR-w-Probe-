# Build Log

## 2026-12-28 — Three sensors live, 360° fusion

- WCMCU-752 (SC16IS752) dual-UART expander wired over SPI
  (Serial Peripheral Interface): CS GPIO10, MOSI GPIO11, SCLK GPIO12,
  MISO GPIO13; I2C/SPI and SDA/VSS pins grounded for SPI mode.
- Expander crystal is 1.8432 MHz, capping baud at 115200, so all
  three LD2450 sensors were reconfigured from 256000 to 115200 baud
  (persistent setting, command word 0x00A1, index 5). Sensor 1 direct
  on GPIO17/18, sensors 2/3 on expander channels A/B.
- Firmware: sector gating (each sensor accepted within ±60° of its
  normal), 70 cm duplicate merge, 40 mm origin offset, rotation
  0° / -120° / +120° (sensor 2 counterclockwise from sensor 1),
  15 s static-ghost filter across 9 tracks, 9-target ESP-NOW packet.
- Interim mount: sensors taped (medical tape) around an inverted
  medium coffee cup at 120° spacing. Final beacon gets a custom PCB
  (printed circuit board) and printed enclosure housing all electronics.
- Duplicate dots in a cluttered room traced to multipath reflections
  off tech equipment, not wiring or transforms. Range gate deferred.
- Viewer: forward marker (sensor 1 direction = top of display).


## 2026-12-28 — Target counter on the pod

- 5011AS single-digit 7-segment display (common cathode) driven by
  an SN74HC595 shift register from pod GPIO4/5/6, 220 ohm per segment.
- Pod firmware shows live target count on the digit, updated every
  packet. Wiring and pinout diagrams in images/.

## 2026-12-27 — Dot flashing fixed (viewer v23)

- Symptom: live dot flashed irregularly while lit; sensor and link
  data were clean (stable coordinates, steady packet sequence).
- Root cause: unsigned age subtraction. A packet arriving mid-frame
  has a timestamp after frame start, so now-rxAt wrapped to about
  4294967265, the link check failed, and the dot was skipped that
  frame. Fix: signed difference, (int32_t)(now-rxAt) < 2000.
- Also in v21-v23: proper critical-section locking for the receive
  callback, dot brightness floor, slower cooling, bigger core.

## 2026-12-27 — First live dot on the handheld (milestone)

- Pod beacon firmware: LD2450 frames parsed on the pod, targets sent
  to the viewer over ESP-NOW at 10 Hz, heartbeat packet if the sensor
  goes quiet. Viewer MAC lives in local `config_local.h`, never committed.
- Viewer v19: v15 thermal renderer fed by real ESP-NOW packets
  instead of demo targets. Red outer ring = no link for 2 s.
  Viewer renders at about 8 fps (full-frame panel transfer).
- Result: dot on the handheld moves with a real person in front of
  the sensor. Dot is not constant by design — sweep-reveal fade
  cools it out between sweeps — plus sensor target flicker.
- Delivery hiccup: chat replies carrying the sketch files were
  repeatedly replaced by a generic refusal; attachments landed anyway.
  Bug report filed with the Muse team.

## 2026-12-27 — One LD2450 live on the pod (milestone)

- Sensor arrived without the JST ZH 1.5 mm 4-pin pigtail cable, so a
  harness was soldered to the socket legs. Confirmed pin order on the
  module: 5V, RX, TX, GND. The black header on the other side is a
  factory debug header (3.3V/PA9/GND/RX/TX/DP/DM) — do not power from it.
- Wiring: LD2450 5V/GND to DevKit 5V/GND, TX to GPIO18, RX to GPIO17.
- Pod board turned out to be an 8 MB flash variant (boot log:
  `Detected size(8192k)`), not 16 MB. Viewer's 16 MB settings
  crash-looped it. Pod settings: Flash 8MB, Partition
  "8M with spiffs (3MB APP/1.5MB SPIFFS)", USB CDC On Boot Disabled
  (otherwise Serial goes to the native USB port and the UART port
  shows only the boot log). USB/UART port labels on this board are
  swapped versus the reference diagram — trust the silkscreen.
- Result: live target frames at 10 Hz over serial, e.g.
  `T1: x=-236mm y=424mm dist=485mm angle=-29.1deg speed=0cm/s`,
  plus a far target around 7.2 m. Sign-magnitude decoding confirmed
  on real hardware.

## 2026-12-26 — Radar draw engine working (milestone)

- Thermal theme chosen from four rendered examples.
- Direct shape-by-shape drawing to the panel ran at 2 fps: flashing
  dots, dashed trails, invisible green overlay. Root cause was
  hundreds of individual drawing operations per frame.
- Fix: render each frame into a PSRAM framebuffer and send it to the
  panel as one image transfer. Motion became smooth immediately.
- Final behaviour: green sweep expands over 5.0 seconds; each dot
  pulses white-hot when the sweep crosses its distance, then cools
  through yellow/orange/red and disappears before the next sweep;
  trails fade with their dot; blended glow with no hard outline;
  faded dots are not drawn, so the green grid stays constant.
- Michael's verdict: "this is perfect."

## 2026-12-26 — Viewer bring-up complete

- Installed Arduino IDE and added Espressif's board index URL.
- Installed **esp32 by Espressif Systems 3.3.11**. Declined the
  offered core v4.0.0 because Waveshare's examples target 3.3.11.
  Note the board rename: core 3.3.11 calls it
  **ESP32S3 Dev Module**; core 4.0.0 calls it ESP32-S3 Dev Board.
- Copied Waveshare's bundled libraries, including `board_config`,
  into `~/Documents/Arduino/libraries`. This fixed the
  `pin_config.h: No such file or directory` compile error.
  Declined library updates to keep Waveshare's bundled versions.
- Selected ESP32S3 Dev Module on the viewer's USB serial port with
  OPI PSRAM (Pseudo-Static Random-Access Memory), 16 MB flash,
  16M partition scheme, and USB CDC (Communications Device Class)
  On Boot enabled.
- Flashed Waveshare's `01_HelloWorld` example unchanged:
  **working** — colourful Hello World text on the round display.
- Flashed the MAC (Media Access Control) reader sketch and recorded
  the viewer's STA (station) MAC address locally for ESP-NOW pairing.
  The real address is intentionally not published in this repository.
- Confirmed the 10,000 mAh (milliamp-hour) USB
  (Universal Serial Bus) power bank for the sensor pod is in hand.

Next: radar draw engine with demo dots, or one-sensor pod serial test.

## 2026-12-17 — Viewer arrived

- Waveshare ESP32-S3-Touch-AMOLED-1.75C arrived; all other parts were
  already in hand.
- Stock screen lights up and touch works.
- Fixed a decoding bug in the pod serial test before first use:
  LD2450 X/Y/speed are sign-magnitude with an inverted sign bit, not
  two's-complement integers. Verified against the Hi-Link manual
  example frame (x −782, y +1713, speed −16).
- Updated the build sheet from the earlier 2.16-inch / 480×480 plan to
  the actual 1.75C: 466×466 display, 203-pixel radar radius.

## 2026-11-04 — Parts arriving

- All parts except the Waveshare viewer had arrived.

## 2026-10-19 — Viewer chosen

- Locked the display choice: Waveshare ESP32-S3-Touch-AMOLED-1.75C,
  ordered directly from Waveshare rather than Amazon.
- Corrected an earlier mistake: the 2.16-inch Waveshare AMOLED is
  square (480×480), not round. The round option is the 1.75C
  (466×466).

## 2026-10-17 — Split architecture decided

- Two devices: handheld AMOLED viewer plus a stationary sensor pod.
- Pod uses three HLK-LD2450 sensors at 120° spacing for 360°
  coverage, read by one ESP32-S3 plus an SC16IS752 dual-UART
  (Universal Asynchronous Receiver-Transmitter) expander.
- Pod and viewer communicate over ESP-NOW using onboard antennas;
  no external antenna purchase needed.
- Display rules set: constant data refresh, 1.5-second visual pulse
  gating dot visibility, Thermal hot-to-cold trails replacing the
  Ghost White theme, status ring wrapping the display circumference,
  and a true-north arrow requiring an external magnetometer.

## 2026-10-15 — Project started

- Inspired by a heartbeat-sensor video and the Call of Duty:
  Modern Warfare 2 heartbeat-sensor prop.
- Assessed the video's through-wall heartbeat claim as not credible
  with this class of hardware: 24–60 GHz mmWave (millimetre-wave)
  does not pass through walls cleanly, and the likely real sensor
  (HLK-LD2450) tracks position, not heartbeat.
- Scope set honestly: same-room, consenting-people position tracking
  demo and learning project. Not a medical device.
