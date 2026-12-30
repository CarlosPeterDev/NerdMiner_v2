// 1.8" ST7735 128x160 (landscape 160x128) driver.
// Every frame is composed in RAM and pushed in one transfer, so nothing flickers.
#include "displayDriver.h"

#ifdef ST7735_18_DISPLAY

#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "monitor.h"
#include "mining.h"
#include "version.h"
#include "drivers/storage/storage.h"

extern TSettings Settings;

#define SCR_W 160
#define SCR_H 128

#if ST7735_SWAP_RED_BLUE
#define RGB(r, g, b) ((uint16_t)((((b) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((r) >> 3)))
#else
#define RGB(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
#endif

#define C_BG     RGB(0, 0, 0)
#define C_BAR    RGB(28, 32, 44)
#define C_TEXT   RGB(255, 255, 255)
#define C_LABEL  RGB(140, 148, 165)
#define C_ORANGE RGB(247, 147, 26)
#define C_GREEN  RGB(60, 220, 100)
#define C_RED    RGB(240, 70, 70)
#define C_BLUE   RGB(70, 140, 255)

// Adafruit keeps the panel offsets protected.
class NerdPanel : public Adafruit_ST7735 {
public:
    using Adafruit_ST7735::Adafruit_ST7735;
    void setOffsets(int8_t col, int8_t row) { setColRowStart(col, row); }
    int8_t colOffset() { return _colstart; }
    int8_t rowOffset() { return _rowstart; }
};

static NerdPanel tft(&SPI, ST7735_PIN_CS, ST7735_PIN_DC, ST7735_PIN_RST);
static GFXcanvas16 *canvas = nullptr;

enum Page { PAGE_MINER, PAGE_NETWORK, PAGE_CLOCK, PAGE_SYSTEM, PAGE_COUNT };

// Last values read from the monitor, so a page change can redraw at once.
static struct {
    String hashrate = "0.00", best = "0", shares = "0", valids = "0", jobs = "0";
    String uptime = "-", temp = "-", clock = "--:--", date = "";
    String price = "-", height = "-", difficulty = "-", globalHash = "-", fee = "-", halving = "-";
    float progress = 0;
} v;

static int rotation = ST7735_ROTATION;
static int shownPage = -1;
static bool screenOn = true;
static volatile bool wantRotate = false;
static volatile bool wantToggle = false;

static void backlight(bool on)
{
#if ST7735_PIN_BL >= 0
    digitalWrite(ST7735_PIN_BL, on ? HIGH : LOW);
#endif
}

static void text(int x, int y, const String &s, uint16_t color, uint8_t size = 1)
{
    canvas->setTextSize(size);
    canvas->setTextColor(color);
    canvas->setCursor(x, y);
    canvas->print(s);
}

static void textRight(int right, int y, const String &s, uint16_t color, uint8_t size = 1)
{
    text(right - (int)s.length() * 6 * size, y, s, color, size);
}

static void textCenter(int y, const String &s, uint16_t color, uint8_t size = 1)
{
    text((SCR_W - (int)s.length() * 6 * size) / 2, y, s, color, size);
}

static void row(int y, const char *label, const String &value, uint16_t color = C_TEXT)
{
    text(4, y, label, C_LABEL);
    textRight(SCR_W - 4, y, value, color);
}

static void flush()
{
    tft.drawRGBBitmap(0, 0, canvas->getBuffer(), SCR_W, SCR_H);
}

static void header(const char *title, int page)
{
    canvas->fillScreen(C_BG);
    canvas->fillRect(0, 0, SCR_W, 13, C_BAR);
    text(4, 3, title, C_ORANGE);
    textRight(SCR_W - 4, 3, String(page + 1) + "/" + String((int)PAGE_COUNT), C_LABEL);
}

static void statusBar()
{
    canvas->fillRect(0, SCR_H - 13, SCR_W, 13, C_BAR);
    const int y = SCR_H - 10;
    const bool wifi = WiFi.status() == WL_CONNECTED;
    canvas->fillCircle(7, y + 3, 3, wifi ? C_GREEN : C_RED);
    text(14, y, wifi ? "WiFi " + String(WiFi.RSSI()) : String("No WiFi"), C_TEXT);

    const bool pool = wifi && isPoolOnline();
    const String p = pool ? "Pool OK" : "Pool wait";
    canvas->fillCircle(SCR_W - 8 - (int)p.length() * 6 - 4, y + 3, 3, pool ? C_GREEN : C_RED);
    textRight(SCR_W - 4, y, p, C_TEXT);
}

