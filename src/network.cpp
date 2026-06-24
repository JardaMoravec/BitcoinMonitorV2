#include "network.h"
#include <time.h>

NetworkManager::NetworkManager() {
}

void NetworkManager::begin() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    httpsClient.setInsecure();

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
        delay(WIFI_RETRY_DELAY);
    }

    Serial.println(WiFi.status() == WL_CONNECTED ? "WiFi OK" : "WiFi timeout");

    if (WiFi.status() == WL_CONNECTED) {
        syncTime();
    }
}

void NetworkManager::syncTime() {
    setenv("TZ", "CET-1CEST-2,M3.5.0/2,M10.5.0/3", 1);
    tzset();
    configTime(0, 0, "pool.ntp.org");

    struct tm timeinfo;
    for (int i = 0; i < 20; i++) {
        if (getLocalTime(&timeinfo)) {
            Serial.println("NTP: cas synchronizovan");
            return;
        }
        delay(500);
    }
    Serial.println("NTP: timeout");
}

bool NetworkManager::formatDate(char* buf, size_t len) const {
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        snprintf(buf, len, "--.--.----");
        return false;
    }
    snprintf(buf, len, "%02d.%02d.%04d", timeinfo.tm_mday, timeinfo.tm_mon + 1, timeinfo.tm_year + 1900);
    return true;
}

bool NetworkManager::isConnected() {
    return WiFi.status() == WL_CONNECTED;
}

bool NetworkManager::httpsGet(const char* host, int port, const char* path, String& body) {
    httpsClient.stop();
    delay(10);

    if (!httpsClient.connect(host, port)) {
        return false;
    }

    httpsClient.printf("GET %s HTTP/1.1\r\n", path);
    httpsClient.printf("Host: %s\r\n", host);
    httpsClient.print("User-Agent: BitcoinMonitor/1.0\r\n");
    httpsClient.print("Connection: close\r\n\r\n");

    unsigned long timeout = millis();
    while (!httpsClient.available()) {
        if (millis() - timeout > 10000) {
            httpsClient.stop();
            return false;
        }
        delay(10);
    }

    while (httpsClient.connected()) {
        String line = httpsClient.readStringUntil('\n');
        if (line.length() <= 1) {
            break;
        }
    }

    body = "";
    timeout = millis();
    while (httpsClient.connected() || httpsClient.available()) {
        while (httpsClient.available()) {
            body += (char)httpsClient.read();
        }
        if (millis() - timeout > 5000) {
            break;
        }
        delay(1);
    }

    httpsClient.stop();
    return body.length() > 0;
}

float NetworkManager::parseJsonNumber(const String& body, const char* key, int searchFrom) {
    String pattern = String("\"") + key + "\"";
    int keyPos = body.indexOf(pattern, searchFrom);
    if (keyPos < 0) {
        return -1.0f;
    }

    int idx = body.indexOf(':', keyPos + pattern.length());
    if (idx < 0) {
        return -1.0f;
    }
    idx++;

    while (idx < (int)body.length() && (body[idx] == ' ' || body[idx] == '\t')) {
        idx++;
    }
    if (idx < (int)body.length() && body[idx] == '"') {
        idx++;
    }

    int endIdx = idx;
    while (endIdx < (int)body.length() &&
           (isdigit(body[endIdx]) || body[endIdx] == '.' || body[endIdx] == '-' || body[endIdx] == 'e' ||
            body[endIdx] == 'E' || body[endIdx] == '+')) {
        endIdx++;
    }

    if (endIdx == idx) {
        return -1.0f;
    }

    return body.substring(idx, endIdx).toFloat();
}

bool NetworkManager::sendMeasurements(float temps[], int count, bool shouldSendFlags[]) {
    httpsClient.stop();
    delay(10);

    if (!httpsClient.connect(SERVER_HOST, SERVER_PORT)) {
        return false;
    }

    String json = "[";
    bool first = true;

    for (int i = 0; i < count; i++) {
        if (!shouldSendFlags[i]) {
            continue;
        }

        if (!first) {
            json += ",";
        }
        first = false;

        json += "{\"token\":\"";
        json += SENSOR_TOKENS[i];
        json += "\",\"temperature\":";
        json += String(temps[i], 2);
        json += "}";
    }

    json += "]";

    httpsClient.println("POST /measurements HTTP/1.1");
    httpsClient.println("Host: " + String(SERVER_HOST));
    httpsClient.println("Content-Type: application/json");
    httpsClient.print("Content-Length: ");
    httpsClient.println(json.length());
    httpsClient.println("Connection: close");
    httpsClient.println();
    httpsClient.println(json);

    httpsClient.stop();
    return true;
}

