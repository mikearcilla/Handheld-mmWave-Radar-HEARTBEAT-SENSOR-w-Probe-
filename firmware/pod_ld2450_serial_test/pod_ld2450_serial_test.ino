// pod_ld2450_serial_test.ino — 1-sensor pod test, serial only.
// Purpose: prove the LD2450 + pod ESP32-S3 work BEFORE the Waveshare
// viewer arrives. No ESP-NOW, no viewer MAC needed yet.
// Board: ESP32-S3 DevKitC-1 (pod board). Flash over USB-C, open the
// Serial Monitor at 115200 baud, walk 1-3 m in front of the sensor.
//
// WIRING — check this against YOUR breakout before powering anything:
//   LD2450 5V  -> ESP32-S3 5V rail (sensor supply is 5 V typical)
//   LD2450 GND -> ESP32-S3 GND (common ground is mandatory)
//   LD2450 TX  -> ESP32-S3 RX pin below
//   LD2450 RX  -> ESP32-S3 TX pin below
//   Breakout pin order varies by seller — confirm the 5V / GND / TX / RX
//   labels printed on YOUR module. Reversed 5V/GND can kill it.
//   LD2450 serial: 256000 baud, 8N1, 3.3 V TTL logic.
//   Do NOT use the USB UART pins (GPIO 43/44 on DevKitC-1) for the sensor.
//
// PINS BELOW ARE EDITABLE DEFAULTS, not verified against your wiring:
// set LD_RX_PIN / LD_TX_PIN to the GPIOs you actually wired.
#define LD_RX_PIN 18
#define LD_TX_PIN 17
#define LD_BAUD 256000

// LD2450 frame (30 bytes, 10 Hz), per STAGE1_BUILD_SHEET.md:
//   header AA FF 03 00, then 3 target blocks of 8 bytes, then tail 55 CC.
//   Per target: X (mm), Y (mm), speed (cm/s), distance resolution (mm).
//   X/Y/speed are NOT two's-complement int16: Hi-Link uses sign-magnitude
//   with the top bit INVERTED vs usual — MSB 1 = positive, MSB 0 = negative,
//   low 15 bits = magnitude. Decoding as int16 gives garbage (e.g. a person
//   2 m ahead reads as about -30,000 mm). An all-zero block = no target.
static const uint8_t kHeader[4] = {0xAA, 0xFF, 0x03, 0x00};
static uint8_t payload[26];  // 24 bytes of targets + 2-byte tail
static unsigned long lastValidMs = 0;
static bool staleWarned = false;

// Sign-magnitude, MSB 1 = positive (see header comment). Verified against
// the Hi-Link manual example frame: 0E 03 B1 86 10 00 40 01 decodes to
// x=-782 mm, y=+1713 mm, speed=-16 cm/s.
static int16_t readS15(const uint8_t *p) {
  uint16_t raw = (uint16_t)(p[0] | (p[1] << 8));
  int16_t magnitude = (int16_t)(raw & 0x7FFF);
  return (raw & 0x8000) ? magnitude : (int16_t)-magnitude;
}

static void handleFrame() {
  if (payload[24] != 0x55 || payload[25] != 0xCC) return;  // bad tail
  lastValidMs = millis();
  staleWarned = false;
  bool any = false;
  for (int t = 0; t < 3; t++) {
    const uint8_t *b = &payload[t * 8];
    int16_t x = readS15(b + 0);
    int16_t y = readS15(b + 2);
    int16_t speed = readS15(b + 4);
    if (x == 0 && y == 0 && speed == 0) continue;  // empty slot
    any = true;
    float dist = sqrtf((float)x * x + (float)y * y);
    float angle = atan2f((float)x, (float)y) * 180.0f / PI;  // 0 = ahead
    Serial.print("T");
    Serial.print(t);
    Serial.print(": x=");
    Serial.print(x);
    Serial.print("mm y=");
    Serial.print(y);
    Serial.print("mm dist=");
    Serial.print((int)dist);
    Serial.print("mm angle=");
    Serial.print(angle, 1);
    Serial.print("deg speed=");
    Serial.print(speed);
    Serial.println("cm/s");
  }
  if (!any) Serial.println("no targets");
}

// Header-hunt state machine: drains Serial1, validates the tail in
// handleFrame(), and resyncs on any bad byte instead of drifting.
static void parseSerial() {
  static uint8_t state = 0;  // 0..3 = hunting header bytes, 4 = collecting
  static uint8_t idx = 0;
  while (Serial1.available()) {
    uint8_t c = Serial1.read();
    if (state < 4) {
      if (c == kHeader[state]) {
        state++;
      } else {
        state = (c == kHeader[0]) ? 1 : 0;
      }
      if (state == 4) idx = 0;
      continue;
    }
    payload[idx++] = c;
    if (idx == 26) {
      handleFrame();
      state = 0;
      idx = 0;
    }
  }
}

void setup() {
  Serial.begin(115200);
  // Hardware UART only — 256000 baud is too fast to bit-bang reliably.
  Serial1.begin(LD_BAUD, SERIAL_8N1, LD_RX_PIN, LD_TX_PIN);
  delay(500);
  Serial.println("LD2450 serial test: waiting for frames at 256000 baud...");
  Serial.println("Walk 1-3 m in front of the sensor; empty room = no targets.");
  lastValidMs = millis();
}

void loop() {
  parseSerial();
  if (!staleWarned && millis() - lastValidMs > 2000) {
    Serial.println("NO FRAME for 2s: check wiring, 5V/GND, TX/RX swap, baud 256000.");
    staleWarned = true;
  }
}
