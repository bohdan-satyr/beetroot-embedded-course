#include "Animations.h"
#include <math.h>

namespace anim {

void secondsBar(U8G2& d, uint8_t second, int16_t y, int16_t h)
{
    const int16_t w = d.getDisplayWidth();
    d.drawFrame(0, y, w, h);
    const int16_t fill = (int32_t)(w - 2) * (second + 1) / 60;
    if (fill > 0) {
        d.drawBox(1, y, fill, h);
    }
}

void spinner(U8G2& d, int16_t cx, int16_t cy, int16_t r, uint32_t tickMs)
{
    const uint8_t head = (tickMs / 120) % 8;
    for (uint8_t i = 0; i < 8; i++) {
        const float a = i * (2.0f * PI / 8.0f) - PI / 2;
        const int16_t x = cx + (int16_t)roundf(cosf(a) * r);
        const int16_t y = cy + (int16_t)roundf(sinf(a) * r);
        if (i == head) {
            d.drawDisc(x, y, 1);
        }
        else {
            d.drawPixel(x, y);
        }
    }
}

}  // namespace anim