#include "battery.h"
#include "config.h"
#include "display.h"
#include "network.h"
#include "temperature.h"
#include "trend.h"
#include <Arduino.h>

TemperatureManager tempManager;
DisplayManager displayManager;
NetworkManager networkManager;
BatteryManager batteryManager;

static float temps[MAX_SENSORS];
static float btcPrice = -1.0f;
static float goldPrice = -1.0f;
static float sp500Price = -1.0f;
static float usdCzk = -1.0f;
static float eurCzk = -1.0f;
static unsigned long lastReadMs = 0;

static ValueHistory btcHistory;
static ValueHistory goldHistory;
static ValueHistory sp500History;
static ValueHistory tempHistory;

static Trend tempTrend = TREND_NONE;
static Trend btcTrend = TREND_NONE;
static Trend goldTrend = TREND_NONE;
static Trend sp500Trend = TREND_NONE;

void setup() {
    Serial.begin(115200);
    delay(500);

    for (int i = 0; i < MAX_SENSORS; i++) {
        temps[i] = NAN;
    }

    displayManager.begin();
    tempManager.begin();
    batteryManager.begin();
    displayManager.showWifiStatus("Pripojovani...");
    Serial.println("WiFi: connecting...");
    networkManager.begin();
    Serial.println("WiFi: done");
}

void loop() {
    bool shouldRead = lastReadMs == 0 || (millis() - lastReadMs >= READ_INTERVAL_MS);

    if (shouldRead) {
        lastReadMs = millis();
        tempManager.requestTemperatures();

        bool shouldSendFlags[MAX_SENSORS];
        bool anyToSend = false;

        for (int i = 0; i < tempManager.getSensorCount(); i++) {
            temps[i] = tempManager.getTemperature(i);
            shouldSendFlags[i] = tempManager.shouldSend(temps[i], tempManager.getLastTemperature(i));
            if (shouldSendFlags[i]) {
                anyToSend = true;
            }
        }

        if (tempManager.getSensorCount() >= 1 && !isnan(temps[0]) && temps[0] > -100) {
            tempTrend = tempHistory.getTrend(temps[0]);
            tempHistory.push(temps[0]);
        } else {
            tempTrend = TREND_NONE;
        }

        if (networkManager.isConnected()) {
            float p = networkManager.fetchBitcoinPrice();
            if (p > 0) {
                btcTrend = btcHistory.getTrend(p);
                btcHistory.push(p);
                btcPrice = p;
            } else {
                btcTrend = TREND_NONE;
            }

            p = networkManager.fetchGoldPrice();
            if (p > 0) {
                goldTrend = goldHistory.getTrend(p);
                goldHistory.push(p);
                goldPrice = p;
            } else {
                goldTrend = TREND_NONE;
            }

            float usd = -1.0f;
            float eur = -1.0f;
            if (networkManager.fetchCnbRates(usd, eur)) {
                usdCzk = usd;
                eurCzk = eur;
            }

            float sp500Usd = networkManager.fetchSp500Price();
            if (sp500Usd > 0 && usdCzk > 0 && eurCzk > 0) {
                float sp500Eur = sp500Usd * usdCzk / eurCzk;
                sp500Trend = sp500History.getTrend(sp500Eur);
                sp500History.push(sp500Eur);
                sp500Price = sp500Eur;
            } else if (sp500Usd > 0) {
                sp500Trend = TREND_NONE;
            } else {
                sp500Trend = TREND_NONE;
            }
        }

        char dateBuf[12];
        networkManager.formatDate(dateBuf, sizeof(dateBuf));

        displayManager.update(temps, tempManager.getSensorCount(), btcPrice, goldPrice, sp500Price, usdCzk, eurCzk,
                              tempTrend, btcTrend, goldTrend, sp500Trend, networkManager.isConnected(), dateBuf,
                              batteryManager.getPercent());

        Serial.printf("BTC: %.0f  Gold: %.0f  S&P: %.2f Eur  USD: %.3f  EUR: %.3f",
                      btcPrice > 0 ? btcPrice : 0.0f, goldPrice > 0 ? goldPrice : 0.0f,
                      sp500Price > 0 ? sp500Price : 0.0f, usdCzk > 0 ? usdCzk : 0.0f,
                      eurCzk > 0 ? eurCzk : 0.0f);
        if (tempManager.getSensorCount() == 0) {
            Serial.print("  Temp: -- (senzor nenalezen, I2C SDA=8 SCL=10)");
        } else if (temps[0] <= -100.0f) {
            Serial.print("  Temp: -- (chyba cteni)");
        } else {
            Serial.printf("  Temp: %.1f C", temps[0]);
        }
        Serial.println();

        if (anyToSend && networkManager.isConnected()) {
            if (networkManager.sendMeasurements(temps, tempManager.getSensorCount(), shouldSendFlags)) {
                for (int i = 0; i < tempManager.getSensorCount(); i++) {
                    if (shouldSendFlags[i]) {
                        tempManager.updateLastTemperature(i, temps[i]);
                    }
                }
            }
        }
    }

    delay(LOOP_INTERVAL_MS);
}
