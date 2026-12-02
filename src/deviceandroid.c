#include "deviceandroid.h"

#if defined(PLATFORM_ANDROID)

#include "raylib.h"
#include <jni.h>
#include <android/native_window.h>
#include <android_native_app_glue.h>

#define FLAG_KEEP_SCREEN_ON 0x00000080

bool ClearJniException(JNIEnv *env)
{
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionDescribe(env);
        (*env)->ExceptionClear(env);
        return true;
    }
    return false;
}

void SetKeepScreenOn(struct android_app *app, bool keepOn)
{
    if (!app || !app->activity || !app->activity->vm || !app->activity->clazz) return;

    JavaVM *vm = app->activity->vm;
    JNIEnv *env = NULL;
    jint res = (*vm)->GetEnv(vm, (void **)&env, JNI_VERSION_1_6);
    bool attached = false;

    if (res == JNI_EDETACHED) {
        if ((*vm)->AttachCurrentThread(vm, &env, NULL) != JNI_OK) return;
        attached = true;
    } else if (res != JNI_OK) {
        return;
    }

    jobject activity = app->activity->clazz;
    jclass activityClass = (*env)->GetObjectClass(env, activity);
    if (!activityClass || ClearJniException(env)) goto cleanup_env;

    jmethodID getWindow = (*env)->GetMethodID(env, activityClass, "getWindow", "()Landroid/view/Window;");
    if (!getWindow || ClearJniException(env)) goto cleanup_activity_class;

    jobject window = (*env)->CallObjectMethod(env, activity, getWindow);
    if (!window || ClearJniException(env)) goto cleanup_activity_class;

    jclass windowClass = (*env)->GetObjectClass(env, window);
    if (!windowClass || ClearJniException(env)) goto cleanup_window;

    jmethodID flagMethod = (*env)->GetMethodID(
        env,
        windowClass,
        keepOn ? "addFlags" : "clearFlags",
        "(I)V"
    );
    if (!flagMethod || ClearJniException(env)) goto cleanup_window_class;

    (*env)->CallVoidMethod(env, window, flagMethod, (jint)FLAG_KEEP_SCREEN_ON);
    ClearJniException(env);

cleanup_window_class:
    (*env)->DeleteLocalRef(env, windowClass);
cleanup_window:
    (*env)->DeleteLocalRef(env, window);
cleanup_activity_class:
    (*env)->DeleteLocalRef(env, activityClass);
cleanup_env:
    if (attached) {
        (*vm)->DetachCurrentThread(vm);
    }
}

#endif

#if defined(PLATFORM_ANDROID)
    #include <android/native_activity.h>
    #include <android_native_app_glue.h>
    #include <android/window.h>
    #include <jni.h>
    
    #include "deviceandroid.h"
#endif

#if defined(PLATFORM_ANDROID)
#include <sys/system_properties.h>
#include <stdlib.h>

// Deze functie moet BOVEN StartAudioService staan
int GetAndroidSdkVersion(void) {
    char sdk_ver_str[PROP_VALUE_MAX];
    int len = __system_property_get("ro.build.version.sdk", sdk_ver_str);
    if (len <= 0) return 0;
    return atoi(sdk_ver_str);
}
#endif


#if defined(PLATFORM_ANDROID)
#include <android/native_activity.h>
#include <android_native_app_glue.h>
#include <jni.h>

void StartAudioService(struct android_app* app) {
    if (!app || !app->activity) return;

    __android_log_write(ANDROID_LOG_INFO, "DonkeyJNI", "StartAudioService start...");

    ANativeActivity* activity = app->activity;
    JavaVM* jvm = activity->vm;
    JNIEnv* env = NULL;

    // Attach thread
    (*jvm)->AttachCurrentThread(jvm, &env, NULL);

    // 1. Get the Activity class and find getClassLoader
    jclass activityClass = (*env)->GetObjectClass(env, activity->clazz);
    jmethodID getClassLoader = (*env)->GetMethodID(env, activityClass, "getClassLoader", "()Ljava/lang/ClassLoader;");
    
    // 2. Call activity.getClassLoader()
    jobject classLoader = (*env)->CallObjectMethod(env, activity->clazz, getClassLoader);
    
    // 3. Find the loadClass method in the ClassLoader
    jclass classLoaderClass = (*env)->FindClass(env, "java/lang/ClassLoader");
    jmethodID loadClass = (*env)->GetMethodID(env, classLoaderClass, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");

    // 4. Use the ClassLoader to find your specific class
    jstring className = (*env)->NewStringUTF(env, "com.yvonta.donkeyaicloning.AudioService");
    jclass audioServiceClass = (jclass)(*env)->CallObjectMethod(env, classLoader, loadClass, className);

    // CHECK FOR EXCEPTION IMMEDIATELY
    if ((*env)->ExceptionCheck(env)) {
        __android_log_write(ANDROID_LOG_ERROR, "DonkeyJNI", "AudioService class NOT FOUND via ClassLoader!");
        (*env)->ExceptionDescribe(env);
        (*env)->ExceptionClear(env);
        // Do not proceed!
    } else if (audioServiceClass != NULL) {
        // 5. Look for the STATIC method "start"
        // Note: Ensure the Java method is: public static void start(Activity activity)
        jmethodID startMethod = (*env)->GetStaticMethodID(env, audioServiceClass, "start", "(Landroid/app/Activity;)V");

        if (startMethod == NULL || (*env)->ExceptionCheck(env)) {
            __android_log_write(ANDROID_LOG_ERROR, "DonkeyJNI", "Static method 'start' not found!");
            (*env)->ExceptionClear(env);
        } else {
            // 6. Call the method
            (*env)->CallStaticVoidMethod(env, audioServiceClass, startMethod, activity->clazz);
            __android_log_write(ANDROID_LOG_INFO, "DonkeyJNI", "AudioService started successfully!");
        }
    }

    // Cleanup
    (*env)->DeleteLocalRef(env, className);
    (*env)->DeleteLocalRef(env, activityClass);
    // Don't detach if this thread is managed by native_app_glue and needs to stay attached
}
#endif

