#pragma once

#if defined(PLATFORM_ANDROID)

#include "raylib.h"
#include "rlgl.h"
#include <jni.h>
#include <android_native_app_glue.h>
#include <android/native_window.h>
#include <EGL/egl.h>
#include "rcamera.h"
#include "math.h"
#include "raymath.h"

// FLAG_KEEP_SCREEN_ON = WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON (0x00000080)
#define FLAG_KEEP_SCREEN_ON 0x00000080

void SetKeepScreenOn(struct android_app *app, bool keepOn);
void SyncAndroidWindowSize(struct android_app *app);
void SyncAndroidViewport(void);


struct android_app; // Forward declaration
struct android_app *GetAndroidApp(void);


void RequestAndroidPermissions(struct android_app* app) 
{
    // Temporarily disabled to avoid runtime permission UI stealing focus
    // and leaving the app on a black screen behind it. We rely on the
    // manifest-declared RECORD_AUDIO permission instead.
    (void)app;
}

orientation fix in raylib/src/platforms/rcore_android.c

static void AndroidUpdateWindowSize(void)
{
    if ((platform.app == NULL) || (platform.app->window == NULL) || (platform.device == EGL_NO_DISPLAY)) return;

    int winWidth = ANativeWindow_getWidth(platform.app->window);
    int winHeight = ANativeWindow_getHeight(platform.app->window);
    if ((winWidth <= 0) || (winHeight <= 0)) return;

    EGLint surfWidth = 0;
    EGLint surfHeight = 0;
    if (platform.surface != EGL_NO_SURFACE)
    {
        eglQuerySurface(platform.device, platform.surface, EGL_WIDTH, &surfWidth);
        eglQuerySurface(platform.device, platform.surface, EGL_HEIGHT, &surfHeight);
    }

    bool sizeChanged = (winWidth != CORE.Window.screen.width) || (winHeight != CORE.Window.screen.height) ||
                       (surfWidth != winWidth) || (surfHeight != winHeight);

    if (sizeChanged)
    {
        if (platform.surface != EGL_NO_SURFACE)
        {
            eglMakeCurrent(platform.device, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
            eglDestroySurface(platform.device, platform.surface);
            platform.surface = EGL_NO_SURFACE;
        }

        ANativeWindow_setBuffersGeometry(platform.app->window, 0, 0, 0);

        platform.surface = eglCreateWindowSurface(platform.device, platform.config, platform.app->window, NULL);
        if (platform.surface != EGL_NO_SURFACE)
        {
            eglMakeCurrent(platform.device, platform.surface, platform.surface, platform.context);
            eglQuerySurface(platform.device, platform.surface, EGL_WIDTH, &surfWidth);
            eglQuerySurface(platform.device, platform.surface, EGL_HEIGHT, &surfHeight);
        }

        int finalW = (surfWidth > 0) ? surfWidth : winWidth;
        int finalH = (surfHeight > 0) ? surfHeight : winHeight;

        CORE.Window.screen.width = finalW;
        CORE.Window.screen.height = finalH;
        CORE.Window.render.width = finalW;
        CORE.Window.render.height = finalH;
        CORE.Window.currentFbo.width = finalW;
        CORE.Window.currentFbo.height = finalH;

        rlDrawRenderBatchActive();
        rlViewport(0, 0, finalW, finalH);
    
    
	EGLDisplay display = eglGetCurrentDisplay();
	EGLSurface surface = eglGetCurrentSurface(EGL_DRAW);
	if ((display == EGL_NO_DISPLAY) || (surface == EGL_NO_SURFACE)) return;

	EGLint w = 0, h = 0;
	eglQuerySurface(display, surface, EGL_WIDTH, &w);
	eglQuerySurface(display, surface, EGL_HEIGHT, &h);
	if ((w <= 0) || (h <= 0)) return;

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
static void AndroidCommandCallback(struct android_app *app, int32_t cmd)
{
    switch (cmd)
    {
        // ... 

        case APP_CMD_WINDOW_RESIZED:
        case APP_CMD_CONFIG_CHANGED:
        {
            AndroidUpdateWindowSize();
        } break;
        default: break;
    }
}

#endif