static void pageMiner()
{
    header("MINING", PAGE_MINER);
    textRight(128, 3, isPoolOnline() ? "HASHING" : "WAITING", isPoolOnline() ? C_GREEN : C_ORANGE);
    text(4, 19, v.hashrate, C_TEXT, 3);
    textRight(SCR_W - 4, 33, "KH/s", C_ORANGE);
    canvas->drawFastHLine(4, 47, SCR_W - 8, C_BAR);
    row(53, "Best diff", v.best, C_ORANGE);
    row(65, "Accepted", String(acceptedShares), C_GREEN);
    row(77, "Rejected", String(rejectedShares), rejectedShares ? C_RED : C_TEXT);
    row(89, "32-bit shares", v.shares);
    row(101, "Blocks found", v.valids, C_BLUE);
    statusBar();
}

static void pageNetwork()
{
    header("BITCOIN", PAGE_NETWORK);
    textCenter(19, v.price, C_ORANGE, 2);
    row(41, "Block", v.height);
    row(53, "Difficulty", v.difficulty);
    row(65, "Net EH/s", v.globalHash);
    row(77, "Fee (30 min)", v.fee);
    row(89, "To halving", v.halving);
    canvas->drawRect(4, 101, SCR_W - 8, 8, C_LABEL);
    canvas->fillRect(5, 102, (int)((SCR_W - 10) * constrain(v.progress, 0.0f, 100.0f) / 100.0f), 6, C_ORANGE);
    statusBar();
}

static void pageClock()
{
    header("CLOCK", PAGE_CLOCK);
    textCenter(26, v.clock, C_TEXT, 4);
    textCenter(64, v.date, C_LABEL);
    row(82, "Hashrate KH/s", v.hashrate, C_GREEN);
    row(94, "BTC", v.price, C_ORANGE);
    statusBar();
}

static void pageSystem()
{
    header("SYSTEM", PAGE_SYSTEM);
    row(17, "Uptime", v.uptime);
    row(28, "IP", WiFi.localIP().toString());
    text(4, 39, "Pool", C_LABEL);
    textRight(SCR_W - 4, 39, Settings.PoolAddress.substring(0, 20), C_TEXT);
    row(50, "Port", String(Settings.PoolPort));
    row(61, "Jobs received", v.jobs);
    row(72, "Chip temp C", v.temp);
    row(83, "Free heap KB", String(ESP.getFreeHeap() / 1024));
    row(94, "PSRAM MB", String(ESP.getPsramSize() / 1048576.0, 1), ESP.getPsramSize() ? C_GREEN : C_ORANGE);
    row(105, "Flash MB", String(ESP.getFlashChipSize() / 1048576));
    statusBar();
}

static void draw(int page)
{
    shownPage = page;
    if (!canvas || !screenOn) return;
    switch (page) {
    case PAGE_MINER:   pageMiner();   break;
    case PAGE_NETWORK: pageNetwork(); break;
    case PAGE_CLOCK:   pageClock();   break;
    default:           pageSystem();  break;
    }
    flush();
}

// The monitor's get*Data() calls update the hashrate average, so each
// screen refresh makes exactly one of them.
static void readMining(unsigned long mElapsed)
{
    mining_data d = getMiningData(mElapsed);
    v.hashrate = d.currentHashRate;
    v.best = d.bestDiff;
    v.shares = d.completedShares;
    v.valids = d.valids;
    v.jobs = d.templates;
    v.uptime = d.timeMining;
    v.temp = d.temp;
    v.clock = d.currentTime;
}

static void showMiner(unsigned long mElapsed)
{
    readMining(mElapsed);
    draw(PAGE_MINER);
}

static void showNetwork(unsigned long mElapsed)
{
    coin_data d = getCoinData(mElapsed);
    v.hashrate = d.currentHashRate;
    v.price = d.btcPrice;
    v.height = d.blockHeight;
    v.difficulty = d.netwrokDifficulty;
    v.globalHash = d.globalHashRate;
    v.fee = d.halfHourFee;
    v.halving = d.remainingBlocks;
    v.progress = d.progressPercent;
    v.clock = d.currentTime;
    draw(PAGE_NETWORK);
}

static void showClock(unsigned long mElapsed)
{
    clock_data d = getClockData(mElapsed);
    v.hashrate = d.currentHashRate;
    v.price = d.btcPrice;
    v.height = d.blockHeight;
    v.clock = d.currentTime;
    v.date = d.currentDate;
    draw(PAGE_CLOCK);
}

static void showSystem(unsigned long mElapsed)
{
    readMining(mElapsed);
    draw(PAGE_SYSTEM);
}

