#pragma once
#include <U8g2lib.h>
#include <Wire.h>
#include "DateTime.h"

class ClockDisplay {
public:
    explicit ClockDisplay(TwoWire& wire, uint8_t i2cAddr7bit = 0x3C);

    bool begin();
    void showError(const char* msg);
    void render(const DateTime& dt, uint32_t nowMs);

private:
    void drawTime(const DateTime& dt, uint32_t nowMs);
    void drawDate(const DateTime& dt);

    // Page buffer (_1_): економить RAM, малюємо через firstPage/nextPage
    U8G2_SSD1306_128X64_NONAME_1_HW_I2C _u8g2;
    uint8_t _addr;
};