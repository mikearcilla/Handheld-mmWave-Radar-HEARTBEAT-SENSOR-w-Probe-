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
| HLK-LD2450 24 GHz radar module ×3 | Each tracks up to 3 targets with X/Y position and speed over UART (Universal Asynchronous Receiver-Transmitter) at 256000 baud, about 10 frames per second, roughly ±60° azimuth. Mounted 120° apart for 360° coverage |
| ESP32-S3 DevKitC-1 N16R8 ×1 | Pod controller: reads sensors, fuses targets, sends ESP-NOW packets |
| SC16IS752 dual-UART expander breakout ×1 | Search `CJMCU-752` or `MCU-752`. Use SPI (Serial Peripheral Interface) mode; three 256000-baud streams can bottleneck I2C |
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
