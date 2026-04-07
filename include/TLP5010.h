#pragma once
#include <Arduino.h>

class TLP5010
{
private:
    int pin;

public:
    TLP5010(int p) : pin(p) {}

    void begin()
    {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW); // trạng thái ban đầu
    }

    void resetWatchDog()
    {
        digitalWrite(pin, HIGH); // kích HIGH
        delay(10);               // giữ 10ms (tùy yêu cầu IC)
        digitalWrite(pin, LOW);  // trả về LOW
    }
};