float NetworkManager::fetchPriceFrom(const char* host, const char* path, const char* key) {
    String body;
    if (!httpsGet(host, 443, path, body)) {
        return -1.0f;
    }
    float price = parseJsonNumber(body, key);
    return price > 0 ? price : -1.0f;
}

float NetworkManager::fetchBitcoinPrice() {
    float price = fetchPriceFrom("api.binance.com", "/api/v3/ticker/price?symbol=BTCUSDT", "price");
    if (price > 0) {
        return price;
    }
    return fetchPriceFrom("api.coingecko.com", "/api/v3/simple/price?ids=bitcoin&vs_currencies=usd", "usd");
}

float NetworkManager::fetchGoldPrice() {
    float price = fetchPriceFrom("api.binance.com", "/api/v3/ticker/price?symbol=PAXGUSDT", "price");
    if (price > 0) {
        return price;
    }
    return fetchPriceFrom("api.coingecko.com", "/api/v3/simple/price?ids=pax-gold&vs_currencies=usd", "usd");
}

float NetworkManager::parseCnbRate(const String& body, const char* currencyCode) {
    String marker = String("\"currencyCode\":\"") + currencyCode + "\"";
    int pos = body.indexOf(marker);
    if (pos < 0) {
        return -1.0f;
    }

    int objStart = body.lastIndexOf('{', pos);
    int objEnd = body.indexOf('}', pos);
    if (objStart < 0 || objEnd <= objStart) {
        return -1.0f;
    }

    String obj = body.substring(objStart, objEnd + 1);
    float rate = parseJsonNumber(obj, "rate", 0);
    float amount = parseJsonNumber(obj, "amount", 0);
    if (rate <= 0) {
        return -1.0f;
    }
    if (amount <= 0) {
        amount = 1.0f;
    }
    return rate / amount;
}

bool NetworkManager::fetchCnbRates(float& usdCzk, float& eurCzk) {
    usdCzk = -1.0f;
    eurCzk = -1.0f;

    String body;
    if (!httpsGet("api.cnb.cz", 443, "/cnbapi/exrates/daily", body)) {
        Serial.println("CNB: request failed");
        return false;
    }

    usdCzk = parseCnbRate(body, "USD");
    eurCzk = parseCnbRate(body, "EUR");

    if (usdCzk > 0 && eurCzk > 0) {
        Serial.printf("CNB: USD %.3f  EUR %.3f\n", usdCzk, eurCzk);
        return true;
    }

    Serial.println("CNB: parse failed");
    return false;
}

float NetworkManager::parseYahooChartPrice(const String& body, float minPrice) {
    int metaKey = body.indexOf("\"meta\":{");
    if (metaKey < 0) {
        return -1.0f;
    }

    int start = metaKey + 7;
    int depth = 0;
    int end = start;
    for (; end < (int)body.length(); end++) {
        if (body[end] == '{') {
            depth++;
        } else if (body[end] == '}') {
            depth--;
            if (depth == 0) {
                break;
            }
        }
    }

    if (depth != 0) {
        return -1.0f;
    }

    String meta = body.substring(start, end + 1);
    const char* keys[] = {"regularMarketPrice", "chartPreviousClose", "previousClose"};
    for (int i = 0; i < 3; i++) {
        float price = parseJsonNumber(meta, keys[i], 0);
        if (price > minPrice) {
            return price;
        }
    }
    return -1.0f;
}

float NetworkManager::fetchSp500Price() {
    const char* sources[] = {SP500_YAHOO_SYMBOL, SP500_YAHOO_FALLBACK};
    const char* labels[] = {"Vanguard VUSD", "Vanguard VOO"};

    for (int i = 0; i < 2; i++) {
        String path = String("/v8/finance/chart/") + sources[i] + "?interval=1d&range=1d";
        String body;
        if (!httpsGet("query1.finance.yahoo.com", 443, path.c_str(), body)) {
            continue;
        }

        float price = parseYahooChartPrice(body, SP500_MIN_PRICE);
        if (price > SP500_MIN_PRICE) {
            Serial.printf("S&P500: %.2f (%s)\n", price, labels[i]);
            return price;
        }
    }

    Serial.println("S&P500: fetch failed");
    return -1.0f;
}
