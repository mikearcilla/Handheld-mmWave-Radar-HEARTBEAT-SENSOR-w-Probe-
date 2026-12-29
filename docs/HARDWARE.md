# Hardware

## Viewer (handheld)

| Part | Notes |
|---|---|
| Waveshare ESP32-S3-Touch-AMOLED-1.75C ×1 | Round 466×466 AMOLED (Active-Matrix Organic Light-Emitting Diode), ESP32-S3R8, 8 MB PSRAM (Pseudo-Static Random-Access Memory), 32 MB flash, capacitive touch, QMI8658 accelerometer/gyroscope, AXP2101 power management, USB-C (Universal Serial Bus Type-C) |
| QMC5883L magnetometer module (GY-273) ×1 | External, for the true-north arrow. The viewer board has no onboard magnetometer. Verify usable I2C (Inter-Integrated Circuit) pins from the Waveshare schematic before wiring |
| 3.7 V lithium-polymer battery, MX1.25 connector | Only if the battery-included version was not purchased; confirm before ordering |

Radar geometry on the 466×466 display:

- Display radius: 233 pixels
- Radar maximum radius: about 203 pixels
- Circumference status ring: outer roughly 20 pixels
- Pulse expands from centre to 203 pixels over 1.5 seconds

## Beacon / sensor pod

| Part | Notes |
|---|---|
| HLK-LD2450 24 GHz radar module ×3 | Each tracks up to 3 targets with X/Y position and speed over UART (Universal Asynchronous Receiver-Transmitter) at 115200 baud (reconfigured from 256000; expander crystal caps at 115200), about 10 frames per second, roughly ±60° azimuth. Mounted 120° apart for 360° coverage |
| ESP32-S3 DevKitC-1 N16R8 ×1 | Pod controller: reads sensors, fuses targets, sends ESP-NOW packets |
| SC16IS752 dual-UART expander breakout ×1 | Search `CJMCU-752` or `MCU-752`. Use SPI (Serial Peripheral Interface) mode; SPI mode required; 1.8432 MHz crystal caps baud at 115200 |
| 10,000 mAh (milliamp-hour) USB power bank ×1 | Pod power. Output must supply 5 V at 2 A or more. A 5 V / 2 A wall adapter also works for bench and stationary use |
| Triangular enclosure and M2.5 mounting hardware | Holds the three sensors at 120° spacing |

Do not substitute LD2410/LD2410C presence sensors or the MR60FDA2
fall-detection module; they do not provide LD2450-style X/Y target
tracking.

## Prototyping supplies

- 830-point breadboards ×2
- Dupont jumper-wire kit (male-male, male-female, female-female)
- USB-C data cables ×2 — must support data/sync, not charge-only
- Spare 1.5 mm 4-pin JST (Japan Solderless Terminal) wires for LD2450s
- Optional soldering kit and perfboard for the final assembly

## Wiring notes — one LD2450 (Stage 1 test)

- Supply: 5 V. Serial logic: 3.3 V TTL (transistor-transistor logic).
- Baud rate: 256000, 1 stop bit, no parity.
- Cross the serial lines: LD2450 TX → ESP32-S3 RX,
  LD2450 RX → ESP32-S3 TX. Common ground is mandatory.
- Use a hardware UART on the ESP32-S3, not software serial.
  Reserve UART0 for USB/debug.
- **Verify the pin order printed on your module before powering it.**
  Breakout pin order varies by seller, and reversed 5 V/ground can
  destroy the sensor.

## LD2450 frame format

- 30-byte frames at 10 Hz: header `AA FF 03 00`, three 8-byte target
  blocks, tail `55 CC`.
- Each target block holds X (millimetres), Y (millimetres),
  speed (centimetres per second), and distance resolution.
- X, Y, and speed use **sign-magnitude with an inverted sign bit**:
  the most significant bit is 1 for positive and 0 for negative, and
  the low 15 bits are the magnitude. They are not two's-complement
  signed integers.
- Manual example: bytes `0E 03 B1 86 10 00 40 01` decode to
  x = −782 mm, y = +1713 mm, speed = −16 cm/s.
- An all-zero target block means no target in that slot.
- Planning range is 6 m; sources disagree between 6 m tracking and
  8 m maximum sensing distance.

## Power

- Viewer and pod have separate power supplies by design.
- The pod power bank runs the three sensors and pod controller.
- Do not power all three LD2450s from the viewer's battery or a weak
  laptop USB port.
- No external communication antenna is needed: both ESP32-S3 boards
  have onboard 2.4 GHz antennas for the ESP-NOW link.

## Diagrams

![LD2450 wiring](../images/ld2450_wiring.png)

![ESP32-S3 DevKitC-1 pinout](../images/esp32s3_devkitc1_pinout.png)

![LD2450 coordinates](../images/ld2450_coordinates.png)

## Reading the target output

The sensor is the origin; its flat face points straight ahead.

- **y** — millimetres in front of the sensor face. Always positive
  in the detection zone.
- **x** — millimetres sideways from the centre line. Negative is
  left of where the sensor points, positive is right.
- **dist** — straight-line distance, sqrt(x^2 + y^2).
- **angle** — bearing off the centre line, atan2(x, y). 0 degrees is
  dead ahead; the sensor sees plus/minus 60 degrees.
- **speed** — radial velocity in cm/s: motion toward or away from
  the sensor only. Sideways motion barely registers. Approaching
  reads negative, receding positive.

Example from first live test (2026-12-27):
`T1: x=-236mm y=424mm dist=485mm angle=-29.1deg speed=0cm/s` —
a target 42 cm ahead, 24 cm left, 49 cm straight-line, stationary.
A second target sat at about 7.2 m, +20 degrees.

## Pod board notes (verified 2026-12-27)

- Pod ESP32-S3 DevKit is an **8 MB flash** variant, not 16 MB.
  Arduino settings: Flash Size 8MB (64Mb), Partition Scheme
  "8M with spiffs (3MB APP/1.5MB SPIFFS)", USB CDC On Boot
  **Disabled** (Serial must go to the UART port; enabled sends it to
  the native USB port and the UART shows only the boot log).
- Viewer keeps 16 MB flash, 16M partition, USB CDC Enabled.
  Three Tools settings differ between the two boards.
- USB/UART port labels on the pod board are swapped versus the
  reference diagram (USB left, UART right). Trust the silkscreen;
  use the port labelled UART for uploading and Serial Monitor.
- LD2450 module pin order (white JST socket): 5V, RX, TX, GND.
  The black header opposite is factory debug
  (3.3V/PA9/GND/RX/TX/DP/DM) — never power from it.
- No JST ZH 1.5 mm pigtail came with the sensors; first harness was
  soldered to the socket legs. Order proper pigtails for sensors 2-3.
- Breadboard has no natural ground: GND is the shared 0V reference.
  DevKit GND to the blue rail, 5V to the red rail, sensor GND/5V to
  the same rails, same half of the board (rails often split midway).
- Pin summary PDF: `docs/esp32s3_devkitc1_pin_summary.pdf`, from
  Espressif's official DevKitC-1 user guide. Safe general pins:
  GPIO 1, 2, 4-18, 21, 47. Leave alone: GPIO 43/44 (Serial
  Monitor), 35/36/37 (PSRAM), 19/20 (native USB), 0/3/45/46
  (strapping), 38/48 (onboard RGB LED), 39-42 (JTAG).
