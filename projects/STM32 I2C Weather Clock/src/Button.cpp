#include "Button.h"

void Button::update(uint32_t now)
{
    now = now;
    evPressed = evShort = evLong = false;

    const bool raw = (digitalRead(pin) == LOW);
    if (raw != rawLast) {
        rawLast = raw;
        rawChangedAt = now;
    }

    if (raw != down && (now - rawChangedAt) >= debounceMs) {
        down = raw;
        if (down) {
            evPressed = true;
            downSince = now;
            longFired = false;
        }
        else if (!longFired) {
            evShort = true;
        }
    }

    if (down && !longFired && (now - downSince) >= longMs) {
        longFired = true;
        evLong = true;
    }
}