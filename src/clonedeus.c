#include "clonedeus.h"

CLONEDEUS *CLONEDEUS_BIRTH()
{
  CLONEDEUS *v = malloc(sizeof(CLONEDEUS));
  if(!v)
  {
    return NULL;
  }
  memset(v, 0, sizeof(CLONEDEUS));
  
  if(displaymanager_type == DISPLAYTYPE_3D)
  {
    v->cloud = DEUSCLOUD_CREATE(1800);
    if(!v->cloud)
    {
      return NULL;
    }
  }
  return v;
}

void CLONEDEUS_DIE(CLONEDEUS *v)
{
  if(!v)
  {
    return;
  }

  if(v->cloud)
  {
    DEUSCLOUD_DESTROY(v->cloud);
    v->cloud = NULL;
  }
  
  free(v);
}

CRESULT CLONEDEUS_LIVE(CLONEDEUS *v, float volume, VOWEL vowel, float dt)
{
  if(!v)
  {
    return CFAILED;
  }
  
  if(v->cloud)
  {
    DEUSCLOUD_UPDATE(v->cloud, volume, vowel, dt);
  }
  return CSUCCESS;
}

CRESULT CLONEDEUS_APPEARENCE(CLONEDEUS *v, void *display)
{
  if(!v || !display)
  {
    return CFAILED;
  }

  if(v->cloud)
  {
    DISPLAY_BEGIN3D(display);
    DEUSCLOUD_DRAW(v->cloud, display);
    DISPLAY_END3D(display);
  }
  return CSUCCESS;
}

