#include "Bme280.h"

namespace {
constexpr uint8_t REG_ID = 0xD0;
constexpr uint8_t REG_RESET = 0xE0;
constexpr uint8_t REG_CTRL_HUM = 0xF2;
constexpr uint8_t REG_CTRL_MEAS = 0xF4;
constexpr uint8_t REG_CONFIG = 0xF5;
constexpr uint8_t REG_DATA = 0xF7;

uint16_t u16(const uint8_t* p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

int16_t s16(const uint8_t* p)
{
    return (int16_t)u16(p);
}
}  // namespace

bool Bme280::readRegs(uint8_t reg, uint8_t* buf, uint8_t len)
{
    wire.beginTransmission(addr);
    wire.write(reg);
    if (wire.endTransmission(false) != 0) {
        return false;
    }
    if (wire.requestFrom(addr, len) != len) {
        return false;
    }
    for (uint8_t i = 0; i < len; i++) {
        buf[i] = wire.read();
    }
    return true;
}

bool Bme280::writeReg(uint8_t reg, uint8_t value)
{
    wire.beginTransmission(addr);
    wire.write(reg);
    wire.write(value);
    return wire.endTransmission() == 0;
}

bool Bme280::loadCalibration()
{
    uint8_t b[24];
    if (!readRegs(0x88, b, 24)) {
        return false;
    }

    T1 = u16(b + 0);
    T2 = s16(b + 2);
    T3 = s16(b + 4);
    P1 = u16(b + 6);
    P2 = s16(b + 8);
    P3 = s16(b + 10);
    P4 = s16(b + 12);
    P5 = s16(b + 14);
    P6 = s16(b + 16);
    P7 = s16(b + 18);
    P8 = s16(b + 20);
    P9 = s16(b + 22);

    if (hasHumidity) {
        uint8_t h1;
        uint8_t h[7];
        if (!readRegs(0xA1, &h1, 1)) {
            return false;
        }
        if (!readRegs(0xE1, h, 7)) {
            return false;
        }

        H1 = h1;
        H2 = s16(h);
        H3 = h[2];
        H4 = (int16_t)(((int8_t)h[3] << 4) | (h[4] & 0x0F));
        H5 = (int16_t)(((int8_t)h[5] << 4) | (h[4] >> 4));
        H6 = (int8_t)h[6];
    }
    return true;
}

bool Bme280::begin()
{
    uint8_t id;
    if (!readRegs(REG_ID, &id, 1)) {
        return false;
    }

    if (id == 0x60) {
        hasHumidity = true;  // BME280
    }
    else if (id == 0x58) {
        hasHumidity = false;  // BMP280
    }
    else {
        return false;
    }

    writeReg(REG_RESET, 0xB6);  // soft reset
    delay(5);

    if (!loadCalibration()) {
        return false;
    }

    // Порядок важливий: ctrl_hum застосовується після запису ctrl_meas
    if (hasHumidity) {
        writeReg(REG_CTRL_HUM, 0x01);  // humidity x1
    }
    writeReg(REG_CONFIG, 0xA0);            // standby 1000 мс, фільтр вимкнено
    return writeReg(REG_CTRL_MEAS, 0x27);  // T x1, P x1, normal mode
}

bool Bme280::read(EnvData& out)
{
    uint8_t d[8];
    if (!readRegs(REG_DATA, d, 8)) {
        out.valid = false;
        return false;
    }

    const int32_t adcP = ((int32_t)d[0] << 12) | ((int32_t)d[1] << 4) | (d[2] >> 4);
    const int32_t adcT = ((int32_t)d[3] << 12) | ((int32_t)d[4] << 4) | (d[5] >> 4);
    const int32_t adcH = ((int32_t)d[6] << 8) | d[7];

    // 0x80000 = вимірювання ще не готове (одразу після старту)
    if (adcT == 0x80000) {
        out.valid = false;
        return false;
    }

    out.temperature = compensateTemp(adcT) / 100.0f;  // спершу температура: рахує _tFine
    out.pressure = compensatePress(adcP) / 100.0f;    // Pa -> hPa
    out.hasHumidity = hasHumidity;
    out.humidity = hasHumidity ? compensateHum(adcH) / 1024.0f : 0.0f;
    out.valid = true;
    return true;
}

// ---- Компенсація (цілочисельні формули з даташиту Bosch) ----

int32_t Bme280::compensateTemp(int32_t adc)
{
    int32_t var1 = ((((adc >> 3) - ((int32_t)T1 << 1))) * (int32_t)T2) >> 11;
    int32_t var2 = (((((adc >> 4) - (int32_t)T1) * ((adc >> 4) - (int32_t)T1)) >> 12) * (int32_t)T3) >> 14;
    tFine = var1 + var2;
    return (tFine * 5 + 128) >> 8;  // 0.01 °C
}

uint32_t Bme280::compensatePress(int32_t adc)
{
    int32_t var1 = (tFine >> 1) - 64000;
    int32_t var2 = (((var1 >> 2) * (var1 >> 2)) >> 11) * (int32_t)P6;
    var2 = var2 + ((var1 * (int32_t)P5) << 1);
    var2 = (var2 >> 2) + ((int32_t)P4 << 16);
    var1 = (((P3 * (((var1 >> 2) * (var1 >> 2)) >> 13)) >> 3) + (((int32_t)P2 * var1) >> 1)) >> 18;
    var1 = ((32768 + var1) * (int32_t)P1) >> 15;
    if (var1 == 0) {
        return 0;  // захист від ділення на нуль
    }

    uint32_t p = (((uint32_t)(1048576 - adc)) - (var2 >> 12)) * 3125;
    if (p < 0x80000000UL) {
        p = (p << 1) / (uint32_t)var1;
    }
    else {
        p = (p / (uint32_t)var1) * 2;
    }

    var1 = ((int32_t)P9 * (int32_t)(((p >> 3) * (p >> 3)) >> 13)) >> 12;
    var2 = ((int32_t)(p >> 2) * (int32_t)P8) >> 13;
    return (uint32_t)((int32_t)p + ((var1 + var2 + (int32_t)P7) >> 4));  // Pa
}

uint32_t Bme280::compensateHum(int32_t adc)
{
    int32_t v = tFine - 76800;
    v =
        (((((adc << 14) - ((int32_t)H4 << 20) - ((int32_t)H5 * v)) + 16384) >> 15) *
         (((((((v * (int32_t)H6) >> 10) * (((v * (int32_t)H3) >> 11) + 32768)) >> 10) + 2097152) * (int32_t)H2 + 8192) >> 14));
    v = v - (((((v >> 15) * (v >> 15)) >> 7) * (int32_t)H1) >> 4);
    if (v < 0) {
        v = 0;
    }
    if (v > 419430400) {
        v = 419430400;
    }
    return (uint32_t)(v >> 12);  // %RH * 1024
}