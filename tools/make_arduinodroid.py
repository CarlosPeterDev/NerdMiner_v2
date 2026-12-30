#!/usr/bin/env python3
"""Builds the flat ArduinoDroid / Arduino IDE sketch from src/.

Usage: python3 tools/make_arduinodroid.py [output_dir]   (default: dist)
Writes <output_dir>/NerdMinerV2/ and a ZIP next to it.
"""
import pathlib, re, shutil, sys, zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "src"
CONFIG = "drivers/devices/esp32S3N16R8ST7735.h"

FILES = """mining.cpp mining.h monitor.cpp monitor.h stratum.cpp stratum.h utils.cpp
utils.h wManager.cpp wManager.h timeconst.h version.h i2c_master.h
ShaTests/nerdSHA256plus.cpp ShaTests/nerdSHA256plus.h
ShaTests/nerdSHA_HWTest.cpp ShaTests/nerdSHA_HWTest.h
drivers/displays/display.cpp drivers/displays/display.h
drivers/displays/displayDriver.h drivers/displays/st7735DisplayDriver.cpp
drivers/storage/SDCard.cpp drivers/storage/SDCard.h
drivers/storage/nvMemory.cpp drivers/storage/nvMemory.h
drivers/storage/storage.h""".split()

# ArduinoDroid only builds libraries that the .ino file itself includes, so
# every library used anywhere (also indirectly) is listed here. Without this
# the link step fails with "undefined reference".
INO_LIBRARIES = """// Library list for ArduinoDroid: do not remove, or linking fails.
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <FS.h>
#include <SPIFFS.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Update.h>
#if ESP_ARDUINO_VERSION_MAJOR >= 3
#include <AsyncUDP.h>
#include <SHA1Builder.h>
#endif
#include <WiFiManager.h>
#include <ArduinoJson.h>
#include <NTPClient.h>
#include <OneButton.h>
#include <Adafruit_I2CDevice.h>
#include <Adafruit_SPIDevice.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

"""

DEVICE_H = """#ifndef __DEVICE_H__
#define __DEVICE_H__
// ArduinoDroid cannot pass build flags, so the board is fixed here.
#include "config.h"
#endif
"""


def flatten(text):
    """Rewrites local includes to bare file names."""
    def repl(m):
        # System headers such as "mbedtls/md.h" keep their folder.
        if not m.group(2).startswith(("drivers/", "ShaTests/", "../")):
            return m.group(0)
        name = m.group(2).rsplit("/", 1)[-1]
        if name == pathlib.Path(CONFIG).name:
            name = "config.h"
        return m.group(1) + '"' + name + '"'
    return re.sub(r'^(\s*#include\s+)"([^"]+)"', repl, text, flags=re.M)


def main():
    out = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else ROOT / "dist").resolve()
    sketch = out / "NerdMinerV2"
    shutil.rmtree(sketch, ignore_errors=True)
    sketch.mkdir(parents=True)

    def emit(src, name, head=""):
        data = flatten((SRC / src).read_text(encoding="utf-8", errors="surrogateescape"))
        (sketch / name).write_text(head + data, encoding="utf-8", errors="surrogateescape")

    emit("NerdMinerV2.ino.cpp", "NerdMinerV2.ino", INO_LIBRARIES)
    emit(CONFIG, "config.h")
    for f in FILES:
        emit(f, pathlib.Path(f).name)
    (sketch / "device.h").write_text(DEVICE_H)
    shutil.copy(ROOT / "arduinodroid" / "README.md", sketch / "README.md")
    shutil.copy(ROOT / "LICENSE", sketch / "LICENSE")

    archive = out / "NerdMinerV2-ESP32S3-ST7735-ArduinoDroid.zip"
    archive.unlink(missing_ok=True)
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
        for p in sorted(sketch.iterdir()):
            z.write(p, "NerdMinerV2/" + p.name)
    print(archive)


if __name__ == "__main__":
    main()
