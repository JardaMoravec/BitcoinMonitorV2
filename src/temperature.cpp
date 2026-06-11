#include "temperature.h"

TemperatureManager::TemperatureManager()
    : oneWire(ONE_WIRE_BUS), sensors(&oneWire), sensorCount(0) {
    for (int i = 0; i < MAX_SENSORS; i++) {
        lastTemps[i] = NAN;
    }
}

void TemperatureManager::begin() {
    sensors.begin();
    sensorCount = sensors.getDeviceCount();
    if (sensorCount > MAX_SENSORS) {
        sensorCount = MAX_SENSORS;
    }

    for (int i = 0; i < sensorCount; i++) {
        if (!sensors.getAddress(tempDevices[i], i)) {
            Serial.println("Senzor nenalezen");
        }
    }
}

void TemperatureManager::requestTemperatures() {
    sensors.requestTemperatures();
}

float TemperatureManager::getTemperature(int index) {
    if (index >= 0 && index < sensorCount) {
        return sensors.getTempC(tempDevices[index]);
    }
    return -127.0;
}

bool TemperatureManager::shouldSend(float newVal, float oldVal) {
    if (newVal == -127) {
        return false; // chyba senzoru
    }
    if (isnan(oldVal)) {
        return true;
    }
    if (fabs(newVal - oldVal) > TEMP_MAX_CHANGE) {
        return false;
    }
    return fabs(newVal - oldVal) > TEMP_CHANGE_THRESHOLD;
}

void TemperatureManager::updateLastTemperature(int index, float temp) {
    if (index >= 0 && index < MAX_SENSORS) {
        lastTemps[index] = temp;
    }
}
