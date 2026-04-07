#pragma once
#include <time.h>
#include "utils.h"

class TrafficCalculator
{
private:
    int offset;
    int green;
    int red;
    int cycle;
    long startTime;

    String mode = "LOCAL";

public: // note add mode
    bool switchRelay()
    {
        long now = time(NULL);
        long ti = now - startTime;
        int t = ((ti - offset) % cycle + cycle) % cycle;
        // if (stt == 1)
        if (t < green)
        {
            // LogReconize("Traffic", "Green");
            return true;
        }
        else
        {
            // LogReconize("Traffic", "Red");
            return false;
        }
    }
    const String &getMode() const
    {
        return mode;
    }

    void setTrafficCalculator(const int o, const int g, const int r, const int c, const char *m, const long st)
    {
        offset = o;
        green = g;
        red = r;
        cycle = c;
        mode = m;
        startTime = st;
    }
};