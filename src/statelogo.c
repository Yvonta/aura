#include "statelogo.h"

#define STATELOGO_STEPMEMORY 0
#define STATELOGO_STEPCAMERA 20
#define STATELOGO_STEPYVONTA 50
#define STATELOGO_STEPMARLON 70
#define STATELOGO_LIGHTS 80

typedef struct {
    Camera camera;
    CUBESPLASH *yvontasplash;
    CUBESPLASH *marlonsplash;
    LCUSRELAY *lights;
} STATELOGO;

STATELOGO *statelogo;

const char *getenv_or2(const char *name, const char *default_value) 
{
    const char *value = getenv(name);
    return (value != NULL) ? value : default_value;
}

CRESULT STATELOGO_START(int step)
{
    switch(step)
    {
        case STATELOGO_STEPMEMORY:
        {
            statelogo = (STATELOGO *)malloc(sizeof(STATELOGO));
            if(!statelogo)
            {
                return CFAILED;
            }
            memset(statelogo, 0, sizeof(STATELOGO));
        } break;
        case STATELOGO_STEPCAMERA:
        {
            statelogo->camera.position   = (Vector3){ 0.0f, 0.0f, 12.0f };
            statelogo->camera.target     = (Vector3){ 0.0f, 0.0f, 0.0f };
            statelogo->camera.up         = (Vector3){ 0.0f, 1.0f, 0.0f };
            statelogo->camera.fovy       = 90.0f;
            statelogo->camera.projection = CAMERA_PERSPECTIVE;
            return CSUCCESS;
        } break;
        case STATELOGO_STEPYVONTA:
        {
            statelogo->yvontasplash = CUBESPLASH_CREATE();
            if(!statelogo->yvontasplash)
            {
                return CFAILED;
            }
            int datasize = 0;
            unsigned char *filedata = LoadFileData("images/yvontac.png", &datasize);
            if (filedata == NULL)
            {
                CUBESPLASH_DESTROY(statelogo->yvontasplash);
                statelogo->yvontasplash = NULL;
                return CFAILED;
            } 
            if(CUBESPLASH_FROMMEMORY(statelogo->yvontasplash, ".png", filedata, datasize, 3.0f, 42, 0.f) == CFAILED)
            {
                CUBESPLASH_DESTROY(statelogo->yvontasplash);
                statelogo->yvontasplash = NULL;
                UnloadFileData(filedata);
                return CFAILED;
            }
            UnloadFileData(filedata);
        } break;
        case STATELOGO_STEPMARLON:
        {
            /*statelogo->marlonsplash = cubesplash_create();
            if(!statelogo->marlonsplash)
            {
                return CFAILED;
            }
            int datasize = 0;
            unsigned char *filedata = LoadFileData("images/marlon.png", &datasize);
            if (filedata == NULL)
            {
                cubesplash_destroy(statelogo->marlonsplash);
                statelogo->marlonsplash = NULL;
                return CFAILED;
            }
            if(cubesplash_frommemory(statelogo->marlonsplash, ".png", filedata, datasize, 2.0f, 64, -2.f) == CFAILED)
            {
                cubesplash_destroy(statelogo->marlonsplash);
                statelogo->marlonsplash = NULL;
                UnloadFileData(filedata);
                return CFAILED;
            }
            UnloadFileData(filedata);*/
        } break;
        case STATELOGO_LIGHTS:
        {
          const char *isenable = getenv_or2("PERSONACLIENT_LCUSRELAYENABLE", "false");
          const char *device = getenv_or2("PERSONACLIENT_LCUSRELAYDEVICE", "/dev/ttyUSB0");
          if(isenable && device && strcmp((char*)isenable, "true") == 0)
          {
            statelogo->lights = LCUSRELAY_CREATE((char*)device, 1);
          }        
          if(statelogo->lights)
          {
            LCUSRELAY_SET(statelogo->lights, true);
          }   
        } break;
    }
    return CSUCCESS;
}

CRESULT STATELOGO_FINISH(int step)
{
    switch(step)
    {
        case STATELOGO_STEPMEMORY:
        {
            free(statelogo);
            statelogo = NULL;
        } break;
        case STATELOGO_STEPCAMERA:
        {
            
        } break;
        case STATELOGO_STEPYVONTA:
        {  
            CUBESPLASH_DESTROY(statelogo->yvontasplash);
            statelogo->yvontasplash = NULL;
        } break;
        case STATELOGO_STEPMARLON:
        {
            //cubesplash_destroy(statelogo->marlonsplash);
            //statelogo->marlonsplash = NULL;
        } break;
        case STATELOGO_LIGHTS:
        {
          if(statelogo->lights)
          {
            LCUSRELAY_DESTROY(statelogo->lights, true);
          }
        } break;
    }
    return CSUCCESS;
}

BOOL STATELOGO_RENDER(void *display, float dt)
{
  //Color topBlue   = (Color){ 10, 32, 68, 255 };
  //Color horizonBlue = (Color){ 46, 98, 156, 255 };
  //DrawRectangleGradientV(0, 0, GetScreenWidth(), GetScreenHeight(), topBlue, horizonBlue);
  
  FALINGBLOCKS2(0, dt);


  CUBESPLASH_UPDATE(statelogo->yvontasplash, dt);
  BeginMode3D(statelogo->camera);
  CUBESPLASH_DRAW(statelogo->yvontasplash, statelogo->camera);
  EndMode3D();
    
  if(statelogo->yvontasplash->timeElapsed > 5.f)
  { 
    return FALSE;
  }
    
  return TRUE;
}
