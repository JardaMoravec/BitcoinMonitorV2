#include "battery.h"
#include "config.h"
#include <Arduino.h>

BatteryManager::BatteryManager() : _available(false) {}

void BatteryManager::begin() {
    _available = BAT_ADC_PIN >= 0;
    if (_available) {
        analogReadResolution(12);
        analogSetAttenuation(ADC_11db);
    }
}

bool BatteryManager::isAvailable() const {
    return _available;
}

float BatteryManager::readVoltage() const {
    if (!_available) {
        return -1.0f;
    }

    int raw = analogRead(BAT_ADC_PIN);
    if (raw <= 0) {
        return -1.0f;
    }

    float vAdc = (raw / 4095.0f) * 3.3f;
    return vAdc * BAT_DIVIDER;
}

int BatteryManager::getPercent() const {
    if (!_available) {
        return -1;
    }

    float v = readVoltage();
    if (v < 0) {
        return -1;
    }

    if (v <= BAT_V_MIN) {
        return 0;
    }
    if (v >= BAT_V_MAX) {
        return 100;
    }

    return (int)((v - BAT_V_MIN) / (BAT_V_MAX - BAT_V_MIN) * 100.0f + 0.5f);
}

void BatteryManager::formatStatus(char* buf, size_t len) const {
    int pct = getPercent();
    if (pct < 0) {
        snprintf(buf, len, "Bat: --");
    } else {
        snprintf(buf, len, "Bat: %d%%", pct);
    }
}
