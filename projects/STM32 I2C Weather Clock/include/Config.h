#pragma once
#include <Arduino.h>

namespace cfg {
constexpr uint32_t PIN_SDA = PB7;
constexpr uint32_t PIN_SCL = PB6;
constexpr uint32_t I2C_FREQ_HZ = 100000;  // DS1307 max 100 kHz

constexpr uint8_t DS1307_ADDR = 0x68;
constexpr uint8_t OLED_ADDR = 0x3C;
constexpr uint8_t BME280_ADDR = 0x76;

constexpr uint32_t DISPLAY_REFRESH_MS = 100;
constexpr uint32_t ENV_READ_MS = 2000;  // опитування BME280

// Кнопка і гра
constexpr uint32_t PIN_BUTTON = PA1;
constexpr uint32_t BUTTON_LONG_MS = 800;  // утримання для входу в гру / виходу
constexpr uint32_t BUTTON_DEBOUNCE_MS = 25;
constexpr uint32_t GAME_FRAME_MS = 33;         // ~30 кадрів/с
constexpr uint32_t I2C_FREQ_GAME_HZ = 400000;  // у грі DS1307 не опитується
}  // namespace cfg