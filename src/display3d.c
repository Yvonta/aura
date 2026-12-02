#include "display3d.h"

DISPLAY3D *DISPLAY3D_CREATE(char *title)
{
  DISPLAY3D *v = malloc(sizeof(DISPLAY3D));
  if(!v)
  {
    return NULL;
  }
  memset(v, 0, sizeof(DISPLAY3D));
  
#if defined(PLATFORM_ANDROID)
    v->app = GetAndroidApp();
    if(v->app) 
    {
      RequestAndroidPermissions(v->app);
    }  
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI | FLAG_WINDOW_RESIZABLE);
    InitWindow(0, 0, title);
    if(v->app)
    {
      SetKeepScreenOn(v->app, true);
    }
    SetTargetFPS(60);
#elif defined(__ARM_NEON) || defined(__aarch64__)
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI | FLAG_WINDOW_RESIZABLE);
    InitWindow(0, 0, title);
    SetTargetFPS(60);
#else
    SetConfigFlags(FLAG_VSYNC_HINT |FLAG_WINDOW_HIGHDPI | FLAG_MSAA_4X_HINT | FLAG_WINDOW_TOPMOST | FLAG_WINDOW_UNDECORATED);
    InitWindow(GetScreenWidth(), GetScreenHeight(), title);
    SetTargetFPS(60);
#endif

  v->camera.position   = (Vector3){ 0.0f, 1.5f, 8.0f };
  v->camera.target     = (Vector3){ 0.0f, 1.5f, 0.0f };
  v->camera.up         = (Vector3){ 0.0f, 1.0f, 0.0f };
  v->camera.fovy       = 90.0f;
  v->camera.projection = CAMERA_PERSPECTIVE;   

  return v;
}

void DISPLAY3D_DESTROY(DISPLAY3D *v)
{
  if(!v)
  {
    return;
  }
  
  CloseWindow();

  free(v);
}

int DISPLAY3D_SHOULDCLOSE(DISPLAY3D *v)
{
  return WindowShouldClose();
}

void DISPLAY3D_BEGIN(DISPLAY3D *v)
{ 
  BeginDrawing();
  Color topBlue   = (Color){ 10, 32, 68, 255 };
  Color horizonBlue = (Color){ 46, 98, 156, 255 };
  DrawRectangleGradientV(0, 0, GetScreenWidth(), GetScreenHeight(), topBlue, horizonBlue);
}

void DISPLAY3D_END(DISPLAY3D *v)
{
  EndDrawing();
}

int DISPLAY3D_WIDTH(DISPLAY3D *v)
{ 
  return GetScreenWidth();
}

int DISPLAY3D_HEIGHT(DISPLAY3D *v)
{
  return GetScreenHeight();
}

void DISPLAY3D_BEGIN3D(DISPLAY3D *v)
{ 
  BeginMode3D(v->camera);
}

void DISPLAY3D_END3D(DISPLAY3D *v)
{ 
  EndMode3D();
}



