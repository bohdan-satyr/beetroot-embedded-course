#include "Display.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "Animations.h"

namespace {
// Розкладка екрана годинника (базові лінії шрифтів)
constexpr int16_t Y_TIME = 26;
constexpr int16_t Y_DATE = 40;
constexpr int16_t Y_LINE = 45;
constexpr int16_t Y_ENV = 57;
constexpr int16_t Y_BAR = 61;  // висота 3: рядки 61..63
constexpr int16_t DEG_W = 5;   // ширина значка ° з відступом
}  // namespace

ClockDisplay::ClockDisplay(TwoWire& wire, uint8_t i2cAddr7bit) : u8g2(U8G2_R0, U8X8_PIN_NONE), addr(i2cAddr7bit)
{
    (void)wire;  // U8g2 HW_I2C використовує глобальний Wire
}

bool ClockDisplay::begin()
{
    u8g2.setI2CAddress(addr << 1);
    if (!u8g2.begin()) {
        return false;
    }
    u8g2.setBusClock(100000);
    u8g2.setContrast(180);
    return true;
}

void ClockDisplay::setBusClock(uint32_t hz)
{
    u8g2.setBusClock(hz);  // U8g2 виставляє частоту перед кожною передачею
    Wire.setClock(hz);     // а це для решти пристроїв на шині
}

void ClockDisplay::showError(const char* msg)
{
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x12_tf);
    u8g2.drawStr(0, 12, "ERROR");
    u8g2.drawStr(0, 28, msg);
    u8g2.sendBuffer();
}

void ClockDisplay::drawTime(const DateTime& dt, uint32_t nowMs)
{
    char hh[3], mm[3], ss[3];
    snprintf(hh, sizeof hh, "%02u", dt.hour);
    snprintf(mm, sizeof mm, "%02u", dt.minute);
    snprintf(ss, sizeof ss, "%02u", dt.second);

    u8g2.setFont(u8g2_font_logisoso24_tn);
    const int16_t wDigits = u8g2.getStrWidth("00");
    const int16_t wColon = u8g2.getStrWidth(":");
    u8g2.setFont(u8g2_font_helvB14_tn);
    const int16_t wSec = u8g2.getStrWidth("00");

    const int16_t gap = 3;
    const int16_t total = 2 * wDigits + wColon + gap + wSec;
    int16_t x = (128 - total) / 2;

    u8g2.setFont(u8g2_font_logisoso24_tn);
    u8g2.drawStr(x, Y_TIME, hh);
    x += wDigits;
    if (anim::colonVisible(nowMs)) {
        u8g2.drawStr(x, Y_TIME, ":");
    }
    x += wColon;
    u8g2.drawStr(x, Y_TIME, mm);
    x += wDigits + gap;

    u8g2.setFont(u8g2_font_helvB14_tn);
    u8g2.drawStr(x, Y_TIME, ss);
}

void ClockDisplay::drawDate(const DateTime& dt)
{
    char buf[20];
    snprintf(buf, sizeof buf, "%s %02u.%02u.%04u", dt.weekdayName(), dt.day, dt.month, dt.year);

    u8g2.setFont(u8g2_font_7x13_tf);
    const int16_t w = u8g2.getStrWidth(buf);
    u8g2.drawStr((128 - w) / 2, Y_DATE, buf);
}

void ClockDisplay::drawEnv(const EnvData& env)
{
    char t[8] = "--", h[8] = "--%", p[12] = "-- hPa";

    if (env.valid) {
        const int t10 = (int)lroundf(env.temperature * 10.0f);
        snprintf(t, sizeof t, "%s%d.%d", t10 < 0 ? "-" : "", abs(t10) / 10, abs(t10) % 10);
        snprintf(p, sizeof p, "%d hPa", (int)lroundf(env.pressure));
        if (env.hasHumidity) {
            snprintf(h, sizeof h, "%d%%", (int)lroundf(env.humidity));
        }
    }

    u8g2.setFont(u8g2_font_6x12_tf);
    const int16_t wC = u8g2.getStrWidth("C");
    const int16_t wT = u8g2.getStrWidth(t) + (env.valid ? DEG_W + wC : 0);
    const int16_t wH = u8g2.getStrWidth(h);
    const int16_t wP = u8g2.getStrWidth(p);

    const int16_t gap = (128 - wT - wH - wP) / 2;
    const int16_t xT = 0;
    const int16_t xH = wT + gap;
    const int16_t xP = 128 - wP;

    u8g2.drawStr(xT, Y_ENV, t);
    if (env.valid) {
        const int16_t xDeg = xT + u8g2.getStrWidth(t);
        u8g2.drawCircle(xDeg + 2, Y_ENV - 8, 1);
        u8g2.drawStr(xDeg + DEG_W, Y_ENV, "C");
    }
    u8g2.drawStr(xH, Y_ENV, h);
    u8g2.drawStr(xP, Y_ENV, p);
}

void ClockDisplay::drawHoldHint(float progress)
{
    if (progress > 1.0f) {
        progress = 1.0f;
    }

    u8g2.setDrawColor(0);
    u8g2.drawBox(0, 46, 128, 18);  // затираємо рядок показників і прогресбар
    u8g2.setDrawColor(1);

    u8g2.setFont(u8g2_font_6x12_tf);
    const char* msg = "Hold to play";
    u8g2.drawStr((128 - u8g2.getStrWidth(msg)) / 2, 56, msg);

    u8g2.drawFrame(0, 59, 128, 5);
    u8g2.drawBox(1, 60, (int16_t)(126.0f * progress), 3);
}

