#pragma once

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

#include "deviceandroid.h"
#include "commons.h"
#include "config.h"
#include "linkedlist.h"
#include "log.h"

typedef struct {
  Camera camera;
#if defined(PLATFORM_ANDROID)  
  struct android_app *app;
#endif
} DISPLAY3D;

DISPLAY3D *DISPLAY3D_CREATE(char *title);
void DISPLAY3D_DESTROY(DISPLAY3D *v);
int DISPLAY3D_SHOULDCLOSE(DISPLAY3D *v);
void DISPLAY3D_BEGIN(DISPLAY3D *v);
void DISPLAY3D_END(DISPLAY3D *v);
int DISPLAY3D_WIDTH(DISPLAY3D *v);
int DISPLAY3D_HEIGHT(DISPLAY3D *v);
void DISPLAY3D_BEGIN3D(DISPLAY3D *v);
void DISPLAY3D_END3D(DISPLAY3D *v);






