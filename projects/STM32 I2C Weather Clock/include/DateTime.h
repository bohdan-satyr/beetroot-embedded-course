#pragma once
#include <stdint.h>

struct DateTime {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t weekday;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;

    const char* weekdayName() const;
    bool isValid() const;

    static uint8_t calcWeekday(uint16_t y, uint8_t m, uint8_t d);
    static bool isLeap(uint16_t y);
    static uint8_t daysInMonth(uint16_t y, uint8_t m);
};