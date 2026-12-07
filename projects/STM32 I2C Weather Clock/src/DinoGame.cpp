#include "DinoGame.h"
#include <Arduino.h>

namespace {
constexpr float GRAVITY = 1000.0f;    // px/s²
constexpr float JUMP_V = 260.0f;      // px/s, висота стрибка ≈ 34 px
constexpr float SPEED_START = 90.0f;  // px/s
constexpr float SPEED_MAX = 200.0f;
constexpr float ACCEL = 4.0f;              // px/s за секунду
constexpr uint32_t RESTART_LOCK_MS = 500;  // пауза перед повторним стартом
}  // namespace

void DinoGame::reset()
{
    state_ = State::Ready;
    for (auto& o : obs) {
        o.active = false;
    }
    height_ = vy = dist = 0.0f;
    speed = SPEED_START;
    sinceSpawn = 0.0f;
    gap = 70.0f;  // перша перешкода з'являється не одразу
    sinceOver = 0;
}

void DinoGame::onPress()
{
    if (state_ == State::Running && onGround()) {
        vy = JUMP_V;
    }
}

void DinoGame::onTap()
{
    if (state_ == State::Ready) {
        randomSeed(micros());
        state_ = State::Running;
    }
    else if (state_ == State::GameOver && sinceOver >= RESTART_LOCK_MS) {
        reset();
        randomSeed(micros());
        state_ = State::Running;
    }
}

void DinoGame::spawn()
{
    for (auto& o : obs) {
        if (o.active) {
            continue;
        }
        o.active = true;
        o.x = (float)dino::SCREEN_W;
        o.h = random(2) ? 12 : 16;  // низький або високий кактус
        sinceSpawn = 0.0f;
        gap = speed * 0.6f + (float)random(20, 60);  // відстань до наступного
        return;
    }
}

bool DinoGame::collides() const
{
    // Хітбокс динозавра трохи менший за спрайт, щоб гра була чесною
    const float dl = dino::DINO_X + 3;
    const float dr = dino::DINO_X + dino::DINO_W - 3;

    for (const auto& o : obs) {
        if (!o.active) {
            continue;
        }
        const float cl = o.x + 1;
        const float cr = o.x + dino::CACTUS_W - 1;
        // Динозавр нижче верху кактуса, якщо його висота над землею менша за висоту кактуса
        if (dr > cl && dl < cr && height_ < (float)o.h) {
            return true;
        }
    }
    return false;
}

void DinoGame::update(uint32_t dtMs)
{
    if (state_ == State::GameOver) {
        sinceOver += dtMs;
        return;
    }
    if (state_ != State::Running) {
        return;
    }

    const float dt = dtMs / 1000.0f;

    // Стрибок
    if (height_ > 0.0f || vy > 0.0f) {
        vy -= GRAVITY * dt;
        height_ += vy * dt;
        if (height_ <= 0.0f) {
            height_ = 0.0f;
            vy = 0.0f;
        }
    }

    // Швидкість і пройдена відстань
    if (speed < SPEED_MAX) {
        speed += ACCEL * dt;
    }
    const float step = speed * dt;
    dist += step;

    // Перешкоди
    for (auto& o : obs) {
        if (!o.active) {
            continue;
        }
        o.x -= step;
        if (o.x < -(float)dino::CACTUS_W) {
            o.active = false;
        }
    }
    sinceSpawn += step;
    if (sinceSpawn >= gap) {
        spawn();
    }

    if (collides()) {
        state_ = State::GameOver;
        sinceOver = 0;
    }
}