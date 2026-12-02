#pragma once
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "displaymanager.h"
#include "voweldetector.h"

typedef struct {
  Vector3 position;
  Vector3 origin;
  float size;
  Color color;
} DEUSCLOUDPARTICLE;

typedef struct {
  DEUSCLOUDPARTICLE *particles;
  int pCount;
  Texture2D cloudTex;
} DEUSCLOUD;

DEUSCLOUD *DEUSCLOUD_CREATE(int count);
void DEUSCLOUD_DESTROY(DEUSCLOUD *v);
void DEUSCLOUD_UPDATE(DEUSCLOUD *v, float volume, VOWEL vowel, float dt);
void DEUSCLOUD_DRAW(DEUSCLOUD *v, void *display);

