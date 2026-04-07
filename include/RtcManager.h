#pragma once
#include <Wire.h>
#include <RTClib.h>

class RtcManager
{
private:
    RTC_DS1307 rtc;
    bool ready = false;

public:
    void begin();
    void syncFromGSM(int year, int month, int day,
                     int hour, int minute, int second);

    DateTime now();
    String getDateTimeString();
    bool isReady();
};