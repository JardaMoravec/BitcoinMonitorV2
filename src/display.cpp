#include "display.h"
#include <GxEPD2_BW.h>
#include <SPI.h>
#include <epd/GxEPD2_213_BN.h>
#include <math.h>

static GxEPD2_BW<GxEPD2_213_BN, GxEPD2_213_BN::HEIGHT> epd(
    GxEPD2_213_BN(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

static const int16_t GRID_COLS = 2;
static const int16_t GRID_ROWS = 3;
static const int16_t FOOTER_H = 16;
static const int16_t FOOTER_BASELINE_FROM_BOTTOM = 10;
static const int16_t CELL_PAD_X = 4;
static const int16_t CAPTION_SIZE = 1;
static const int16_t VALUE_SIZE = 2;
static const int16_t CAPTION_Y = 7;
static const int16_t VALUE_Y = 21;

static int16_t charWidth(int16_t textSize) {
    return 6 * textSize;
}

DisplayManager::DisplayManager()
    : _ready(false), _refreshing(false), _bootRefreshDone(false), _lastRefreshMs(0), _lastBtc(-1.0f),
      _lastGold(-1.0f), _lastSp500(-1.0f), _lastUsdCzk(-1.0f), _lastEurCzk(-1.0f), _lastTemp(NAN),
      _lastTempTrend(TREND_NONE), _lastBtcTrend(TREND_NONE), _lastGoldTrend(TREND_NONE),
      _lastSp500Trend(TREND_NONE), _lastWifiConnected(false), _lastBatteryPercent(-1) {
    _lastDate[0] = '\0';
}

static void setupEpdPins() {
    pinMode(EPD_CS, OUTPUT);
    digitalWrite(EPD_CS, HIGH);
    pinMode(EPD_DC, OUTPUT);
    digitalWrite(EPD_DC, HIGH);
    pinMode(EPD_RST, OUTPUT);
    digitalWrite(EPD_RST, HIGH);
    if (EPD_BUSY >= 0) {
        pinMode(EPD_BUSY, INPUT);
    }
}

static void setupEpdSpi() {
    SPI.begin(EPD_SCK, -1, EPD_MOSI, EPD_CS);
}

static void initEpd() {
    setupEpdSpi();
    epd.init(0, true, 2, false, SPI, SPISettings(2000000, MSBFIRST, SPI_MODE0));
    // init() vola SPI.begin() bez pinu -> na ESP32-C3 musime obnovit vlastni mapovani
    SPI.end();
    setupEpdSpi();
    epd.setRotation(1);
    epd.setTextWrap(false);
}

static int16_t measureTextWidth(const char* text, int16_t textSize) {
    epd.setTextSize(textSize);
    int16_t bx, by;
    uint16_t bw, bh;
    epd.getTextBounds(text, 0, 0, &bx, &by, &bw, &bh);
    return (int16_t)bw;
}

static void drawCenteredDefaultText(const char* text, int16_t textSize, int16_t y) {
    int16_t w = measureTextWidth(text, textSize);
    epd.setTextSize(textSize);
    epd.setTextColor(GxEPD_BLACK);
    epd.setCursor((epd.width() - w) / 2, y);
    epd.print(text);
}

static void drawBootTest() {
    setupEpdSpi();
    Serial.println("EPD: boot test - cerny flash");
    epd.epd2.clearScreen(0x00);

    setupEpdSpi();
    epd.setFullWindow();
    epd.firstPage();
    do {
        epd.fillScreen(GxEPD_WHITE);
        drawCenteredDefaultText("BitcoinMonitor", 2, epd.height() / 2 - 8);
        drawCenteredDefaultText("jmoravec.cz", 1, epd.height() / 2 + 18);
    } while (epd.nextPage());
}

static int16_t colWidth() {
    return epd.width() / GRID_COLS;
}

static int16_t contentHeight() {
    return epd.height() - FOOTER_H;
}

static int16_t rowHeight() {
    return contentHeight() / GRID_ROWS;
}

static int16_t cellCenterX(int16_t col) {
    return col * colWidth() + colWidth() / 2;
}

static int16_t cellTopY(int16_t row) {
    return row * rowHeight();
}

static void formatUsdPrice(char* buf, size_t len, float price) {
    if (price <= 0) {
        snprintf(buf, len, "--");
        return;
    }

    long whole = (long)(price + 0.5f);
    snprintf(buf, len, "$%ld", whole);
}

static void formatTempNumber(char* buf, size_t len, float temp, bool valid) {
    if (valid) {
        long tenths = (long)(temp * 10.0f + (temp >= 0.0f ? 0.5f : -0.5f));
        long intPart = tenths / 10;
        long fracPart = labs(tenths % 10);
        snprintf(buf, len, "%ld,%ld", intPart, fracPart);
    } else {
        snprintf(buf, len, "--,-");
    }
}

static void formatCzkNumber(char* buf, size_t len, float rate) {
    if (rate <= 0) {
        snprintf(buf, len, "--");
        return;
    }

    long cents = (long)(rate * 100.0f + 0.5f);
    snprintf(buf, len, "%ld,%02ld", cents / 100, labs(cents % 100));
}

static void formatEurPrice(char* buf, size_t len, float price) {
    if (price <= 0) {
        snprintf(buf, len, "--");
        return;
    }

    long cents = (long)(price * 100.0f + 0.5f);
    snprintf(buf, len, "%ld,%02ld", cents / 100, labs(cents % 100));
}

static int16_t cellLeftX(int16_t col) {
    return col * colWidth() + CELL_PAD_X;
}

static void drawKcSuffix(int16_t x, int16_t y) {
    epd.setTextSize(VALUE_SIZE);
    epd.setCursor(x, y);
    epd.print(" Kc");
}

static int16_t measureKcSuffixWidth() {
    return measureTextWidth(" Kc", VALUE_SIZE);
}

static int16_t measureEuroPrefixWidth() {
    return measureTextWidth("E", VALUE_SIZE);
}

static void drawEuroPrefix(int16_t x, int16_t y) {
    epd.setTextSize(VALUE_SIZE);
    epd.setCursor(x, y);
    epd.print("E");
}

static const int16_t EURO_PREFIX_GAP = 1;

static void drawCaption(int16_t col, int16_t row, const char* caption) {
    int16_t x = cellLeftX(col);
    int16_t y = cellTopY(row) + CAPTION_Y;
    epd.setTextSize(CAPTION_SIZE);
    epd.setTextColor(GxEPD_BLACK);
    epd.setCursor(x, y);
    epd.print(caption);
}

static void drawDegreeAndC(int16_t x, int16_t y) {
    int16_t r = 2;
    epd.setTextSize(VALUE_SIZE);
    int16_t cX = x + r + 3;
    int16_t tbx, tby;
    uint16_t tbw, tbh;
    epd.getTextBounds("C", cX, y, &tbx, &tby, &tbw, &tbh);
    int16_t circleX = cX - r - 2;
    int16_t circleY = tby + r;
    epd.drawCircle(circleX, circleY, r, GxEPD_BLACK);
    epd.setCursor(cX, y);
    epd.print("C");
}

static int16_t measureDegreeCWidth() {
    epd.setTextSize(VALUE_SIZE);
    int16_t tbx, tby;
    uint16_t tbw, tbh;
    epd.getTextBounds("C", 0, 0, &tbx, &tby, &tbw, &tbh);
    return 7 + (int16_t)tbw;
}

static const int16_t TREND_GAP = 4;

static int16_t trendChevronHalfWidth() {
    return VALUE_SIZE * 3;
}

static int16_t trendChevronHeight() {
    return VALUE_SIZE * 3;
}

static int16_t measureTrendSuffixWidth(Trend trend) {
    if (trend == TREND_NONE) {
        return 0;
    }
    if (trend == TREND_FLAT) {
        return measureTextWidth(" -", VALUE_SIZE);
    }
    return TREND_GAP + trendChevronHalfWidth() * 2;
}

static int16_t valueTextCenterY(int16_t baselineY) {
    epd.setTextSize(VALUE_SIZE);
    int16_t tbx, tby;
    uint16_t tbw, tbh;
    epd.getTextBounds("8", 0, baselineY, &tbx, &tby, &tbw, &tbh);
    return tby + (int16_t)tbh / 2;
}

static void drawTrendChevron(int16_t cx, int16_t centerY, bool pointUp) {
    int16_t halfW = trendChevronHalfWidth();
    int16_t halfH = trendChevronHeight() / 2;
    int16_t topY = centerY - halfH;
    int16_t bottomY = centerY + halfH;

    if (pointUp) {
        epd.drawLine(cx - halfW, bottomY, cx, topY, GxEPD_BLACK);
        epd.drawLine(cx + halfW, bottomY, cx, topY, GxEPD_BLACK);
    } else {
        epd.drawLine(cx - halfW, topY, cx, bottomY, GxEPD_BLACK);
        epd.drawLine(cx + halfW, topY, cx, bottomY, GxEPD_BLACK);
    }
}

static void drawTrendSuffix(int16_t x, int16_t y, Trend trend) {
    if (trend == TREND_NONE) {
        return;
    }

    if (trend == TREND_FLAT) {
        epd.setTextSize(VALUE_SIZE);
        epd.setCursor(x, y);
        epd.print(" -");
        return;
    }

    int16_t halfW = trendChevronHalfWidth();
    int16_t cx = x + TREND_GAP + halfW;
    drawTrendChevron(cx, valueTextCenterY(y), trend == TREND_UP);
}

static int16_t measureValueBlockWidth(const char* numberStr, Trend trend, bool withDegreeC, bool withKc,
                                      bool withEuroPrefix) {
    int16_t w = measureTextWidth(numberStr, VALUE_SIZE) + measureTrendSuffixWidth(trend);
    if (withEuroPrefix) {
        w += measureEuroPrefixWidth() + EURO_PREFIX_GAP;
    }
    if (withDegreeC) {
        w += measureDegreeCWidth();
    } else if (withKc) {
        w += measureKcSuffixWidth();
    }
    return w;
}

static void drawCenteredValue(int16_t col, int16_t row, const char* numberStr, Trend trend, bool withDegreeC,
                              bool withKc, bool withEuroPrefix) {
    int16_t cx = cellCenterX(col);
    int16_t y = cellTopY(row) + VALUE_Y;
    int16_t totalW = measureValueBlockWidth(numberStr, trend, withDegreeC, withKc, withEuroPrefix);
    int16_t x = cx - totalW / 2;

    epd.setTextSize(VALUE_SIZE);
    epd.setTextColor(GxEPD_BLACK);
    if (withEuroPrefix) {
        drawEuroPrefix(x, y);
        x += measureEuroPrefixWidth() + EURO_PREFIX_GAP;
    }
    epd.setCursor(x, y);
    epd.print(numberStr);
    int16_t suffixX = epd.getCursorX();
    drawTrendSuffix(suffixX, y, trend);
    int16_t afterSuffixX = suffixX + measureTrendSuffixWidth(trend);

    if (withDegreeC) {
        drawDegreeAndC(afterSuffixX, y);
    } else if (withKc) {
        drawKcSuffix(afterSuffixX, y);
    }
}

static void drawTile(int16_t col, int16_t row, const char* caption, const char* valueStr, Trend trend,
                     bool withDegreeC, bool withKc, bool withEuroPrefix = false) {
    drawCaption(col, row, caption);
    drawCenteredValue(col, row, valueStr, trend, withDegreeC, withKc, withEuroPrefix);
}

static int16_t footerBaselineY() {
    return epd.height() - FOOTER_BASELINE_FROM_BOTTOM;
}

static void drawServiceFooter(bool wifiConnected, const char* dateStr, int batteryPercent) {
    const char* date = (dateStr && dateStr[0]) ? dateStr : "--.--.----";
    int16_t textY = footerBaselineY();

    epd.setTextSize(1);
    epd.setTextColor(GxEPD_BLACK);

    char wifi[12];
    snprintf(wifi, sizeof(wifi), "WiFi: %s", wifiConnected ? "OK" : "--");
    epd.setCursor(CELL_PAD_X, textY);
    epd.print(wifi);

    int16_t dateW = measureTextWidth(date, 1);
    epd.setCursor((epd.width() - dateW) / 2, textY);
    epd.print(date);

    char bat[12];
    if (batteryPercent < 0) {
        snprintf(bat, sizeof(bat), "Bat: --");
    } else {
        snprintf(bat, sizeof(bat), "Bat: %d%%", batteryPercent);
    }
    int16_t batW = measureTextWidth(bat, 1);
    epd.setCursor(epd.width() - batW - CELL_PAD_X, textY);
    epd.print(bat);
}

bool DisplayManager::begin() {
    setupEpdPins();
    initEpd();

    _ready = true;
    Serial.printf("EPD: init OK %dx%d, driver 213_BN\n", epd.width(), epd.height());

    unsigned long startMs = millis();
    Serial.println("EPD: boot test draw");
    drawBootTest();
    Serial.printf("EPD: boot test done (%lu ms)\n", millis() - startMs);
    return true;
}

static bool priceChangedSignificantly(float current, float last, float minPct) {
    if (current <= 0) {
        return false;
    }
    if (last <= 0) {
        return true;
    }
    float pct = fabsf((current - last) / last) * 100.0f;
    return pct >= minPct;
}

static bool tempChangedSignificantly(float current, float last, float minDeltaC) {
    if (isnan(current) || current <= -100) {
        return false;
    }
    if (isnan(last)) {
        return true;
    }
    return fabsf(current - last) >= minDeltaC;
}

static bool fxChangedSignificantly(float current, float last) {
    if (current <= 0) {
        return false;
    }
    if (last <= 0) {
        return true;
    }
    return fabsf(current - last) >= EPD_FX_CHANGE_CZK;
}

static bool sp500ChangedSignificantly(float current, float last) {
    if (current <= 0) {
        return false;
    }
    if (last <= 0) {
        return true;
    }
    return fabsf(current - last) >= EPD_SP500_CHANGE_EUR;
}

static bool trendChanged(Trend current, Trend last) {
    return current != last;
}

bool DisplayManager::contentChanged(float temps[], int count, float btcPrice, float goldPrice, float sp500Price,
                                    float usdCzk, float eurCzk, bool wifiConnected, const char* dateStr,
                                    int batteryPercent) const {
    if (!_bootRefreshDone) {
        return true;
    }

    float temp = (count >= 1) ? temps[0] : NAN;
    const char* date = dateStr ? dateStr : "";

    if (wifiConnected != _lastWifiConnected || strcmp(date, _lastDate) != 0 ||
        batteryPercent != _lastBatteryPercent ||
        priceChangedSignificantly(btcPrice, _lastBtc, EPD_BTC_CHANGE_PCT) ||
        priceChangedSignificantly(goldPrice, _lastGold, EPD_GOLD_CHANGE_PCT) ||
        sp500ChangedSignificantly(sp500Price, _lastSp500) ||
        tempChangedSignificantly(temp, _lastTemp, EPD_TEMP_CHANGE_C) ||
        fxChangedSignificantly(usdCzk, _lastUsdCzk) || fxChangedSignificantly(eurCzk, _lastEurCzk)) {
        return true;
    }
    return false;
}

void DisplayManager::saveSnapshot(float temps[], int count, float btcPrice, float goldPrice, float sp500Price,
                                  float usdCzk, float eurCzk, Trend tempTrend, Trend btcTrend, Trend goldTrend,
                                  Trend sp500Trend, bool wifiConnected, const char* dateStr, int batteryPercent) {
    _lastBtc = btcPrice;
    _lastGold = goldPrice;
    _lastSp500 = sp500Price;
    _lastUsdCzk = usdCzk;
    _lastEurCzk = eurCzk;
    _lastTemp = (count >= 1) ? temps[0] : NAN;
    _lastTempTrend = tempTrend;
    _lastBtcTrend = btcTrend;
    _lastGoldTrend = goldTrend;
    _lastSp500Trend = sp500Trend;
    _lastWifiConnected = wifiConnected;
    _lastBatteryPercent = batteryPercent;
    if (dateStr) {
        strncpy(_lastDate, dateStr, sizeof(_lastDate) - 1);
        _lastDate[sizeof(_lastDate) - 1] = '\0';
    } else {
        _lastDate[0] = '\0';
    }
}

void DisplayManager::renderStatus(float temps[], int count, float btcPrice, float goldPrice, float sp500Price,
                                  float usdCzk, float eurCzk, Trend tempTrend, Trend btcTrend, Trend goldTrend,
                                  Trend sp500Trend, bool wifiConnected, const char* dateStr, int batteryPercent) {
    if (!_ready || _refreshing) {
        return;
    }

    _refreshing = true;
    unsigned long startMs = millis();
    Serial.println("EPD: refresh start");
    setupEpdSpi();

    char value[24];
    bool tempValid = count >= 1 && !isnan(temps[0]) && temps[0] > -100;

    epd.setFullWindow();
    epd.firstPage();
    do {
        epd.fillScreen(GxEPD_WHITE);

        formatUsdPrice(value, sizeof(value), btcPrice);
        drawTile(0, 0, "BITCOIN", value, btcTrend, false, false);

        formatUsdPrice(value, sizeof(value), goldPrice);
        drawTile(1, 0, "ZLATO", value, goldTrend, false, false);

        formatEurPrice(value, sizeof(value), sp500Price);
        drawTile(0, 1, "S&P 500", value, sp500Trend, false, false, true);

        formatTempNumber(value, sizeof(value), temps[0], tempValid);
        drawTile(1, 1, "TEPLOTA", value, tempTrend, true, false);

        formatCzkNumber(value, sizeof(value), usdCzk);
        drawTile(0, 2, "DOLAR", value, TREND_NONE, false, true);

        formatCzkNumber(value, sizeof(value), eurCzk);
        drawTile(1, 2, "EURO", value, TREND_NONE, false, true);

        drawServiceFooter(wifiConnected, dateStr, batteryPercent);
    } while (epd.nextPage());

    Serial.printf("EPD: refresh done (%lu ms)\n", millis() - startMs);
    if ((millis() - startMs) < 1000) {
        Serial.println("EPD: VAROVANI refresh prilis rychly - BUSY/SPI problem");
    }
    _refreshing = false;
}

void DisplayManager::renderMessage(const char* line1, const char* line2, const char* line3, const char* line4) {
    if (!_ready || _refreshing) {
        return;
    }

    _refreshing = true;
    unsigned long startMs = millis();
    Serial.println("EPD: refresh start");
    setupEpdSpi();

    const char* lines[] = {line1, line2, line3, line4};

    epd.setFullWindow();
    epd.firstPage();
    do {
        epd.fillScreen(GxEPD_WHITE);

        for (int i = 0; i < 4; i++) {
            if (lines[i]) {
                drawTile(i % 2, i / 2, "...", lines[i], TREND_NONE, false, false);
            }
        }
    } while (epd.nextPage());

    Serial.printf("EPD: refresh done (%lu ms)\n", millis() - startMs);
    _refreshing = false;
}

void DisplayManager::update(float temps[], int count, float btcPrice, float goldPrice, float sp500Price, float usdCzk,
                            float eurCzk, Trend tempTrend, Trend btcTrend, Trend goldTrend, Trend sp500Trend,
                            bool wifiConnected, const char* dateStr, int batteryPercent) {
    if (!_ready || _refreshing) {
        return;
    }

    unsigned long now = millis();
    if (_bootRefreshDone && _lastRefreshMs != 0 && (now - _lastRefreshMs) < EPD_MIN_REFRESH_MS) {
        return;
    }

    bool trendChangedFlag = trendChanged(tempTrend, _lastTempTrend) || trendChanged(btcTrend, _lastBtcTrend) ||
                            trendChanged(goldTrend, _lastGoldTrend) || trendChanged(sp500Trend, _lastSp500Trend);

    if (_bootRefreshDone &&
        !contentChanged(temps, count, btcPrice, goldPrice, sp500Price, usdCzk, eurCzk, wifiConnected, dateStr,
                        batteryPercent) &&
        !trendChangedFlag) {
        return;
    }

    renderStatus(temps, count, btcPrice, goldPrice, sp500Price, usdCzk, eurCzk, tempTrend, btcTrend, goldTrend,
                 sp500Trend, wifiConnected, dateStr, batteryPercent);
    saveSnapshot(temps, count, btcPrice, goldPrice, sp500Price, usdCzk, eurCzk, tempTrend, btcTrend, goldTrend,
                 sp500Trend, wifiConnected, dateStr, batteryPercent);
    _bootRefreshDone = true;
    _lastRefreshMs = now;
}

void DisplayManager::showWifiStatus(const char* status) {
    if (!_ready || _refreshing) {
        return;
    }

    _refreshing = true;
    Serial.println("EPD: wifi status");
    setupEpdSpi();
    epd.setFullWindow();
    epd.firstPage();
    do {
        epd.fillScreen(GxEPD_WHITE);
        drawCenteredDefaultText("WiFi", 2, epd.height() / 2 - 12);
        drawCenteredDefaultText(status, 1, epd.height() / 2 + 14);
    } while (epd.nextPage());
    _refreshing = false;
}

void DisplayManager::showMessage(const char* line1, const char* line2, const char* line3) {
    renderMessage(line1, line2, line3, nullptr);
    _bootRefreshDone = true;
    _lastRefreshMs = millis();
}