void ClockDisplay::render(const DateTime& dt, const EnvData& env, uint32_t nowMs, float holdProgress)
{
    u8g2.clearBuffer();
    drawTime(dt, nowMs);
    drawDate(dt);
    u8g2.drawHLine(0, Y_LINE, 128);
    drawEnv(env);
    anim::secondsBar(u8g2, dt.second, Y_BAR, 3);
    if (holdProgress > 0.0f) {
        drawHoldHint(holdProgress);
    }
    u8g2.sendBuffer();
}

void ClockDisplay::drawCentered(const uint8_t* font, int16_t baseY, const char* text)
{
    u8g2.setFont(font);
    u8g2.drawStr((128 - u8g2.getStrWidth(text)) / 2, baseY, text);
}

// Динозавр із прямокутників; (x, y) це верхній лівий кут спрайта 16x16
void ClockDisplay::drawDino(int16_t x, int16_t y, bool running, uint8_t legFrame, bool dead)
{
    u8g2.setDrawColor(1);
    u8g2.drawBox(x + 9, y, 7, 6);       // голова
    u8g2.drawBox(x + 4, y + 5, 9, 8);   // тулуб
    u8g2.drawBox(x, y + 6, 4, 3);       // хвіст
    u8g2.drawBox(x + 13, y + 9, 2, 2);  // передня лапка

    // Ноги: під час бігу по черзі коротшають
    const uint8_t lenL = running ? (legFrame ? 1 : 3) : 3;
    const uint8_t lenR = running ? (legFrame ? 3 : 1) : 3;
    u8g2.drawBox(x + 5, y + 13, 2, lenL);
    u8g2.drawBox(x + 10, y + 13, 2, lenR);

    // Око (звичайне або "хрестик" після програшу)
    u8g2.setDrawColor(0);
    if (dead) {
        u8g2.drawPixel(x + 11, y + 1);
        u8g2.drawPixel(x + 13, y + 1);
        u8g2.drawPixel(x + 12, y + 2);
        u8g2.drawPixel(x + 11, y + 3);
        u8g2.drawPixel(x + 13, y + 3);
    }
    else {
        u8g2.drawPixel(x + 12, y + 1);
    }
    u8g2.setDrawColor(1);
}

void ClockDisplay::drawCactus(int16_t x, uint8_t h)
{
    const int16_t top = dino::GROUND_Y - h;
    u8g2.drawBox(x + 3, top, 3, h);              // стовбур
    u8g2.drawBox(x, top + h / 2 - 1, 4, 2);      // ліва гілка, горизонталь
    u8g2.drawBox(x, top + h / 2 - 5, 2, 5);      // ліва гілка, вгору
    u8g2.drawBox(x + 5, top + h / 3, 4, 2);      // права гілка, горизонталь
    u8g2.drawBox(x + 7, top + h / 3 - 4, 2, 4);  // права гілка, вгору
}

void ClockDisplay::renderGame(const DinoGame& game)
{
    using namespace dino;
    u8g2.clearBuffer();
    u8g2.setDrawColor(1);

    // Земля й "камінці", що біжать разом із пройденою відстанню
    u8g2.drawHLine(0, GROUND_Y, SCREEN_W);
    const int off = (int)fmodf(game.distance(), 128.0f);
    for (int i = 0; i < 8; i++) {
        const int x = ((i * 41) % 128 - off + 128) % 128;
        u8g2.drawHLine(x, GROUND_Y + 3 + (i % 3) * 2, 2 + (i % 2) * 2);
    }

    // Перешкоди
    const DinoGame::Obstacle* obs = game.obstacles();
    for (uint8_t i = 0; i < DinoGame::MAX_OBSTACLES; i++) {
        if (obs[i].active) {
            drawCactus((int16_t)obs[i].x, obs[i].h);
        }
    }

    // Динозавр
    const bool running = (game.state() == DinoGame::State::Running) && game.onGround();
    const int16_t dinoY = GROUND_Y - DINO_H - (int16_t)lroundf(game.height());
    drawDino(DINO_X, dinoY, running, game.legFrame(), game.state() == DinoGame::State::GameOver);

    // Рахунок
    char buf[8];
    snprintf(buf, sizeof buf, "%05lu", (unsigned long)(game.score() % 100000UL));
    u8g2.setFont(u8g2_font_6x12_tf);
    u8g2.drawStr(SCREEN_W - u8g2.getStrWidth(buf) - 1, 11, buf);

    // Тексти станів
    if (game.state() == DinoGame::State::Ready) {
        drawCentered(u8g2_font_7x13_tf, 24, "Tap to start");
        drawCentered(u8g2_font_5x8_tf, 36, "Tap: start  Hold: exit");
    }
    else if (game.state() == DinoGame::State::GameOver) {
        drawCentered(u8g2_font_helvB12_tf, 24, "GAME OVER");
        drawCentered(u8g2_font_5x8_tf, 36, "Tap: retry  Hold: exit");
    }

    u8g2.sendBuffer();
}