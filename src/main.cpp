#include "config.h"
#include "display.h"
#include "network.h"
#include "temperature.h"
#include <Arduino.h>

TemperatureManager tempManager;
DisplayManager displayManager;
NetworkManager networkManager;

void setup() {
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n\n");
    Serial.println("============================");
    Serial.println("===   BITCOIN MONITOR    ===");
    Serial.println("============================");

    // Initialize display
    if (!displayManager.begin()) {
        while (1)
            ;
    }

    // Show welcome message
    displayManager.showMessage("BitcoinMonitor", "Vitejte", "jmoravec.cz");
    delay(2000);

    // Initialize temperature sensors
    tempManager.begin();

    // Show initial display
    float temps[MAX_SENSORS] = {NAN};
    float btcPrice = -1.0;
    displayManager.update(false, temps, tempManager.getSensorCount(), btcPrice);

    // Connect to WiFi
    Serial.println("Connecting to WiFi...");
    displayManager.showMessage("WiFi", "Connecting...");
    networkManager.begin();
    displayManager.showMessage("WiFi", "Connected!");
    delay(1000);
}

void loop() {
    bool online = networkManager.isConnected();
    float btcPrice = -1.0;

    // Read temperatures
    tempManager.requestTemperatures();

    float temps[MAX_SENSORS];
    bool shouldSendFlags[MAX_SENSORS];
    bool anyToSend = false;

    for (int i = 0; i < tempManager.getSensorCount(); i++) {
        temps[i] = tempManager.getTemperature(i);
        shouldSendFlags[i] = tempManager.shouldSend(temps[i], tempManager.getLastTemperature(i));

        if (shouldSendFlags[i]) {
            anyToSend = true;
        }
    }

    // Fetch BTC price (non-blocking-ish)
    if (online) {
        float p = networkManager.fetchBitcoinPrice();
        if (p > 0) btcPrice = p;
    }

    // Update display
    displayManager.update(online, temps, tempManager.getSensorCount(), btcPrice);

    // Send to server if needed
    if (anyToSend && online) {
        Serial.println("🔥 Posílám změny na server...");

        if (networkManager.sendMeasurements(temps, tempManager.getSensorCount(), shouldSendFlags)) {
            // Update last temperatures only after successful send
            for (int i = 0; i < tempManager.getSensorCount(); i++) {
                if (shouldSendFlags[i]) {
                    tempManager.updateLastTemperature(i, temps[i]);
                }
            }
        }
    }

    delay(MEASUREMENT_INTERVAL);
}
