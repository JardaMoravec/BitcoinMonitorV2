#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#include "config.h"
#include <Arduino.h>
#include <DallasTemperature.h>
#include <OneWire.h>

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
    OneWire oneWire;
    DallasTemperature sensors;
    DeviceAddress tempDevices[MAX_SENSORS];
    float lastTemps[MAX_SENSORS];
    int sensorCount;
};

#endif
