#include "app.h"


void ANIMATIONSTART(int step, float dt)
{
  if(displaymanager_type == DISPLAYTYPE_3D)
  {
    FALINGBLOCKS2(50 + (step*50/100), dt);
  }  
}


void ANIMATIONFINISH(int step, float dt)
{
  if(displaymanager_type == DISPLAYTYPE_3D)
  {
    FALINGBLOCKS2(50 - (step*50/100), dt);
  }
}


APP *APP_CREATE()
{
  APP *v = malloc(sizeof(APP));
  if(!v)
  {
    return NULL;
  }
  memset(v, 0, sizeof(APP));
  
  InitAudioDevice();
  SetMasterVolume(1.0f); 
  
  const char *mode = COMMONS_GETENVIROMENTOR("PERSONACLIENT_DISPLAYMODE", "3d");
  if(strcmp("text", mode) == 0)
  {
    DISPLAYMANAGER_SELECTTEXT();  
  }
  else
  {
    DISPLAYMANAGER_SELECT3D();
  }
  
  v->display = DISPLAY_CREATE("Yvonta Persona Cloning App");
  if(!v->display)
  {
    free(v);
    return NULL;
  }
  
  v->sm = STATEMANAGER_CREATE(
    STATETYCHO_START, 
    STATETYCHO_FINISH, 
    STATETYCHO_RENDER,
    ANIMATIONSTART,
    ANIMATIONFINISH,
    1
  );
  if(!v->sm)
  {
    free(v);
    return NULL;
  }

  return v;
}

void APP_DESTROY(APP *v)
{
  if(!v)
  {
    return;
  }
    
  if(v->display)
  {
    DISPLAY_DESTROY(v->display);
    v->display = NULL;
  }
  
  CloseAudioDevice();
      
  free(v);
}

BOOL APP_TICK(APP *v)
{
  if(!v || !v->sm)
  {
    return FALSE;
  }
  
  DISPLAY_BEGIN(v->display);
  
  STATEMANAGER_RENDER(v->sm, v->display, GetFrameTime());

  DISPLAY_END(v->display);

  return !DISPLAY_SHOULDCLOSE(v->display);
}

