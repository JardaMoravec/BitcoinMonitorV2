#include "network.h"

NetworkManager::NetworkManager() {
}

void NetworkManager::begin() {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    while (WiFi.status() != WL_CONNECTED) {
        delay(WIFI_RETRY_DELAY);
        Serial.print(".");
    }

    Serial.println("\nConnected!");
    httpsClient.setInsecure();
}

bool NetworkManager::isConnected() {
    return WiFi.status() == WL_CONNECTED;
}

bool NetworkManager::sendMeasurements(float temps[], int count, bool shouldSendFlags[]) {
    if (!httpsClient.connect(SERVER_HOST, SERVER_PORT)) {
        Serial.println("Connection failed");
        return false;
    }

    String json = "[";
    bool first = true;

    for (int i = 0; i < count; i++) {
        if (!shouldSendFlags[i]) {
            continue;
        }

        if (!first) {
            json += ",";
        }
        first = false;

        json += "{\"token\":\"";
        json += SENSOR_TOKENS[i];
        json += "\",\"temperature\":";
        json += String(temps[i], 2);
        json += "}";
    }

    json += "]";

    httpsClient.println("POST /measurements HTTP/1.1");
    httpsClient.println("Host: " + String(SERVER_HOST));
    httpsClient.println("Content-Type: application/json");
    httpsClient.print("Content-Length: ");
    httpsClient.println(json.length());
    httpsClient.println("Connection: close");
    httpsClient.println();
    httpsClient.println(json);

    Serial.println("Poslány změny na server.");
    return true;
}

float NetworkManager::fetchBitcoinPrice() {
    const char* host = "api.coingecko.com";
    const int port = 443;
    const char* path = "/api/v3/simple/price?ids=bitcoin&vs_currencies=usd";

    if (!httpsClient.connect(host, port)) {
        Serial.println("Bitcoin API connection failed");
        return -1.0;
    }

    httpsClient.print(String("GET ") + path + " HTTP/1.1\r\n");
    httpsClient.print(String("Host: ") + host + "\r\n");
    httpsClient.print("User-Agent: ESP\r\n");
    httpsClient.print("Connection: close\r\n\r\n");

    unsigned long timeout = millis();
    while (httpsClient.available() == 0) {
        if (millis() - timeout > 5000) {
            Serial.println("Client Timeout");
            httpsClient.stop();
            return -1.0;
        }
        delay(10);
    }

    // Read all response
    String response;
    while (httpsClient.available()) {
        response += httpsClient.readString();
    }
    httpsClient.stop();

    // Find start of JSON body
    int jsonStart = response.indexOf("{\n");
    if (jsonStart == -1) {
        jsonStart = response.indexOf('{');
    }
    if (jsonStart == -1) {
        Serial.println("No JSON in response");
        return -1.0;
    }

    String body = response.substring(jsonStart);

    int idx = body.indexOf("\"usd\":");
    if (idx == -1) {
        Serial.println("USD not found in JSON");
        return -1.0;
    }

    idx += 6; // move past "usd":
    // extract number
    int endIdx = idx;
    while (endIdx < body.length() && (isDigit(body[endIdx]) || body[endIdx] == '.' )) endIdx++;
    String numStr = body.substring(idx, endIdx);
    numStr.trim();
    float price = numStr.toFloat();
    return price;
}
