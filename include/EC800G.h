#pragma once
#include <Arduino.h>
#include "config.h"
#include "utils.h"

class EC800G
{
private:
    HardwareSerial *serial;
    String apn;
    int networkFailCount = 0;
    bool networkReady = false;
    bool mqttReady = false;
    void (*callback)(const char *, const char *) = nullptr;

    int clientIndex = 0; // Chỉ 1 client
    int msgId = 1;       // Tăng dần cho publish/subscribe
    unsigned long lastCheck = 0;

    // String sendAT(String cmd, int timeout = 2000)
    // {
    //     String res = "";
    //     serial->println(cmd);
    //     long t = millis();
    //     while (millis() - t < timeout)
    //     {
    //         while (serial->available())
    //         {
    //             res += (char)serial->read();
    //         }
    //     }
    //     Serial.println(">> " + cmd);
    //     Serial.println("<< " + res);
    //     return res;
    // }

    String sendAT(String cmd, int timeout = 2000)
    {
        String res = "";
        serial->println(cmd);

        unsigned long t = millis();

        while (millis() - t < timeout)
        {
            while (serial->available())
            {
                res += (char)serial->read();
            }

            delay(1); // ✅ dùng delay trong setup
        }

        return res;
    }

public:
    EC800G(HardwareSerial *ser, String apn) : serial(ser), apn(apn) {}

    bool isSimReady()
    {
        String res = sendAT("AT+CPIN?");
        return res.indexOf("READY") != -1;
    }

    bool isAttached()
    {
        String res = sendAT("AT+CGATT?");
        return res.indexOf(": 1") != -1;
    }
    void begin(long baud = 115200)
    {
        serial->begin(baud);
        // pinMode(MODEM_PWRKEY, OUTPUT);
        digitalWrite(MODEM_PWRKEY, HIGH);
        delay(100);
        digitalWrite(MODEM_PWRKEY, LOW);
        delay(3000); // giữ 1s (có module cần 1–2s)
        digitalWrite(MODEM_PWRKEY, HIGH);
        delay(5000);
        sendAT("AT");
        sendAT("ATE0"); // Tắt echo
    }

    bool isNetwork() { return networkReady; }
    bool isMQTTConnected() { return mqttReady; }

    void setCallback(void (*cb)(const char *, const char *)) { callback = cb; }

    // ---------- Network ----------
    void ensureNetwork()
    {
        // tránh gọi liên tục
        if (millis() - lastCheck < 5000)
            return;

        lastCheck = millis();

        // ===== check SIM =====
        if (!isSimReady())
        {
            LogReconize("MODEM", "SIM not ready");
            networkFailCount++;
        }
        else
        {
            LogReconize("MODEM", "SIM ready");
            // ===== attach mạng =====
            if (!isAttached())
            {
                LogReconize("MODEM", "[MODEM] Attaching network...");
                sendAT("AT+CGATT=1");
            }

            // ===== active PDP =====
            String res = sendAT("AT+CGACT?");
            if (res.indexOf(": 1,1") == -1)
            {
                sendAT("AT+CGDCONT=1,\"IP\",\"" + apn + "\"");
                sendAT("AT+CGACT=1,1");
                networkFailCount++;
            }
            else
            {
                // OK
                networkReady = true;
                networkFailCount = 0;
                LogReconize("MODEM", "Network OK");
                return;
            }
        }

        // ===== nếu fail nhiều lần thì reset =====
        if (networkFailCount >= 3)
        {
            resetModule();
        }
    }
    void resetModule()
    {
        // pinMode(MODEM_RSKEY, OUTPUT);
        LogReconize("MODEM", "Resetting module...");
        sendAT("AT+CFUN=1,1");
        // pinMode(MODEM_PWRKEY, OUTPUT);
        // digitalWrite(MODEM_PWRKEY, HIGH);
        // vTaskDelay(100 / portTICK_RATE_MS);
        // digitalWrite(MODEM_PWRKEY, LOW);
        // vTaskDelay(3000 / portTICK_RATE_MS);
        // digitalWrite(MODEM_PWRKEY, HIGH);
        // digitalWrite(MODEM_RSKEY, HIGH);
        // vTaskDelay(300 / portTICK_RATE_MS);
        // digitalWrite(MODEM_RSKEY, LOW);

        vTaskDelay(5000 / portTICK_RATE_MS);

        networkReady = false;
        mqttReady = false;
        networkFailCount = 0;
    }

    // ---------- MQTT ----------
    bool mqttOpen(const char *server, int port)
    {
        if (!networkReady)
            return false;
        String res = sendAT("AT+QMTOPEN=" + String(clientIndex) + ",\"" + String(server) + "\"," + String(port), 5000);
        mqttReady = res.indexOf("+QMTOPEN: 0,0") >= 0;
        return mqttReady;
    }

    bool mqttConnect(const char *clientId, const char *user = "", const char *pass = "")
    {
        if (!mqttReady)
            return false;
        String cmd = "AT+QMTCONN=" + String(clientIndex) + ",\"" + String(clientId) + "\",\"" + String(user) + "\",\"" + String(pass) + "\"";
        String res = sendAT(cmd, 5000);
        mqttReady = res.indexOf("+QMTCONN: 0,0,0") >= 0;
        LogReconize("MQTT", mqttReady ? "Connected" : "Not Connected");
        return mqttReady;
    }

    void mqttSubscribe(const char *topic, int qos = 1)
    {
        if (!mqttReady)
            return;
        String cmd = "AT+QMTSUB=" + String(clientIndex) + "," + String(msgId++) + ",\"" + String(topic) + "\"," + String(qos);
        sendAT(cmd, 3000);
    }

    void mqttPublish(const char *topic, const char *payload, int qos = 1, bool retain = false)
    {
        if (!mqttReady)
            return;
        int len = strlen(payload);
        // String cmd = "AT+QMTPUB=" + String(clientIndex) + "," + String(msgId++) + ",\"" + String(topic) + "\"," + String(qos) + "," + String(retain ? 1 : 0) + "," + String(len);
        serial->println("AT+QMTPUB=0,0,0,1,\"" + String(topic) + "\",\"" + payload + "\"");
        // serial->println(cmd);
        // delay(100); // Chờ module sẵn sàng nhận payload
        // serial->println(payload);
        LogReconize("MQTT", "Published");
    }

    // ---------- Loop xử lý message ----------
    void mqttLoop()
    {
        static String buffer = "";

        while (serial->available())
        {
            char c = serial->read();
            buffer += c;

            // chỉ xử lý khi có QMTRECV
            if (buffer.indexOf("+QMTRECV:") != -1)
            {
                // tìm topic
                int t1 = buffer.indexOf('"');
                int t2 = buffer.indexOf('"', t1 + 1);

                // tìm payload start
                int p1 = buffer.indexOf('"', t2 + 1);

                if (t1 < 0 || t2 < 0 || p1 < 0)
                    continue;

                // 🔥 QUAN TRỌNG: chỉ parse khi đã có dấu }"
                int jsonEnd = buffer.indexOf("}\"", p1);

                if (jsonEnd == -1)
                {
                    // chưa nhận đủ JSON → chờ tiếp
                    continue;
                }

                String topic = buffer.substring(t1 + 1, t2);
                String payload = buffer.substring(p1 + 1, jsonEnd + 1);

                if (callback)
                {
                    callback(topic.c_str(), payload.c_str());
                }

                buffer = ""; // reset sau khi xử lý
            }
        }
    }
};