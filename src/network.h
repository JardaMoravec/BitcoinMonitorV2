#ifndef NETWORK_H
#define NETWORK_H

#include "config.h"
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>

class NetworkManager {
  public:
    NetworkManager();
    void begin();
    bool isConnected();
    bool sendMeasurements(float temps[], int count, bool shouldSendFlags[]);
    float fetchBitcoinPrice();

  private:
    WiFiClientSecure httpsClient;
};

#endif
