#ifndef DISPLAY_H
#define DISPLAY_H

#include "config.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <Wire.h>

class DisplayManager {
  public:
    DisplayManager();
    bool begin();
    void update(bool online, float temps[], int count, float btcPrice = -1.0);
    void showMessage(const char* line1, const char* line2 = nullptr, const char* line3 = nullptr);

  private:
    Adafruit_SSD1306 display;
};

#endif
