#ifndef CONFIG_H
#define CONFIG_H

// WiFi credentials
#define WIFI_SSID "JMHome"
#define WIFI_PASSWORD "84d1f54K95x"

// Server settings
#define SERVER_HOST "thermarium.jmoravec.cz"
#define SERVER_PORT 443

// Hardware pins
#define ONE_WIRE_BUS 5
#define I2C_SDA 12 // GPIO12 (D6) - IDEASPARK ESP8266
#define I2C_SCL 14 // GPIO14 (D5) - IDEASPARK ESP8266

// Display settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

// Sensor settings
#define MAX_SENSORS 1
#define TEMP_CHANGE_THRESHOLD 0.2
#define TEMP_MAX_CHANGE 20.0

// Timing
#define MEASUREMENT_INTERVAL 2000
#define WIFI_RETRY_DELAY 300

// Sensor tokens
extern const char *SENSOR_TOKENS[MAX_SENSORS];

#endif
