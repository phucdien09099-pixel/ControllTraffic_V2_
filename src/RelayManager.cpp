#include "RelayManager.h"
#include "utils.h"

void RelayManager::begin()
{
    pinMode(RELAY1, OUTPUT);
    pinMode(RELAY2, OUTPUT);

    relay1State = false;
    relay2State = false;

    digitalWrite(RELAY1, LOW);
    digitalWrite(RELAY2, LOW);

    LogReconize("Relay", "Initialed");
}

void RelayManager::setRelay1(bool on)
{
    relay1State = on;
    digitalWrite(RELAY1, on ? LOW : HIGH);
}

void RelayManager::setRelay2(bool on)
{
    relay2State = on;
    digitalWrite(RELAY2, on ? LOW : HIGH);
}

bool RelayManager::getRelay1()
{
    return relay1State;
}

bool RelayManager::getRelay2()
{
    return relay2State;
}