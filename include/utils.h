#ifndef UTILS_H
#define UTILS_H

#include <Arduino.h>

template <typename T>
inline void LogReconize(const String &className, const T &log)
{
    Serial.print("[");
    Serial.print(className);
    Serial.print("]: ");
    Serial.println(log);
}

#endif
