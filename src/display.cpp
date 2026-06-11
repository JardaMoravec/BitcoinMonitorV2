#include "display.h"

DisplayManager::DisplayManager()
    : display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1) {
}

bool DisplayManager::begin() {
    Serial.println("Inicializace displeje...");

    Wire.begin(I2C_SDA, I2C_SCL);
    Serial.print("I2C piny: SDA=GPIO");
    Serial.print(I2C_SDA);
    Serial.print(", SCL=GPIO");
    Serial.println(I2C_SCL);

    // Scan I2C bus
    Serial.println("Skenuji I2C...");
    byte count = 0;
    for (byte i = 8; i < 120; i++) {
        Wire.beginTransmission(i);
        if (Wire.endTransmission() == 0) {
            Serial.print("Nalezeno na 0x");
            Serial.println(i, HEX);
            count++;
        }
    }

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        Serial.println("OLED init FAILED");
        return false;
    }

    display.cp437(true); // povolit CP437, aby se zobrazil znak °
    Serial.println("OLED init OK!");

    return true;
}

void DisplayManager::update(bool online, float temps[], int count, float btcPrice) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    // Status Online / Offline
    display.setTextSize(2);
    display.setCursor(0, 0);
    display.println(online ? "ONLINE" : "OFFLINE");

    if (count == 1) {
        display.setTextSize(3);
        display.setCursor(0, 28);
        if (!isnan(temps[0]) && temps[0] > -100) {
            display.print(temps[0], 1);
            display.write((uint8_t)248); // °
            display.print("C");
        } else {
            display.print("--.-");
            display.write((uint8_t)248);
            display.print("C");
        }
        // Show BTC price on bottom line
        display.setTextSize(1);
        display.setCursor(0, 56);
        if (btcPrice > 0) {
            display.print("BTC: $");
            display.print(btcPrice, 2);
        } else {
            display.print("BTC: --");
        }
    } else {
        display.setTextSize(2);
        display.setCursor(0, 22);
        if (count > 0 && !isnan(temps[0]) && temps[0] > -100) {
            display.print(temps[0], 1);
            display.write((uint8_t)248);
            display.print("C");
        } else {
            display.print("--.-");
            display.write((uint8_t)248);
            display.print("C");
        }

        display.setCursor(0, 44);
        if (count > 1 && !isnan(temps[1]) && temps[1] > -100) {
            display.print(temps[1], 1);
            display.write((uint8_t)248);
            display.print("C");
        } else {
            display.print("--.-");
            display.write((uint8_t)248);
            display.print("C");
        }
    }

        // Also show BTC price if available
        display.setTextSize(1);
        display.setCursor(80, 44);
        if (btcPrice > 0) {
            display.print("BTC:$");
            display.print(btcPrice, 0);
        }

        display.display();
}

void DisplayManager::showMessage(const char* line1, const char* line2, const char* line3) {
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    
    if (line1) {
        display.println(line1);
    }
    if (line2) {
        display.println(line2);
    }
    if (line3) {
        display.println(line3);
    }
    
    display.display();
}
