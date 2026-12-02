#include "inputtouch.h"



INPUTSWIPEDIRECTION INPUT_DETECTSWIPE(float minDistance, float maxVerticalDrift) {
    static bool active = false;
    static Vector2 startPos = { 0 };
    static Vector2 lastPos = { 0 };

    int touches = GetTouchPointCount();
    bool downNow = false;
    Vector2 posNow = { 0 };

    if (touches > 0) {
        downNow = true;
        posNow = GetTouchPosition(0);
    } else if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        downNow = true;
        posNow = GetMousePosition();
    }

    if (downNow) {
        lastPos = posNow;
        if (!active) {
            active = true;
            startPos = posNow;
        }
        return SWIPE_NONE;
    }

    if (active) {
        active = false;
        float dx = lastPos.x - startPos.x;
        float dy = lastPos.y - startPos.y;

        if (dx <= -minDistance && fabsf(dy) <= maxVerticalDrift) {
            return SWIPE_LEFT;
        }
        if (dx >= minDistance && fabsf(dy) <= maxVerticalDrift) {
            return SWIPE_RIGHT;
        }
        if (dy <= -minDistance && fabsf(dx) <= maxVerticalDrift) {
            return SWIPE_UP;
        }
        if (dy >= minDistance && fabsf(dx) <= maxVerticalDrift) {
            return SWIPE_DOWN;
        }
    }

    return SWIPE_NONE;
}
