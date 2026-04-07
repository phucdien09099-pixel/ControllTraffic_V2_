#ifndef RF_MANAGER_H
#define RF_MANAGER_H

#include <Arduino.h>
#include "config.h"

class RFManager
{
private:
    bool initialized = false;
    int last1 = LOW;
    int last2 = LOW;

public:
    void begin();
    void readRF();

    int getRF1();
    int getRF2();
};

#endif