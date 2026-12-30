NerdMiner V2 (1.8.3) for **ESP32-S3-N16R8** (16 MB flash, 8 MB OPI PSRAM) with a **1.8" 128x160 ST7735 SPI TFT**.

> **Compile-tested only. Not run on real hardware.** Treat panel settings and hashrate as unverified.

**Changes in .2:** fixes "undefined reference" link errors in ArduinoDroid by including every library from the .ino. Compile-tested on PC; not yet confirmed in ArduinoDroid.

## Wiring
| Display | ESP32-S3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 11 |
| SCK | GPIO 12 |
| CS | GPIO 10 |
| A0 (DC) | GPIO 2 |
| RESET | GPIO 4 |
| LED | 3V3 (GPIO 5 optional, see README) |

Also fixes a reboot loop on ESP32 core 3.x (`udp_remove ... lock TCPIP core`) right after the mining tasks start.

## ArduinoDroid
1. Download **NerdMinerV2-ESP32S3-ST7735-ArduinoDroid.zip** below (not GitHub's "Source code" archives) and extract it.
2. Open `NerdMinerV2/NerdMinerV2.ino`.
3. Install the libraries, using these versions: ArduinoJson **6.21.5** (not 7), WiFiManager 2.0.17, OneButton 2.6.1, NTPClient 3.2.1, Adafruit GFX 1.11.11, Adafruit ST7735/ST7789 1.11.0, Adafruit BusIO 1.17.0. Direct ZIP links are in the README.
4. Board: ESP32S3 Dev Module, Flash 16MB, PSRAM OPI, Flash Mode QIO 80MHz, Partition Huge APP.
5. Compile and upload, then join WiFi `NerdMinerAP` (password `MineYourCoins`) and open `192.168.4.1`.

## Testing
| Check | Result |
|---|---|
| Sketch from ZIP, arduino-cli, core 2.0.17, default options | builds, 84% of app partition |
| Same, core 3.3.8, default options | builds, 99% of app partition (use Huge APP) |
| Same, N16R8 options, both cores | builds |
| PlatformIO `ESP32-S3-N16R8-ST7735` (GitHub Actions) | builds |
| Display layout | rendered on a PC from the driver code |
| Board, display, WiFi, pool mining, ArduinoDroid app | **not tested** |

## Limitations
- Core 4.x not tested.
- The hardware SHA path comes from upstream; its behaviour on core 3.x is unverified. Check that shares show as Accepted, and prefer core 2.0.x if you can choose.
- Accepted/rejected counters reset on reboot.
- SD card, touch and RGB LED are not enabled for this board.

Based on [BitMaker-hub/NerdMiner_v2](https://github.com/BitMaker-hub/NerdMiner_v2), MIT licence.
