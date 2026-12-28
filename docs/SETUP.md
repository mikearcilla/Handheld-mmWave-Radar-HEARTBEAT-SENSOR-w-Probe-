# Setup Guide

This is the exact setup that successfully flashed the Waveshare
ESP32-S3-Touch-AMOLED-1.75C viewer on macOS on December 26, 2026.
The same steps should work on Windows and Linux with the equivalent
serial-port name.

## 1. Install Arduino IDE

Install Arduino IDE (Integrated Development Environment) 2.x from
<https://www.arduino.cc/en/software>.

## 2. Add the Espressif board index

Arduino does not know about ESP32 boards until Espressif's board list
is added:

1. Open **Arduino IDE → Settings** (`⌘ ,` on macOS).
2. Find **Additional boards manager URLs**.
3. Paste this exact URL (Uniform Resource Locator, a web address):

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

4. Click **OK**.

## 3. Install the ESP32 core — version matters

1. Click the **Boards Manager** icon in the left sidebar.
2. Search `esp32`.
3. Find **esp32 by Espressif Systems**.
4. Set the version dropdown to **3.3.11** and click **Install**.
5. Wait for the large download to finish, then quit and reopen Arduino.

> Do **not** accept the prompt to install esp32 core **v4.0.0**.
> Waveshare's examples for this board target core **3.3.11**.
> If a popup offers v4.0.0, click **INSTALL MANUALLY** and choose
> 3.3.11 in Boards Manager instead.

Board naming differs between core versions:

| Core version | Board name in Arduino |
|---|---|
| 3.3.11 | **ESP32S3 Dev Module** |
| 4.0.0 | ESP32-S3 Dev Board |

This project uses **ESP32S3 Dev Module** on core 3.3.11.

## 4. Install Waveshare's bundled libraries

Download the ESP32-S3-Touch-AMOLED-1.75C source archive from
Waveshare's documentation:
<https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75C/Arduino>

Inside the archive, open:

```text
examples/arduino/libraries
```

Copy **everything** in that folder into Arduino's libraries folder:

```text
~/Documents/Arduino/libraries
```

That includes:

- `GFX_Library_for_Arduino`
- `SensorLib`
- `XPowersLib`
- `lvgl`
- `board_config`
- `lv_conf.h`

Create `~/Documents/Arduino/libraries` first if it does not exist.
Choose **Replace** if asked about existing folders.

> Skipping this step causes:
>
> ```text
> Compilation error: pin_config.h: No such file or directory
> ```
>
> `pin_config.h` lives in the `board_config` folder. Arduino only
> scans libraries at startup, so quit and reopen Arduino after copying.
>
> If Arduino offers library updates, click **LATER**. This project
> uses Waveshare's bundled library versions, not the newest releases.

## 5. Select the board and port

Board selection is the dropdown at the **top of the Arduino window**,
not inside the Tools menu.

1. Plug the viewer into the computer with a USB-C
   (Universal Serial Bus Type-C) **data** cable. Charge-only cables
   will not show a serial port.
2. Click the board dropdown → **Select other board and port...**
3. Search `esp32s3` and select **ESP32S3 Dev Module**.
4. Select the viewer's serial port. On macOS it looks like
   `/dev/cu.usbmodemXXXX`. Ignore Bluetooth serial ports.
5. Click **OK**.

If no `usbmodem` port appears, try another data cable and USB port,
and confirm the viewer powers on.

## 6. Set board options

With the board selected, open the **Tools** menu and set:

| Option | Value |
|---|---|
| PSRAM (Pseudo-Static Random-Access Memory) | **OPI PSRAM** |
| Flash Size | **16MB (128Mb)** |
| Partition Scheme | **16M Flash (3MB APP/9.9MB FATFS)** |
| USB CDC (Communications Device Class) On Boot | **Enabled** |

Leave the remaining Tools options at their defaults.

## 7. Flash HelloWorld first

Before flashing project firmware, prove the toolchain and display:

1. In the Waveshare archive, open
   `examples/arduino/examples/01_HelloWorld`.
2. Click **Upload**.
3. The first compile can take a couple of minutes.
4. Success is colourful “Hello World!” text appearing at random
   positions on the round screen.

## 8. Read the viewer's MAC address

The pod needs the viewer's MAC (Media Access Control) address for
ESP-NOW pairing.

1. Open `firmware/viewer_mac_address/viewer_mac_address.ino`.
   Keep the file inside its matching `viewer_mac_address` folder;
   Arduino requires the folder and sketch names to match. The folder
   can live anywhere except inside `~/Documents/Arduino/libraries`.
2. Keep the same board, port, and Tools settings.
3. Click **Upload**. The screen going blank is expected; this sketch
   only prints over serial.
4. Open **Tools → Serial Monitor** and set the baud rate to **115200**.
5. Record the repeating line:

   ```text
   STA MAC: XX:XX:XX:XX:XX:XX
   ```

6. Put your address in a local, uncommitted config file. This
   repository's `.gitignore` excludes `config_local.h` for that purpose:

   ```cpp
   // config_local.h — do not commit
   #pragma once
   static const uint8_t VIEWER_MAC[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
   ```

   Replace the zeroes with your viewer's address. Do not publish your
   real MAC address in a public repository.

## Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| No ESP32 boards in search | Board index or core not installed | Add the Espressif URL, install core 3.3.11, restart Arduino |
| `ESP32S3` search finds nothing on core 4.0.0 | Board renamed with a hyphen | Install core 3.3.11; search `esp32s3` for ESP32S3 Dev Module |
| Popup offers esp32 v4.0.0 | Newer core available | Click **INSTALL MANUALLY** and install 3.3.11 |
| Library update popup | Newer libraries available | Click **LATER**; keep Waveshare's bundled versions |
| `pin_config.h: No such file or directory` | `board_config` not copied | Copy all of `examples/arduino/libraries` to `~/Documents/Arduino/libraries`, restart Arduino |
| No `usbmodem` port | Charge-only cable or viewer off | Use a data cable; confirm the screen lights up |
| Screen blank after MAC sketch upload | Expected | Open Serial Monitor at 115200 baud |
| Crash loop, `Detected size(8192k) smaller than...16384k` | Pod is 8 MB flash, flashed with 16 MB settings | Flash Size 8MB + "8M with spiffs" partition |
| Boot log only, no sketch output on UART port | USB CDC On Boot Enabled sends Serial to native USB | Disable USB CDC On Boot for the pod |
| Wall of garbage characters | Monitor caught board mid-boot / wrong port | Press RST, watch from boot at 115200 baud |
