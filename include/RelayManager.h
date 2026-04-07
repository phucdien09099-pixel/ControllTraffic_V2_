#ifndef RELAY_MANAGER_H
#define RELAY_MANAGER_H

#include <Arduino.h>
#include "config.h"

class RelayManager
{
private:
    bool relay1State;
    bool relay2State;

public:
    void begin();

    void setRelay1(bool on);
    void setRelay2(bool on);

    bool getRelay1();
    bool getRelay2();
};

#endif