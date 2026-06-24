#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#include "config.h"
#include <Adafruit_SHT4x.h>
#include <Arduino.h>
#include <Wire.h>

class TemperatureManager {
  public:
    TemperatureManager();
    void begin();
    void requestTemperatures();
    float getTemperature(int index);
    int getSensorCount() const { return sensorCount; }
    bool shouldSend(float newVal, float oldVal);
    void updateLastTemperature(int index, float temp);
    float getLastTemperature(int index) const { return lastTemps[index]; }

  private:
    Adafruit_SHT4x sht4;
    float lastTemps[MAX_SENSORS];
    float pendingTemp;
    bool pendingValid;
    int sensorCount;
};

#endif
