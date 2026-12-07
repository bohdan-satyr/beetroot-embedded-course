#pragma once
#include <U8g2lib.h>
#include "DateTime.h"

namespace anim {
void secondsBar(U8G2& d, uint8_t second, int16_t y = 60, int16_t h = 3);

void spinner(U8G2& d, int16_t cx, int16_t cy, int16_t r, uint32_t tickMs);

inline bool colonVisible(uint32_t ms)
{
    return (ms % 1000) < 500;
}
}  // namespace anim