#ifndef NETWORK_H
#define NETWORK_H

#include "config.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

class NetworkManager {
  public:
    NetworkManager();
    void begin();
    bool isConnected();
    void syncTime();
    bool formatDate(char* buf, size_t len) const;
    bool sendMeasurements(float temps[], int count, bool shouldSendFlags[]);
    float fetchBitcoinPrice();
    float fetchGoldPrice();
    float fetchSp500Price();
    bool fetchCnbRates(float& usdCzk, float& eurCzk);

  private:
    bool httpsGet(const char* host, int port, const char* path, String& body);
    float fetchPriceFrom(const char* host, const char* path, const char* key);
    static float parseJsonNumber(const String& body, const char* key, int searchFrom = 0);
    static float parseCnbRate(const String& body, const char* currencyCode);
    static float parseYahooChartPrice(const String& body, float minPrice);

    WiFiClientSecure httpsClient;
};

#endif
