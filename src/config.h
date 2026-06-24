#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

// WiFi credentials
#define WIFI_SSID "JMHome"
#define WIFI_PASSWORD "84d1f54K95x"

// Server settings (mereni teploty)
#define SERVER_HOST "thermarium.jmoravec.cz"
#define SERVER_PORT 443

// ESP32-C3-DevKitM-1 + uSup SHT40
// I2C: SDA=8, SCL=10 (LaskaKit C3-LPKit v2 / microESPswitch)
// POZOR: GPIO8 = onboard RGB LED na DevKitM-1, pred I2C se musi uvolnit
// EPD SPI: RST=3, DC=4, CS=5, SCK=6, MOSI=7 -> s I2C (8,10) nekoliduje
// Alternativa pokud I2C nefunguje: SDA=20, SCL=21 (prepinout uSup kablu)
#define I2C_SDA 8
#define I2C_SCL 10

// Driver: WeAct 2.13" DEPG0213BN (SSD1680 122x250)
// Alternativa pokud nefunguje: GxEPD2_213_B74
// BUSY na pinu 0 nefunguje spolehlive -> -1 = casove cekani
#define EPD_BUSY (-1)
#define EPD_REFRESH_MS 5000
#define EPD_RST 3
#define EPD_DC 4
#define EPD_CS 5
#define EPD_SCK 6
#define EPD_MOSI 7

#define MAX_SENSORS 1
#define TEMP_CHANGE_THRESHOLD 0.2
#define TEMP_MAX_CHANGE 20.0

// Timing
#define READ_INTERVAL_MS 60000
#define LOOP_INTERVAL_MS 2000
#define WIFI_RETRY_DELAY 300

// B/W panel: full refresh ~2-3 s, partial mozny; aktualizace po minute pri zmene
#define EPD_MIN_REFRESH_MS READ_INTERVAL_MS
#define EPD_BTC_CHANGE_PCT 0.5f
#define EPD_GOLD_CHANGE_PCT 0.5f
#define EPD_SP500_CHANGE_PCT 0.5f
#define EPD_SP500_CHANGE_EUR 0.01f
#define EPD_TEMP_CHANGE_C 0.2f
#define EPD_FX_CHANGE_CZK 0.01f

// S&P 500: Vanguard VUSD (USD) -> zobrazeni v EUR pres kurz CNB
#define SP500_YAHOO_SYMBOL "VUSD.L"
#define SP500_YAHOO_FALLBACK "VOO"
#define SP500_MIN_PRICE 50.0f

// Baterie pres delic napeti na ADC (-1 = zatim nepripojeno)
#define BAT_ADC_PIN (-1)
#define BAT_DIVIDER 2.0f
#define BAT_V_MIN 3.20f
#define BAT_V_MAX 4.20f

extern const char *SENSOR_TOKENS[MAX_SENSORS];

#endif