static void st7735_Init(void)
{
#if ST7735_PIN_BL >= 0
    pinMode(ST7735_PIN_BL, OUTPUT);
#endif
    backlight(false);
    SPI.begin(ST7735_PIN_SCK, -1, ST7735_PIN_MOSI, ST7735_PIN_CS);
    tft.initR(ST7735_TAB);
    tft.setSPISpeed(ST7735_SPI_HZ);
    if (ST7735_COL_OFFSET >= 0 || ST7735_ROW_OFFSET >= 0) {
        tft.setOffsets(ST7735_COL_OFFSET >= 0 ? ST7735_COL_OFFSET : tft.colOffset(),
                       ST7735_ROW_OFFSET >= 0 ? ST7735_ROW_OFFSET : tft.rowOffset());
    }
    tft.setRotation(rotation);
    tft.invertDisplay(ST7735_INVERT);
    tft.fillScreen(C_BG);
    canvas = new GFXcanvas16(SCR_W, SCR_H);
    if (!canvas || !canvas->getBuffer()) {
        Serial.println("ST7735: not enough memory for frame buffer");
        delete canvas;
        canvas = nullptr;
    } else {
        canvas->setTextWrap(false);
    }
    backlight(true);
}

static void st7735_ToggleScreen(void) { wantToggle = true; }
static void st7735_Rotate(void) { wantRotate = true; }

// Boot screen doubles as a wiring/panel test: the white frame must touch all
// four edges and the three blocks must really be red, green and blue.
static void st7735_Loading(void)
{
    if (!canvas) return;
    canvas->fillScreen(C_BG);
    canvas->drawRect(0, 0, SCR_W, SCR_H, C_TEXT);
    textCenter(14, "NerdMiner", C_ORANGE, 2);
    textCenter(34, CURRENT_VERSION, C_LABEL);
    const uint16_t colors[3] = {RGB(255, 0, 0), RGB(0, 255, 0), RGB(0, 0, 255)};
    const char *names[3] = {"R", "G", "B"};
    for (int i = 0; i < 3; i++) {
        canvas->fillRect(20 + i * 42, 52, 36, 28, colors[i]);
        text(35 + i * 42, 62, names[i], C_TEXT);
    }
    textCenter(90, "Flash " + String(ESP.getFlashChipSize() / 1048576) + " MB", C_TEXT);
    textCenter(102, "PSRAM " + String(ESP.getPsramSize() / 1048576.0, 1) + " MB", C_TEXT);
    textCenter(114, "Starting...", C_LABEL);
    flush();
}

static void st7735_Setup(void)
{
    if (!canvas) return;
    String ap = WiFi.softAPSSID();
    if (ap.length() == 0) ap = DEFAULT_SSID;
    canvas->fillScreen(C_BG);
    canvas->fillRect(0, 0, SCR_W, 13, C_BAR);
    textCenter(3, "WIFI SETUP", C_ORANGE);
    text(4, 20, "1. Join this WiFi:", C_LABEL);
    textCenter(34, ap, C_TEXT, ap.length() > 13 ? 1 : 2);
    text(4, 56, "Password:", C_LABEL);
    textCenter(68, DEFAULT_WIFIPW, C_GREEN);
    text(4, 86, "2. Open in browser:", C_LABEL);
    textCenter(98, "192.168.4.1", C_TEXT, 2);
    flush();
}

// Runs in the monitor task, the only task that touches the panel after boot.
static void st7735_Animate(unsigned long frame)
{
    bool redraw = false;
    if (wantToggle) {
        wantToggle = false;
        screenOn = !screenOn;
        tft.enableDisplay(screenOn);
        backlight(screenOn);
        redraw = screenOn;
    }
    if (wantRotate) {
        wantRotate = false;
        rotation = rotation == 1 ? 3 : 1;
        tft.setRotation(rotation);
        tft.fillScreen(C_BG);
        redraw = true;
    }
    const int page = st7735DisplayDriver.current_cyclic_screen;
    if (redraw || (shownPage >= 0 && page != shownPage)) draw(page);
}

static void st7735_LedStuff(unsigned long frame) {}

static CyclicScreenFunction st7735Screens[] = {showMiner, showNetwork, showClock, showSystem};

DisplayDriver st7735DisplayDriver = {
    st7735_Init,
    st7735_ToggleScreen,
    st7735_Rotate,
    st7735_Loading,
    st7735_Setup,
    st7735Screens,
    st7735_Animate,
    st7735_LedStuff,
    SCREENS_ARRAY_SIZE(st7735Screens),
    0,
    SCR_W,
    SCR_H,
};

#endif // ST7735_18_DISPLAY
