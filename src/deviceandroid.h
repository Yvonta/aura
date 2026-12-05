#pragma once

#if defined(PLATFORM_ANDROID)

#include "raylib.h"
#include "rlgl.h"
#include <jni.h>
#include <android_native_app_glue.h>
#include <android/native_window.h>
#include <android/log.h>
#include <EGL/egl.h>
#include "rcamera.h"
#include <math.h>
#include "raymath.h"

// FLAG_KEEP_SCREEN_ON = WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON (0x00000080)
#define FLAG_KEEP_SCREEN_ON 0x00000080

void SetKeepScreenOn(struct android_app *app, bool keepOn);
void SyncAndroidWindowSize(struct android_app *app);
void SyncAndroidViewport(void);

struct android_app *GetAndroidApp(void);

static inline void RequestAndroidPermissions(struct android_app *app)
{
    // Temporarily disabled to avoid runtime permission UI stealing focus
    // and leaving the app on a black screen behind it. We rely on the
    // manifest-declared RECORD_AUDIO permission instead.
    (void)app;
}

// orientation sync without accessing internal raylib platform/CORE structs
static inline void AndroidUpdateWindowSize(struct android_app *app)
{
    if (app == NULL) app = GetAndroidApp();
    if ((app == NULL) || (app->window == NULL)) return;

    int winWidth = ANativeWindow_getWidth(app->window);
    int winHeight = ANativeWindow_getHeight(app->window);
    if ((winWidth <= 0) || (winHeight <= 0)) return;

    EGLDisplay display = eglGetCurrentDisplay();
    EGLSurface surface = eglGetCurrentSurface(EGL_DRAW);
    if ((display == EGL_NO_DISPLAY) || (surface == EGL_NO_SURFACE)) return;

    EGLint surfWidth = 0;
    EGLint surfHeight = 0;
    eglQuerySurface(display, surface, EGL_WIDTH, &surfWidth);
    eglQuerySurface(display, surface, EGL_HEIGHT, &surfHeight);

    bool sizeChanged = (winWidth != GetScreenWidth()) || (winHeight != GetScreenHeight()) ||
                       (surfWidth != winWidth) || (surfHeight != winHeight);

    if (sizeChanged)
    {
        ANativeWindow_setBuffersGeometry(app->window, 0, 0, 0);

        eglQuerySurface(display, surface, EGL_WIDTH, &surfWidth);
        eglQuerySurface(display, surface, EGL_HEIGHT, &surfHeight);

        int w = (surfWidth > 0) ? surfWidth : winWidth;
        int h = (surfHeight > 0) ? surfHeight : winHeight;

        rlDrawRenderBatchActive();
        rlViewport(0, 0, w, h);

        rlMatrixMode(RL_PROJECTION);
        rlLoadIdentity();
        rlOrtho(0.0, (double)w, (double)h, 0.0, -1.0, 1.0);

        rlMatrixMode(RL_MODELVIEW);
        rlLoadIdentity();
    }
}

// ANDROID: Process activity lifecycle commands
static inline void AndroidCommandCallback(struct android_app *app, int32_t cmd)
{
    switch (cmd)
    {
        case APP_CMD_WINDOW_RESIZED:
        case APP_CMD_CONFIG_CHANGED:
        {
            AndroidUpdateWindowSize(app);
        } break;
        default: break;
    }
}

#endif
