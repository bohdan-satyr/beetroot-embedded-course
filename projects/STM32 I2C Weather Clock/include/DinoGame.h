#pragma once
#include <stdint.h>

namespace dino {
constexpr int16_t SCREEN_W = 128;
constexpr int16_t GROUND_Y = 56;  // лінія землі
constexpr int16_t DINO_X = 10;
constexpr int16_t DINO_W = 16;
constexpr int16_t DINO_H = 16;
constexpr int16_t CACTUS_W = 9;
}  // namespace dino

// логіка гри: фізика, перешкоди, зіткнення.
class DinoGame {
  public:
    enum class State : uint8_t { Ready, Running, GameOver };
    static constexpr uint8_t MAX_OBSTACLES = 3;

    struct Obstacle {
        float x;
        uint8_t h;
        bool active;
    };

    void reset();                // повернутись у стан Ready
    void onPress();              // натискання кнопки: стрибок (лише під час бігу)
    void onTap();                // короткий тап: старт / повторний старт
    void update(uint32_t dtMs);  // крок симуляції

    State state() const
    {
        return state_;
    }

    bool canExit() const
    {
        return state_ != State::Running;
    }

    uint32_t score() const
    {
        return (uint32_t)(dist / 6.0f);
    }

    float height() const
    {
        return height_;
    }  // висота над землею, пікселі

    bool onGround() const
    {
        return height_ <= 0.0f;
    }

    float distance() const
    {
        return dist;
    }

    uint8_t legFrame() const
    {
        return ((uint32_t)dist >> 3) & 1;
    }  // кадр бігу

    const Obstacle* obstacles() const
    {
        return obs;
    }

  private:
    void spawn();
    bool collides() const;

    State state_ = State::Ready;
    Obstacle obs[MAX_OBSTACLES] = {};
    float height_ = 0.0f, vy = 0.0f;
    float speed = 0.0f, dist = 0.0f;
    float sinceSpawn = 0.0f, gap = 0.0f;
    uint32_t sinceOver = 0;
};