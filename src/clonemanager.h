#pragma once

#include "raylib.h"   

#include "commons.h"
#include "config.h"
#include "linkedlist.h"
#include "log.h"
#include "voweldetector.h"

typedef void *(*CLONEMANAGER_BIRTH)();
typedef void (*CLONEMANAGER_DIE)(void *);
typedef CRESULT (*CLONEMANAGER_LIVE)(void *, float, VOWEL, float);
typedef CRESULT (*CLONEMANAGER_APPEARENCE)(void *, void *);

typedef struct {
  void                   *cloneobject;
  CLONEMANAGER_BIRTH     birthfun;
  CLONEMANAGER_DIE       diefun;
  CLONEMANAGER_LIVE      livefun;
  CLONEMANAGER_APPEARENCE apperencefun; 
} CLONEMANAGER;


CLONEMANAGER *CLONEMANAGER_CREATE( 
  CLONEMANAGER_BIRTH     birthfun,
  CLONEMANAGER_DIE       diefun,
  CLONEMANAGER_LIVE      livefun,
  CLONEMANAGER_APPEARENCE appearencefun);
void CLONEMANAGER_DESTROY(CLONEMANAGER *v);
void CLONEMANAGER_SWITCH(
  CLONEMANAGER *v,
  CLONEMANAGER_BIRTH      birthfun,
  CLONEMANAGER_DIE        diefun,
  CLONEMANAGER_LIVE       livefun,
  CLONEMANAGER_APPEARENCE apperencefun
);
void CLONEMANAGER_RENDER(CLONEMANAGER *v, void *display, float dt, float volume, VOWEL vowel);


