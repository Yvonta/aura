#pragma once

#include "raylib.h"
#include <math.h>

#include "commons.h"
#include "config.h"
#include "linkedlist.h"
#include "log.h"
#include "voweldetector.h"

typedef struct {
  VOWEL vowel;
  float time;
} CLONESANTA;

void CLONESANTA_DRAWBACKGROUND(int screenWidth, int screenHeight, float time);
void CLONESANTA_DRAWBACKGROUND2(int screenWidth, int screenHeight, float time);
void CLONESANTA_DRAWBACKGROUND3(int screenWidth, int screenHeight, float time);
void CLONESANTA_DRAWBACKGROUND4(int screenWidth, int screenHeight, float time);
void CLONESANTA_DRAWCLONE(Vector2 center, float s, VOWEL mouthVowel);


CLONESANTA *CLONESANTA_BIRTH();
void CLONESANTA_DIE(CLONESANTA *v);
CRESULT CLONESANTA_LIVE(CLONESANTA *v, float volume, VOWEL vowel, float dt);
CRESULT CLONESANTA_APPEARENCE(CLONESANTA *v, void *diplay);



