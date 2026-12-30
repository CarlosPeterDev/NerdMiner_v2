#ifndef _ESP32_S3_N16R8_ST7735_H
#define _ESP32_S3_N16R8_ST7735_H

// ============================================================
//  ESP32-S3-N16R8 + 1.8" ST7735 128x160 SPI TFT
//  THIS IS THE ONLY FILE YOU NEED TO EDIT FOR WIRING/DISPLAY.
//
//  Never use: GPIO 26-32 (flash), 33-37 (octal PSRAM),
//             19/20 (native USB), 43/44 (serial), 0/3/45/46 (strapping).
// ============================================================

// ---- Wiring --------------------------------------------------
#define ST7735_PIN_MOSI   11   // display "SDA"
#define ST7735_PIN_SCK    12   // display "SCK"
#define ST7735_PIN_CS     10   // display "CS"
#define ST7735_PIN_DC      2   // display "A0"
#define ST7735_PIN_RST     4   // display "RESET"
// Backlight control. If display "LED" is wired to 3V3 this has no effect.
// Set to -1 to leave the GPIO unused.
#define ST7735_PIN_BL      5

// ---- Panel tuning (change if the picture looks wrong) ---------
// INITR_BLACKTAB, INITR_GREENTAB or INITR_REDTAB
#define ST7735_TAB          INITR_BLACKTAB
#define ST7735_SWAP_RED_BLUE 0       // 1 = red and blue are swapped on screen
#define ST7735_INVERT        0       // 1 = colours look like a negative
#define ST7735_ROTATION      1       // 1 or 3 (landscape, 3 = upside down)
// Pixel offset override for panels with a shifted picture / noisy edge.
// -1 keeps the value chosen by ST7735_TAB. Typical fix: 2 and 1.
#define ST7735_COL_OFFSET   -1
#define ST7735_ROW_OFFSET   -1
#define ST7735_SPI_HZ       27000000 // lower to 10000000 for long wires

// ---- Buttons --------------------------------------------------
// BOOT button: click = next page, double = rotate 180,
// triple = screen on/off, hold 5 s = erase settings.
#ifndef PIN_BUTTON_1
#define PIN_BUTTON_1 0
#endif

#define ST7735_18_DISPLAY

#endif
