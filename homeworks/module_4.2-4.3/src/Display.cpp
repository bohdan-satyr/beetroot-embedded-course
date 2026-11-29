#include "Display.h"
#include "Animations.h"
#include <stdio.h>

ClockDisplay::ClockDisplay(TwoWire& wire, uint8_t i2cAddr7bit)
    : _u8g2(U8G2_R0, U8X8_PIN_NONE), _addr(i2cAddr7bit) {
    (void)wire; // U8g2 HW_I2C використовує глобальний Wire; wire залишено для сумісності API
}

bool ClockDisplay::begin() {
    _u8g2.setI2CAddress(_addr << 1);   // U8g2 очікує 8-бітну адресу
    if (!_u8g2.begin()) {
        return false;
    }
    _u8g2.setBusClock(100000);
    _u8g2.setContrast(180);
    return true;
}

void ClockDisplay::showError(const char* msg) {
    _u8g2.firstPage();
    do {
        _u8g2.setFont(u8g2_font_6x12_tf);
        _u8g2.drawStr(0, 12, "ERROR");
        _u8g2.drawStr(0, 28, msg);
    } while (_u8g2.nextPage());
}

void ClockDisplay::drawTime(const DateTime& dt, uint32_t nowMs) {
    char hh[3], mm[3], ss[3];
    snprintf(hh, sizeof hh, "%02u", dt.hour);
    snprintf(mm, sizeof mm, "%02u", dt.minute);
    snprintf(ss, sizeof ss, "%02u", dt.second);

    // Жирні години та хвилини (Casio-стиль)
    _u8g2.setFont(u8g2_font_logisoso28_tn);
    const int16_t baseY = 36;
    const int16_t wDigit = _u8g2.getStrWidth("00");
    const int16_t wColon = _u8g2.getStrWidth(":");

    int16_t x = 2;
    _u8g2.drawStr(x, baseY, hh);
    x += wDigit;
    if (anim::colonVisible(nowMs)) {
        _u8g2.drawStr(x, baseY, ":");
    }
    x += wColon;
    _u8g2.drawStr(x, baseY, mm);
    x += wDigit + 3;

    // Секунди дрібніше
    _u8g2.setFont(u8g2_font_helvB14_tn);
    _u8g2.drawStr(x, baseY, ss);
}

void ClockDisplay::drawDate(const DateTime& dt) {
    char buf[20];
    snprintf(buf, sizeof buf, "%s %02u.%02u.%04u",
             dt.weekdayName(), dt.day, dt.month, dt.year);

    _u8g2.setFont(u8g2_font_7x13_tf);
    const int16_t w = _u8g2.getStrWidth(buf);
    _u8g2.drawStr((128 - w) / 2, 54, buf);
}

void ClockDisplay::render(const DateTime& dt, uint32_t nowMs) {
    _u8g2.firstPage();
    do {
        drawTime(dt, nowMs);
        drawDate(dt);
        anim::secondsBar(_u8g2, dt.second);
    } while (_u8g2.nextPage());
}