#include <Arduino.h>
#include <Wire.h>
#include "Config.h"
#include "Ds1307.h"
#include "Display.h"

static Ds1307       g_rtc(Wire, cfg::DS1307_ADDR);
static ClockDisplay g_display(Wire, cfg::OLED_ADDR);

static DateTime g_now{2026, 2, 14, 6, 16, 12, 00};
static uint32_t g_lastFrame = 0;

static bool initI2C() {
    Wire.setSDA(cfg::PIN_SDA);
    Wire.setSCL(cfg::PIN_SCL);
    Wire.begin();
    Wire.setClock(cfg::I2C_FREQ_HZ);
    return true;
}

static bool initRtc() {
    return g_rtc.begin();
}

static bool initDisplay() {
    return g_display.begin();
}

static bool readTime(DateTime& dt) {
    return g_rtc.read(dt);
}

static void updateDisplay(const DateTime& dt) {
    g_display.render(dt, millis());
}

void setup() {
    initI2C();

    if (!initDisplay()) {
        while (true) delay(1000);   // без дисплея нічого показати
    }
    if (!initRtc()) {
        g_display.showError("DS1307 not found");
        while (true) delay(1000);
    }

    // ---- ОДНОРАЗОВО: виставити час, потім закоментувати і перепрошити ----
    // DateTime init{2026, 11, 29, 0, 15, 26, 00};
    // init.weekday = DateTime::calcWeekday(init.year, init.month, init.day);
    // g_rtc.write(init);
}

void loop() {
    const uint32_t now = millis();
    if (now - g_lastFrame >= cfg::DISPLAY_REFRESH_MS) {
        g_lastFrame = now;

        DateTime dt;
        if (readTime(dt)) g_now = dt;
        updateDisplay(g_now);
    }
}