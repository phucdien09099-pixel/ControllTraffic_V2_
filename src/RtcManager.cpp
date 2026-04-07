#include "RtcManager.h"
#include "utils.h"

void RtcManager::begin()
{
    if (!rtc.begin())
    {
        LogReconize("TIME", "RTC not found");
        ready = false;
        return;
    }

    if (!rtc.isrunning())
    {
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }

    ready = true;
    LogReconize("TIME", "RTC OK");
}

bool RtcManager::isReady()
{
    return ready;
}

void RtcManager::syncFromGSM(int year, int month, int day,
                             int hour, int minute, int second)
{
    if (!ready)
        return;

    rtc.adjust(DateTime(year, month, day, hour, minute, second));
}

DateTime RtcManager::now()
{
    if (!ready)
        return DateTime(2000, 1, 1, 0, 0, 0);

    return rtc.now();
}

String RtcManager::getDateTimeString()
{
    if (!ready)
        return "RTC NOT READY";

    DateTime now = rtc.now();

    char buffer[25];
    sprintf(buffer, "%04d-%02d-%02d %02d:%02d:%02d",
            now.year(),
            now.month(),
            now.day(),
            now.hour(),
            now.minute(),
            now.second());

    return String(buffer);
}