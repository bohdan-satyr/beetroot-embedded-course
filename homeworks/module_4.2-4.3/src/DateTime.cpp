#include "DateTime.h"

const char* DateTime::weekdayName() const {
    static const char* const names[] = {"???", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    return names[(weekday >= 1 && weekday <= 7) ? weekday : 0];
}

// Алгоритм Sakamoto. Повертає 1=Mon ... 7=Sun
uint8_t DateTime::calcWeekday(uint16_t y, uint8_t m, uint8_t d) {
    static const uint8_t t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) {
        y -= 1;
    }
    uint8_t w = (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7; // 0=Sun
    return (w == 0) ? 7 : w;
}