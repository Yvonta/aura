#include "clonemanager.h"

CLONEMANAGER *CLONEMANAGER_CREATE( 
  CLONEMANAGER_BIRTH      birthfun,
  CLONEMANAGER_DIE        diefun,
  CLONEMANAGER_LIVE       livefun,
  CLONEMANAGER_APPEARENCE apperencefun
) 
{
  if(!birthfun || !diefun || !livefun || !apperencefun)
  {
    return NULL;
  }
  
  CLONEMANAGER *v = malloc(sizeof(CLONEMANAGER));
  if(!v)
  {
    return NULL;
  }
  memset(v, 0, sizeof(CLONEMANAGER));
  
  v->birthfun = birthfun;
  v->diefun = diefun;
  v->livefun = livefun;
  v->apperencefun = apperencefun;

  v->cloneobject = v->birthfun();
  
  return v; 
}


void CLONEMANAGER_DESTROY(CLONEMANAGER *v)
{
  if(!v)
  {
    return;
  }
 
  v->diefun(v->cloneobject);
  
  free(0);
}

void CLONEMANAGER_SWITCH(
  CLONEMANAGER *v,
  CLONEMANAGER_BIRTH      birthfun,
  CLONEMANAGER_DIE        diefun,
  CLONEMANAGER_LIVE       livefun,
  CLONEMANAGER_APPEARENCE apperencefun
)
{
  if(!birthfun || !diefun || !livefun || !apperencefun)
  {
    return;
  }

  v->diefun(v->cloneobject);  
  
  v->birthfun = birthfun;
  v->diefun = diefun;
  v->livefun = livefun;
  v->apperencefun = apperencefun;

  v->cloneobject = v->birthfun();
}

void CLONEMANAGER_RENDER(CLONEMANAGER *v, void *display, float dt, float volume, VOWEL vowel)
{
  if(!v)
  {
    return;
  }

  v->livefun(v->cloneobject, volume, vowel, dt);
  v->apperencefun(v->cloneobject, display);
}
