#include <Arduino.h>

#include "EC800G.h"
#include "ConfigStorage.h"
#include "RtcManager.h"
#include "RelayManager.h"
#include "RFManager.h"
#include "TLP5010.h"
#include "TrafficCalculator.h"

#include "MQTTClient.h"
#include <WiFi.h>
WiFiClient wifi;
MQTTClient mqttClient(wifi);
char topic[64];

HardwareSerial SerialAT(1);
// EC800G modem(&SerialAT, "internet");
ConfigStorage config;
RtcManager rtcManager;
RelayManager relay;
RFManager rf;
TrafficCalculator tr;
TLP5010 wdt(WD_RESET);

int prev1 = LOW, prev2 = LOW;

char confTopic[64], relay1Topic[32], relay2Topic[32];

// --- decleare
void checkSchedule();

// temp
void mqttCallback(char *topic, byte *payload, unsigned int length);

// ---------- Callbacks ----------
// void mqttCallback(const char *topic, const char *payload)
// {
//   // LogReconize("MQTT", payload);
//   if (strcmp(topic, confTopic) == 0)
//   {
//     StaticJsonDocument<512> doc;
//     StaticJsonDocument<512> inner;

//     // ===== parse lớp ngoài =====
//     DeserializationError err = deserializeJson(doc, payload);
//     if (err)
//     {
//       Serial.print("Parse 1 failed: ");
//       Serial.println(err.c_str());
//       return;
//     }

//     JsonDocument *data = &doc;

//     // ===== nếu payload là string JSON thì parse tiếp =====
//     if (doc.is<const char *>())
//     {
//       const char *jsonStr = doc.as<const char *>();

//       DeserializationError err2 = deserializeJson(inner, jsonStr);
//       if (err2)
//       {
//         Serial.print("Parse 2 failed: ");
//         Serial.println(err2.c_str());
//         return;
//       }

//       data = &inner;
//     }

//     // ===== đọc dữ liệu =====
//     int offset = (*data)["offset"] | 0;
//     int g = (*data)["g"] | 10;
//     int r = (*data)["r"] | 20;
//     int cycle = (*data)["cycle"] | 30;
//     const char *mode = (*data)["mode"] | "LOCAL";
//     // Serial.println(offset);

//     LogReconize("MQTT", "Mode:" + String(mode));
//     // ===== tránh chia cho 0 =====
//     if (cycle <= 0)
//       cycle = 30;

//     // ===== xử lý mode =====
//     if (strcmp(mode, "LOCAL") == 0)
//     {
//       config.setOffset(offset);
//       config.setGreen(g);
//       config.setRed(r);
//       config.setCycle(cycle);
//     }

//     tr.setTrafficCalculator(offset, g, r, cycle, mode);
//   }
// }
// ---------- Tasks ----------
// void handleInternet(void *pv)
// {
//   for (;;)
//   {
//     LogReconize("MODEM", "Check connection");
//     modem.ensureNetwork();
//     vTaskDelay(5000 / portTICK_PERIOD_MS);
//   }
// }

// void handleMQTT(void *pv)
// {
//   for (;;)
//   {
//     // modem.ensureNetwork();
//     if (!modem.isMQTTConnected())
//     {
//       if (modem.mqttOpen(MQTT_SERVER, MQTT_PORT))
//       {
//         modem.mqttConnect(SERIAL_NUMBER);
//         modem.mqttSubscribe(confTopic);
//       }
//     }
//     modem.mqttLoop();
//     vTaskDelay(100 / portTICK_PERIOD_MS);
//   }
// }

