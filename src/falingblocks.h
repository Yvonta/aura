#pragma once

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <stdlib.h>
#include <string.h>

#include "commons.h"
#include "config.h"
#include "linkedlist.h"
#include "log.h"



#define NUM_SQUARES 1000

typedef struct {
    float xRatio;
    float y;
    float size;
    float speed;
    float driftFreq;
    float driftAmp;
    float phase;
    unsigned char alpha;
} FallingSquare;

void FALINGBLOCKS(int step, float dt);
void FALINGBLOCKS2(int step, float dt);
