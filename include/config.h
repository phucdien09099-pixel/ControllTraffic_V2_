
#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <ArduinoJson.h>

// HTTP api
// #define HTTP_SERVER "http://192.168.31.150:8123/api/device"
#define LED_PIN 2
// MQTT Configuration
#define MQTT_SERVER "192.168.1.7"
#define MQTT_PORT 1883
#define BUFFER_SIZE_MQTT 512

// Timing Constants
#define MQTT_RECONNECT_DELAY 5000

// Cấu hình thiết bị
#define DEVICE_NAME "TraficControll"
#define SERIAL_NUMBER "smrt123460"

/* ========= RELAY ========= */
#define RELAY1 25
#define RELAY2 26

#define TOPIC_RELAY1 "/app/relay1"
#define TOPIC_RELAY2 "/app/relay2"
#define TOPIC_RELAY "/app/#"

/* ========= RF ========= */
#define RF_D1 35
#define RF_D0 34

/* ========= SIM ========= */
#define SIM_RX 27
#define SIM_TX 14
#define MODEM_PWRKEY 12
#define MODEM_RSKEY 13
/* ========= AT COMMAND SIM ========= */
#define TINY_GSM_MODEM_SIM800
// WatchDog TLP5010
#define WD_RESET 21

// WIFI
#define AP_SSID "Smart Trafic"
#define AP_PASS ""
#define RECONNECT_INTERVAL 5000 // 5 giây
#define WIFI_CONNECT_TIMEOUT 10000
#define MAX_STA_FAIL 1

// reset
#define BOOT_BUTTON_PIN 16
#define HOLD_TIME 3000

#endif