#include "temperature.h"
#include <Arduino.h>
#include "esp32-hal-rgb-led.h"

TemperatureManager::TemperatureManager() : pendingTemp(NAN), pendingValid(false), sensorCount(0) {
    for (int i = 0; i < MAX_SENSORS; i++) {
        lastTemps[i] = NAN;
    }
}

static void releaseGpio8ForI2c() {
    if (I2C_SDA != 8 && I2C_SCL != 8) {
        return;
    }

#if defined(RGB_BUILTIN)
    neopixelWrite(RGB_BUILTIN, 0, 0, 0);
    pinMode(RGB_BUILTIN, INPUT);
#endif
    pinMode(8, INPUT);
}

static void scanI2cBus() {
    Wire.beginTransmission(0x44);
    if (Wire.endTransmission() == 0) {
        Serial.println("I2C: nalezeno 0x44 (SHT4)");
    } else {
        Serial.println("I2C: 0x44 nenalezeno (uSup: SDA=8, SCL=10 na DevKitM-1)");
    }
}

void TemperatureManager::begin() {
    releaseGpio8ForI2c();
    Wire.begin(I2C_SDA, I2C_SCL);
    Wire.setClock(100000);
    Wire.setTimeOut(50);

    scanI2cBus();

    sensorCount = 0;
    if (!sht4.begin(&Wire)) {
        Serial.println("SHT4: senzor nenalezen (ocekavana adresa 0x44)");
        return;
    }

    sht4.setPrecision(SHT4X_HIGH_PRECISION);
    sensorCount = 1;
    Serial.println("SHT4: OK");

    sensors_event_t humidity;
    sensors_event_t temp;
    if (sht4.getEvent(&humidity, &temp)) {
        Serial.printf("SHT4: prvni cteni %.1f C, %.0f %%RH\n", temp.temperature, humidity.relative_humidity);
    } else {
        Serial.println("SHT4: prvni cteni selhalo");
    }
}

void TemperatureManager::requestTemperatures() {
    pendingValid = false;
    if (sensorCount == 0) {
        return;
    }

    sensors_event_t humidity;
    sensors_event_t temp;
    if (sht4.getEvent(&humidity, &temp)) {
        pendingTemp = temp.temperature;
        pendingValid = true;
        Serial.printf("SHT4: %.1f C, %.0f %%RH\n", temp.temperature, humidity.relative_humidity);
    } else {
        Serial.println("SHT4: cteni selhalo");
    }
}

float TemperatureManager::getTemperature(int index) {
    if (index < 0 || index >= sensorCount || !pendingValid) {
        return -127.0;
    }
    return pendingTemp;
}

bool TemperatureManager::shouldSend(float newVal, float oldVal) {
    if (newVal == -127) {
        return false;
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
