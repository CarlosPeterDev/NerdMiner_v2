# NerdMiner V2 for ESP32-S3-N16R8 + 1.8" ST7735 (128x160)

A solo "lottery" Bitcoin miner based on [NerdMiner V2](https://github.com/BitMaker-hub/NerdMiner_v2)
(MIT). The chance of finding a block with this hardware is practically zero.

**Status: compile-tested only. It has not been run on real hardware.**

## Wiring

| Display pin | ESP32-S3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 11 |
| SCK | GPIO 12 |
| CS | GPIO 10 |
| A0 (DC) | GPIO 2 |
| RESET | GPIO 4 |
| LED | 3V3 (or GPIO 5 to let "screen off" cut the backlight, only if your module limits the LED current itself) |

Change pins, colours or offsets in **config.h**. Do not use GPIO 26-37
(flash and PSRAM), 19/20 (USB), 43/44 (serial) or 0/3/45/46 (boot).

## Libraries (install all seven)

Use these versions. **ArduinoJson must be 6.x, not 7.** If the Library Manager
only offers the newest one, download the ZIP and use
*menu > Libraries > Add ZIP library*.

| Library | Version | ZIP |
|---|---|---|
| ArduinoJson | 6.21.5 | https://github.com/bblanchon/ArduinoJson/archive/refs/tags/v6.21.5.zip |
| WiFiManager (tzapu) | 2.0.17 | https://github.com/tzapu/WiFiManager/archive/refs/tags/v2.0.17.zip |
| OneButton | 2.6.1 | https://github.com/mathertel/OneButton/archive/refs/tags/2.6.1.zip |
| NTPClient | 3.2.1 | https://github.com/arduino-libraries/NTPClient/archive/refs/tags/3.2.1.zip |
| Adafruit GFX Library | 1.11.11 | https://github.com/adafruit/Adafruit-GFX-Library/archive/refs/tags/1.11.11.zip |
| Adafruit ST7735 and ST7789 | 1.11.0 | https://github.com/adafruit/Adafruit-ST7735-Library/archive/refs/tags/1.11.0.zip |
| Adafruit BusIO | 1.17.0 | https://github.com/adafruit/Adafruit_BusIO/archive/refs/tags/1.17.0.zip |

## ArduinoDroid setup

1. Extract the ZIP. Keep all files together in the folder `NerdMinerV2`.
2. Move that folder into ArduinoDroid's sketch folder and open `NerdMinerV2.ino`.
3. Install the libraries above.
4. Choose board type **ESP32 > ESP32S3 Dev Module** and set:

| Setting | Value |
|---|---|
| Flash Size | 16MB |
| PSRAM | OPI PSRAM |
| Flash Mode | QIO 80MHz |
| Partition Scheme | Huge APP (3MB No OTA/1MB SPIFFS), or 16M Flash (3MB APP/9.9MB FATFS) |
| CPU Frequency | 240MHz |
| USB CDC On Boot | Enabled if you use the port marked USB; Disabled for the port marked COM/UART |
| Upload Speed | 921600 (try 115200 if upload fails) |

5. Compile, connect by USB OTG and upload. If upload does not start, hold BOOT,
   tap RESET, release BOOT.

**If your ArduinoDroid version does not show some of these settings:** the
firmware does not need PSRAM. With ESP32 core 2.0.x it also fits the default
partition (84%). With core 3.x it uses about 99% of the default partition, so
any update to a library can push it over; pick Huge APP.

## First start

1. The boot screen is a display test: the white frame should touch all four
   edges and the blocks should be red, green and blue.
2. Join the WiFi network **NerdMinerAP**, password **MineYourCoins**.
3. Open `192.168.4.1`, pick your WiFi (2.4 GHz), enter your BTC address, save.
   The default pool is `public-pool.io` port `3333`.

BOOT button: click = next page, double click = rotate 180, triple click =
screen on/off, hold 5 s = erase all settings.

## If the picture is wrong (edit config.h)

| Symptom | Fix |
|---|---|
| White screen | Check wiring, especially CS, A0 and RESET |
| Red and blue swapped | `ST7735_SWAP_RED_BLUE 1` |
| Colours look like a negative | `ST7735_INVERT 1` |
| Noisy line or shifted picture | `ST7735_TAB INITR_GREENTAB`, or offsets 2 and 1 |
| Random garbage | `ST7735_SPI_HZ 10000000` |

## Known limitations

- Not tested on a physical board or display. Hashrate, WiFi stability, panel
  colours and USB upload are unverified.
- Not tried inside ArduinoDroid itself; builds were made with arduino-cli.
- Arduino-ESP32 core 4.x is not tested.
- Accepted/rejected counters reset at reboot.
- The pool password is limited to 19 characters (same as upstream).
- SD card config, touch and the RGB LED are not enabled for this board.
