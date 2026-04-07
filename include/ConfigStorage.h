#pragma once
#include <SPIFFS.h>
#include <ArduinoJson.h>

class ConfigStorage
{
private:
    String wifiSsid;
    String wifiPassword;
    int green;
    int red;
    int yellow;
    int cycle;
    float offset;
    String mode;

public:
    ConfigStorage() {}

    void begin()
    {
        load();
    }

    // ===== LƯU file config.json =====
    void save()
    {
        File f = SPIFFS.open("/config.json", "w");
        if (!f)
        {
            Serial.println("Failed to open config.json for writing");
            return;
        }

        StaticJsonDocument<200> doc;
        doc["ssid"] = wifiSsid;
        doc["pass"] = wifiPassword;
        doc["mode"] = mode;
        doc["green"] = green;
        doc["red"] = red;
        doc["yellow"] = yellow;
        doc["cycle"] = cycle;
        doc["offset"] = offset;

        serializeJson(doc, f);
        f.close();

        Serial.println("Config saved!");
    }

    // ===== ĐỌC file config.json =====
    void load()
    {

        if (!SPIFFS.begin(true))
        {
            Serial.println("SPIFFS mount failed!");
            return;
        }
        Serial.println("SPIFFS mounted!");

        if (!SPIFFS.exists("/config.json"))
        {
            Serial.println("config.json not found, using defaults");
            wifiSsid = "";
            wifiPassword = "";
            mode = "LOCAL";
            green = 10;
            red = 20;
            yellow = 0;
            cycle = 30;
            return;
        }

        File f = SPIFFS.open("/config.json", "r");
        if (!f)
        {
            Serial.println("Failed to open config.json");
            return;
        }

        StaticJsonDocument<200> doc;
        DeserializationError err = deserializeJson(doc, f);
        f.close();

        if (err)
        {
            Serial.println("Failed to parse config.json");
            return;
        }

        wifiSsid = doc["ssid"] | "";
        wifiPassword = doc["pass"] | "";
        mode = doc["mode"] | "LOCAL";
        green = doc["green"] | 10;
        red = doc["red"] | 20;
        yellow = doc["yellow"] | 0;
        cycle = doc["cycle"] | 30;
        offset = doc["offset"] | 0.0f;

        Serial.println("Config loaded!");
    }

    // ===== SET =====
    void setWifiSsid(const char *ssid)
    {
        wifiSsid = ssid;
        save();
    }
    void setWifiPassword(const char *pass)
    {
        wifiPassword = pass;
        save();
    }
    void setGreen(const int g)
    {
        green = g;
        save();
    }
    void setRed(const int r)
    {
        red = r;
        save();
    }
    void setYellow(const int y)
    {
        yellow = y;
        save();
    }
    void setCycle(const int c)
    {
        cycle = c;
        save();
    }
    void setOffset(const float o)
    {
        offset = o;
        save();
    }
    void setMode(const char *m)
    {
        mode = m;
        save();
    }
    // ===== GET =====
    const String &getWifiSsid() const { return wifiSsid; }
    const String &getWifiPassword() const { return wifiPassword; }
    const String &getMode() const { return mode; }
    const int &getGreen() const { return green; }
    const int &getRed() const { return red; }
    const int &getYellow() const { return yellow; }
    const int &getCycle() const { return cycle; }
    const float &getOffset() const { return offset; }

    // ===== CLEAR ALL =====
    void clearAll()
    {
        SPIFFS.remove("/config.json");
    }
};
