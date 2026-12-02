#pragma once

#include "raylib.h"
#include <math.h>

typedef enum {
    SWIPE_NONE = 0,
    SWIPE_LEFT,
    SWIPE_RIGHT,
    SWIPE_UP,
    SWIPE_DOWN
} INPUTSWIPEDIRECTION;

INPUTSWIPEDIRECTION INPUT_DETECTSWIPE(float minDistance, float maxVerticalDrift);
