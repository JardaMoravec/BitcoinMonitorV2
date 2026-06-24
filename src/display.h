#ifndef DISPLAY_H
#define DISPLAY_H

#include "config.h"
#include "trend.h"
#include <Arduino.h>

class DisplayManager {
  public:
    DisplayManager();
    bool begin();
    bool isReady() const { return _ready; }
    bool isRefreshing() const { return _refreshing; }
    void update(float temps[], int count, float btcPrice, float goldPrice, float sp500Price, float usdCzk, float eurCzk,
                Trend tempTrend, Trend btcTrend, Trend goldTrend, Trend sp500Trend, bool wifiConnected,
                const char* dateStr, int batteryPercent);
    void showWifiStatus(const char* status);
    void showMessage(const char* line1, const char* line2 = nullptr, const char* line3 = nullptr);

  private:
    bool contentChanged(float temps[], int count, float btcPrice, float goldPrice, float sp500Price, float usdCzk,
                        float eurCzk, bool wifiConnected, const char* dateStr, int batteryPercent) const;
    void renderStatus(float temps[], int count, float btcPrice, float goldPrice, float sp500Price, float usdCzk,
                      float eurCzk, Trend tempTrend, Trend btcTrend, Trend goldTrend, Trend sp500Trend,
                      bool wifiConnected, const char* dateStr, int batteryPercent);
    void renderMessage(const char* line1, const char* line2, const char* line3, const char* line4);
    void saveSnapshot(float temps[], int count, float btcPrice, float goldPrice, float sp500Price, float usdCzk,
                      float eurCzk, Trend tempTrend, Trend btcTrend, Trend goldTrend, Trend sp500Trend,
                      bool wifiConnected, const char* dateStr, int batteryPercent);

    bool _ready;
    bool _refreshing;
    bool _bootRefreshDone;
    unsigned long _lastRefreshMs;
    float _lastBtc;
    float _lastGold;
    float _lastSp500;
    float _lastUsdCzk;
    float _lastEurCzk;
    float _lastTemp;
    Trend _lastTempTrend;
    Trend _lastBtcTrend;
    Trend _lastGoldTrend;
    Trend _lastSp500Trend;
    bool _lastWifiConnected;
    char _lastDate[12];
    int _lastBatteryPercent;
};

#endif
