#ifndef BATTERY_H
#define BATTERY_H

#include <Arduino.h>
#include <stdint.h>

class BatteryManager {
  public:
    BatteryManager();
    void begin();
    bool isAvailable() const;
    int getPercent() const;
    void formatStatus(char* buf, size_t len) const;

  private:
    float readVoltage() const;

    bool _available;
};

#endif
