#pragma once

#include "raylib.h"
#include "commons.h"
#include "config.h"
#include "linkedlist.h"
#include "log.h"

#include "displaymanager.h"
#include "voweldetector.h"
#include "deuscloud.h"

typedef struct {
  DEUSCLOUD *cloud;
} CLONEDEUS;

CLONEDEUS *CLONEDEUS_BIRTH();
void CLONEDEUS_DIE(CLONEDEUS *v);
CRESULT CLONEDEUS_LIVE(CLONEDEUS *v, float volume, VOWEL vowel, float dt);
CRESULT CLONEDEUS_APPEARENCE(CLONEDEUS *v, void *display);