void handleRF(void *pv)
{
  for (;;)
  {
    rf.readRF();
    int r1 = rf.getRF1();
    int r2 = rf.getRF2();

    if (r1 == HIGH && prev1 == LOW)
    {
      relay.setRelay1(true);
      relay.setRelay2(false);
      // modem.mqttPublish(relay1Topic, relay.getRelay1() ? "true" : "false", true);
      // modem.mqttPublish(relay2Topic, relay.getRelay2() ? "true" : "false", true);
      LogReconize("RF", "Relay 1");
    }
    if (r2 == HIGH && prev2 == LOW)
    {
      relay.setRelay1(false);
      relay.setRelay2(true);
      // modem.mqttPublish(relay1Topic, relay.getRelay1() ? "true" : "false", true);
      // modem.mqttPublish(relay2Topic, relay.getRelay2() ? "true" : "false", true);
      LogReconize("RF", "Relay 2");
    }

    prev1 = r1;
    prev2 = r2;
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

void handleCheckSchedule(void *pvParameter)
{
  // 🌟 SỬA LỖI 1: Mang biến này ra KHỎI vòng lặp
  unsigned long lastLogTime = 0; 

  while (1)
  {
    if (rtcManager.isReady())
    {
      // 1. Xử lý in Log mỗi giây
      if (millis() - lastLogTime >= 1000) {
        lastLogTime = millis(); // 🌟 SỬA LỖI 2: Cập nhật lại mốc thời gian
        
        String timeStr = rtcManager.getDateTimeString();
        if (timeStr.length() > 0)
        {
          LogReconize("Time", timeStr);
        }
      }
      
      // 2. 🌟 SỬA LỖI 3: Chỉ gọi tính toán 1 lần duy nhất ở đây
      checkSchedule(); 
    }
    
    // 3. 🌟 SỬA LỖI 4: Giảm xuống 50ms để bắt dính khoảnh khắc đổi giây
    vTaskDelay(50 / portTICK_RATE_MS); 
  }
}
void handleHeartbeatLED(void *pv)
{
  bool state = false;

  pinMode(LED_PIN, OUTPUT);

  while (1)
  {
    state = !state;
    digitalWrite(LED_PIN, state);
    wdt.resetWatchDog();
    LogReconize("DEVICE", SERIAL_NUMBER);
    vTaskDelay(1000 / portTICK_RATE_MS); // 1 giây
  }
}
void handleHeartBeatMqtt(void *pvParameter)
{
  while (1)
  {
    mqttClient.publish(topic, "true", false);
    vTaskDelay(15000 / portTICK_RATE_MS); // 15s gửi 1 lần
  }
}
void handleMqttToServer(void *pvParameter)
{
  static unsigned long lastReconnect = 0;

  while (1)
  {
    // if (gsm.isConnected() && gsm.hasInternet())
    // {
    if (!mqttClient.isConnect())
    {
      if (millis() - lastReconnect > 5000)
      {
        lastReconnect = millis();
        Serial.println("Trying to connect MQTT...");
        mqttClient.connect();

        mqttClient.subscribe(confTopic);
      }
    }
    else
    {
      mqttClient.loop();
    }
    // }

    vTaskDelay(100 / portTICK_PERIOD_MS);
  }
}
// ---------- Setup ----------
void setup()
{

  Serial.begin(115200);
  SerialAT.begin(115200, SERIAL_8N1, SIM_RX, SIM_TX);
  // modem.begin();
  // modem.setCallback(mqttCallback);

  // temp
  WiFi.mode(WIFI_STA);
  WiFi.begin("Viet Dan", "vdtas7979");

  configTime(7 * 3600, 0, "pool.ntp.org", "time.nist.gov");
  
  mqttClient.setup();
  mqttClient.setCallback(mqttCallback);

  Wire.begin(16, 4);

  rtcManager.begin();
  wdt.begin();
  config.begin();
  relay.begin();
  rf.begin();

  float offset = config.getOffset();
  int green = config.getGreen() | 20;
  int red = config.getRed() | 10;
  int cycle = config.getCycle() | 30;
  const char *mode = "LOCAL";

  tr.setTrafficCalculator(offset, green, red, cycle, mode, 0);

  snprintf(confTopic, sizeof(confTopic), "smartremote/config/%s", SERIAL_NUMBER);
  snprintf(relay1Topic, sizeof(relay1Topic), "%s/app/relay1", SERIAL_NUMBER);
  snprintf(relay2Topic, sizeof(relay2Topic), "%s/app/relay2", SERIAL_NUMBER);
  snprintf(topic, sizeof(topic), "smartremote/status/%s", SERIAL_NUMBER);

  pinMode(RELAY1, OUTPUT);
  pinMode(RELAY2, OUTPUT);
  pinMode(RF_D1, INPUT);
  pinMode(RF_D0, INPUT);
  pinMode(MODEM_RSKEY, OUTPUT);
  pinMode(MODEM_PWRKEY, OUTPUT);

  xTaskCreatePinnedToCore(handleHeartbeatLED, "HeartbeatLED", 1024, NULL, 6, NULL, 1);
  // xTaskCreatePinnedToCore(handleInternet, "Internet", 4096, NULL, 3, NULL, 1);
  // xTaskCreatePinnedToCore(handleMQTT, "MQTT", 4096, NULL, 4, NULL, 1);

  xTaskCreatePinnedToCore(handleCheckSchedule, "Time", 4096, NULL, 5, NULL, 0);
  xTaskCreatePinnedToCore(handleRF, "RF", 2048, NULL, 4, NULL, 0);

  // temp
  xTaskCreatePinnedToCore(&handleMqttToServer, "handleMqttToServer", 4096, NULL, 4, NULL, 1);
  xTaskCreatePinnedToCore(&handleHeartBeatMqtt, "handleHeartBeatMqtt", 4096, NULL, 3, NULL, 1);
}

void loop() { delay(10); }

void checkSchedule()
{
  DateTime n = rtcManager.now();

  int currentMinute = n.minute();

  if (tr.getMode() == "SYNC")
  {
    // LogReconize("Traffic", "Sync mode");
    if (tr.switchRelay())
    {
      relay.setRelay1(true);
      relay.setRelay2(false);
    }
    else
    {
      relay.setRelay1(false);
      relay.setRelay2(true);
    }
  }
  else
  {
    // LogReconize("Traffic", "Local mode");
    if (tr.switchRelay())
    {
      relay.setRelay1(true);
      relay.setRelay2(false);
    }
    else
    {
      relay.setRelay1(false);
      relay.setRelay2(true);
    }
  }
}

// temp

void mqttCallback(char *topic, byte *payload, unsigned int length)
{
  char message[BUFFER_SIZE_MQTT];
  memcpy(message, payload, length);
  message[length] = '\0';

  if (strcmp(topic, confTopic) == 0)
  {
    LogReconize("ReciveMQTT", "Set traffic");

    Serial.println(message);
    StaticJsonDocument<BUFFER_SIZE_MQTT> doc;
    DeserializationError err = deserializeJson(doc, message);
    if (err)
    {
      Serial.println("Failed to parse json");
      return;
    }

    float offset = doc["offset"].as<float>();
    int green = doc["g"] | 10;
    int red = doc["r"] | 20;
    int cycle = doc["cycle"] | 30;
    uint64_t startTime = doc["startTime"].as<uint64_t>() / 1000;
    String mode = doc["mode"] | "LOCAL";

    long realStartTime = (long)startTime; //chỗ sửa nè  

    Serial.println(mode);
    Serial.println(green);
    Serial.println(offset);

    // ✅ chỉ lưu config nếu mode thay đổi
    if (mode != config.getMode())
    {
      Serial.println("Mode changed -> save config");

      if (mode == "LOCAL")
      {
        config.setCycle(cycle);
        config.setGreen(green);
        config.setRed(red);
        config.setOffset(offset);
      }

      config.setMode(mode.c_str());
    }

    // ✅ luôn update traffic runtime (không cần lưu)
    tr.setTrafficCalculator(offset, green, red, cycle, config.getMode().c_str(), realStartTime);
  }


  if (strcmp(topic, relay1Topic) == 0)
  {
    bool value = (strcmp(message, "true") == 0);
    Serial.print("Relay1 recive");
    // relay.setRelay1(value);
  }
  else if (strcmp(topic, relay2Topic) == 0)
  {
    bool value = (strcmp(message, "true") == 0);
    // relay.setRelay2(value);
  }
}
// #include "Arduino.h"

// void setup()
// {
//   Serial.begin(115200);
//   pinMode(2, OUTPUT);
// }

// void loop()
// {
//   digitalWrite(2, LOW);
//   delay(1000);
//   digitalWrite(2, HIGH);
//   delay(1000);
// }