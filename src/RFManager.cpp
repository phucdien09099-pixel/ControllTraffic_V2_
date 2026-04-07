#include "RFManager.h"
#include "utils.h"

void RFManager::begin()
{
    pinMode(RF_D1, INPUT);
    pinMode(RF_D0, INPUT);

    LogReconize("RF", "Initialed");
}

void RFManager::readRF()
{
    // tránh trigger relay ngay khi boot
    if (!initialized)
    {
        last1 = digitalRead(RF_D1);
        last2 = digitalRead(RF_D0);
        initialized = true;
        return;
    }

    int r1 = digitalRead(RF_D1);
    int r2 = digitalRead(RF_D0);

    last1 = r1;
    last2 = r2;
}

int RFManager::getRF1()
{
    return last1;
}

int RFManager::getRF2()
{
    return last2;
}