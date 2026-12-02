#pragma once

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "commons.h"
#include "config.h"
#include "linkedlist.h"
#include "log.h"
#include "displaymanager.h"
#include "statelogo.h"
#include "statetycho.h"
#include "statemanager.h"
#include "falingblocks.h"

typedef struct {
  STATEMANAGER *sm;
  void *display;  
} APP;

APP *APP_CREATE();
void APP_DESTROY(APP *v);
BOOL APP_TICK(APP *v);
