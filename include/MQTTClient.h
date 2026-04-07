#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H

#include <PubSubClient.h> 
#include "config.h" 
#include "utils.h"

class MQTTClient {
private:
    PubSubClient client;
    const char* usernameMqtt = nullptr;
    const char* passwordMqtt = nullptr;
    bool _isConnected = false; // Biến local lưu trạng thái kết nối

public:
    // Constructor
    MQTTClient(Client &netClient) : client(netClient) {}

    void setClient(Client &netClient) {
        client.setClient(netClient);
    }

    void setup() {
        client.setServer(MQTT_SERVER, MQTT_PORT);
        client.setBufferSize(BUFFER_SIZE_MQTT);
        _isConnected = false;
    }

    void setCredentials(const char *username, const char *password) {
        usernameMqtt = username;
        passwordMqtt = password;
    }

    // Kiểm tra dựa trên biến local thay vì gọi client.connected() liên tục
    bool isConnect() {
        // Cập nhật biến local dựa trên trạng thái thực tế của client
        _isConnected = client.connected();
        
        // if (_isConnected) {
        //     Serial.println("MQTT Connected OK");
        //     Serial.println(client.state());
        // } else {
        //     Serial.print("MQTT Connect FAIL, state = ");
        //     Serial.println(client.state());
        // }
        return _isConnected;
    }

    bool connect() {
        bool success = false;

        if (usernameMqtt == nullptr || passwordMqtt == nullptr) {
            LogReconize("mqtt", "MQTT: Connecting without credentials...");
            success = client.connect(SERIAL_NUMBER);
        } else {
            LogReconize("mqtt", "MQTT: Connecting with username/password...");
            success = client.connect(SERIAL_NUMBER, usernameMqtt, passwordMqtt);
        }

        _isConnected = success; // Cập nhật biến local

        if (_isConnected) {
            LogReconize("mqtt", "Connected to MQTT broker");
            return true;
        }

        LogReconize("mqtt", "MQTT connection failed, rc=");
        LogReconize("mqtt", String(client.state()));
        return false;
    }

    void publish(const char *topic, const char *message, bool retain = false) {
        if (_isConnected) { // Dùng biến local
            client.publish(topic, message, retain);
        }
    }

    // Overload cho publish không có retain (tùy chọn, vì đã có default param ở trên)
    void publish(const char *topic, const char *message) {
        if (_isConnected) {
            client.publish(topic, message);
        }
    }

    void subscribe(const char *topic) {
        if (_isConnected) {
            client.subscribe(topic);
        }
    }

    void loop() {
        _isConnected = client.loop(); // Cập nhật trạng thái từ hàm loop
    }

    void setCallback(void (*callback)(char *, byte *, unsigned int)) {
        client.setCallback(callback);
    }

    void disconnect() {
        if (client.connected()) {
            client.disconnect();
        }
        _isConnected = false; // Reset biến local
        delay(50);
    }

    void reconnect() {
        // Kiểm tra thực tế trước khi vào vòng lặp
        _isConnected = client.connected();
        
        while (!_isConnected) {
            LogReconize("mqtt", "Attempting MQTT connection...");
            if (connect()) {
                subscribe("esp32/command");
                _isConnected = true;
            } else {
                _isConnected = false;
                delay(MQTT_RECONNECT_DELAY);
            }
        }
    }
};

#endif