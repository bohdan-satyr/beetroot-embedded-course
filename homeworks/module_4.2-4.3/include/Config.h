#pragma once
#include <Arduino.h>

namespace cfg {
    // I2C1
    constexpr uint32_t PIN_SDA = PB7;
    constexpr uint32_t PIN_SCL = PB6;
    constexpr uint32_t I2C_FREQ_HZ = 100000;   // DS1307 max 100 kHz

    constexpr uint8_t  DS1307_ADDR = 0x68;
    constexpr uint8_t  OLED_ADDR   = 0x3C;

    constexpr uint32_t DISPLAY_REFRESH_MS = 100;
}