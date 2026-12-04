#include "statetycho.h"

//#define MINIAUDIO_IMPLEMENTATION
//#include "miniaudio.h"

#define STREAM_CHUNK_SIZE 2048 // 4096 / 2
#define SAMPLE_RATE 16000
#define PREBUFFER_MIN_FRAMES 16
#define SILENCE_TIMEOUT_SEC 2.0f

#define GAINNUMFRAMES 512

typedef struct {
    WEBSOCKETCLIENTCONFIG wsc;
    WEBSOCKETCLIENT *ws;
    AudioStream audio;
    ma_device mic;
    short *storage;
    short *micstorage;
    RINGBUFFER *audiorb;
    RINGBUFFER *micrb;
    BOOL isprebuffered;
    BOOL isspeaking;
    BOOL once;
    float silenceduration;
    VOWEL vowel;
    VOWEL lastvowel;
    float time;
    float goal;
    BOOL isassistanttalking;
    int outframecount;
    int inframecount;
    double outmax[GAINNUMFRAMES];
    double inmax[GAINNUMFRAMES];
    SUBTITLES *subtitles;
    BOOL micpermissiongranted;
    BOOL micinitialized;
    SpectrumAnalyzer *sa;
    float lasttime;
    float vadthreshold;
    LCUSRELAY *lights;
    
    // voice profile
    BOOL isvoiceprofilefirst;
    float voiceprofile[VOICE_NUM_BANDS];
    float firstprofile[VOICE_NUM_BANDS];
    float voiceindicator;
    CLONEMANAGER *clonemanager;
    Camera camera;
    
    float rmsout;
} STATETYCHO;

static STATETYCHO *v = NULL;

double STATETYCHO_MONOTONICSECONDS()
{
  struct timespec ts;
  if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
  {
    return 0.f;
  }
  return (double)(ts.tv_sec + ts.tv_nsec * 1e-9);
}


#ifdef __ANDROID__
#include <jni.h>

static JavaVM *g_vm = NULL;
static jobject g_activity = NULL;

// Forward declaration so STATETYCHO_ON_MIC_PERMISSION_RESULT can call it
static CRESULT STATETYCHO_INIT_MIC(void);

void STATETYCHO_SET_ANDROID_ACTIVITY(JNIEnv *env, jobject activity)
{
    if (!env) return;
    (*env)->GetJavaVM(env, &g_vm);
    if (g_activity)
    {
        (*env)->DeleteGlobalRef(env, g_activity);
        g_activity = NULL;
    }
    if (activity)
    {
        g_activity = (*env)->NewGlobalRef(env, activity);
    }
}

static BOOL statetycho_get_jni_env(JNIEnv **out_env, BOOL *did_attach)
{
    *did_attach = FALSE;
    if (!g_vm || !out_env) return FALSE;

    jint status = (*g_vm)->GetEnv(g_vm, (void **)out_env, JNI_VERSION_1_6);
    if (status == JNI_OK)
    {
        return TRUE;
    }
    if (status == JNI_EDETACHED)
    {
        if ((*g_vm)->AttachCurrentThread(g_vm, out_env, NULL) == JNI_OK)
        {
            *did_attach = TRUE;
            return TRUE;
        }
    }
    return FALSE;
}

static void ANDROID_REQUEST_MIC_PERMISSION(void)
{
    JNIEnv *env = NULL;
    BOOL did_attach = FALSE;
    if (!statetycho_get_jni_env(&env, &did_attach) || !g_activity) return;

    jclass cls = (*env)->GetObjectClass(env, g_activity);
    if (cls)
    {
        jmethodID mid = (*env)->GetMethodID(env, cls, "requestMicPermission", "()V");
        if (mid)
        {
            (*env)->CallVoidMethod(env, g_activity, mid);
        }
        (*env)->DeleteLocalRef(env, cls);
    }

    if (did_attach && g_vm)
    {
        (*g_vm)->DetachCurrentThread(g_vm);
    }
}

void STATETYCHO_ON_MIC_PERMISSION_RESULT(BOOL granted)
{
    if (!v) return;
    v->micpermissiongranted = granted;
    if (granted)
    {
        STATETYCHO_INIT_MIC();
    }
}

JNIEXPORT void JNICALL
Java_com_yvonta_personaclient_MainActivity_nativeSetActivity(JNIEnv *env, jobject thiz)
{
    STATETYCHO_SET_ANDROID_ACTIVITY(env, thiz);
}

JNIEXPORT void JNICALL
Java_com_yvonta_personaclient_MainActivity_nativeOnMicPermissionResult(JNIEnv *env, jobject thiz, jboolean granted)
{
    (void)env;
    (void)thiz;
    STATETYCHO_ON_MIC_PERMISSION_RESULT(granted ? TRUE : FALSE);
}
#endif

void STATETYCHO_MICCALLBACK(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount)
{
  STATETYCHO *state = (STATETYCHO *)pDevice->pUserData;
  if (!state || !pInput) return;
   
  float now = STATETYCHO_MONOTONICSECONDS();
  float dt = now - v->lasttime;
  state->lasttime = now;
  if(state->sa)
  {
    Spectrum_Update(state->sa, pInput, frameCount, dt);
  }
 
  if(v->isassistanttalking)
  {
     return;
  }
  
  const short *inputsamples = (const short *)pInput;  
  
  float sum = 0.0f;
  for (int i = 0; i < frameCount; i++)
  {
      float sample = (float)inputsamples[i] / 32768.0f;
      sum += sample * sample;
  }
  float rms = sqrtf(sum / frameCount);

  float chunkduration = (float)frameCount / 16000.0f;

  if (rms >= v->vadthreshold)
  {
     v->isspeaking = TRUE;
     v->silenceduration = 0.0f;
     v->once = TRUE;
  } 
  else
  {
    v->silenceduration += chunkduration;    
    if (v->silenceduration > SILENCE_TIMEOUT_SEC)
    {
      v->isspeaking = FALSE;
      v->silenceduration = 0.0f;
      if(v->once)
      {
        v->once = FALSE;
        WEBSOCKETCLIENT_SENDEND(v->ws);
      }
    }
  }
  
  if(v->isspeaking && RINGBUFFER_AVAILABLEWRITE(state->micrb) >= (int)frameCount)
  {
    //extract_voice_profile_s16((const short *)inputsamples, frameCount, 16000, 512, 256, 500.0f, v->voiceprofile);
    //if(v->isvoiceprofilefirst)
    //{
    //  memcpy(v->firstprofile, v->voiceprofile, VOICE_NUM_BANDS * sizeof(float));
    //  v->isvoiceprofilefirst = FALSE;
    //}
    //v->voiceindicator = voice_similarity_s16(v->voiceprofile, v->firstprofile);

    //E("%i=%f", v->voiceindicator >= 0.94f, v->voiceindicator);
    /*   
    if(v->voiceindicator >= 0.94f)
    {*/
      short samples[STREAM_CHUNK_SIZE];
      int len = frameCount;
      if(len > STREAM_CHUNK_SIZE)
      {
        return;
      }
      memcpy(samples, inputsamples, (size_t)len * sizeof(short));
      AUDIOGAIN_FILTER(samples, len, v->inframecount++, v->inmax, GAINNUMFRAMES);
      RINGBUFFER_WRITE(state->micrb, samples, len);

    /*}*/
  }
}

// 1. Dedicated Audio Callback running on Raylib's internal audio thread (Rock-solid timing)
void STATETYCHO_AUDIOCALLBACK(void *buffer, unsigned int frames)
{
    short *out = (short *)buffer;

    if (!v || !v->audiorb) 
    {
        memset(buffer, 0, frames * sizeof(short));
        return;
    }

    // Check if we have enough pre-buffered data to start/continue playing
    if (!v->isprebuffered)
    {
        if (RINGBUFFER_AVAILABLEREAD(v->audiorb) >= PREBUFFER_MIN_FRAMES)
        {
            v->isprebuffered = TRUE;
        }
        else
        {
            // Still waiting to fill buffer: output silence
            memset(buffer, 0, frames * sizeof(short));
            v->vowel = VOWEL_NONE;
            v->isassistanttalking = FALSE;
            return;
        }
    }

    int available = RINGBUFFER_AVAILABLEREAD(v->audiorb);
    v->isassistanttalking = (available > 0);

    if (available >= frames)
    {
        // Read the exact number of frames Raylib's audio thread is asking for
        RINGBUFFER_READ(v->audiorb, out, frames);
	
	// RMS
	float sum = 0.0f;
	for (int i = 0; i < frames; i++)
	{
	      float sample = (float)out[i] / 32768.0f;
	      sum += sample * sample;
	}
	v->rmsout = sqrtf(sum / frames);

        v->vowel = VOWELDETECTOR_ANALIZEFROMPCM((const short *)out, (int)frames, SAMPLE_RATE);
        AUDIOGAIN_FILTER(out, frames, v->outframecount++, v->outmax, GAINNUMFRAMES);
    }
    else
    {
        // Buffer Underrun: We ran out of data from the network
        // Zero out the buffer to prevent static/garbage noise, and trigger re-buffering
        memset(buffer, 0, frames * sizeof(short));
        if (available > 0)
        {
          RINGBUFFER_READ(v->audiorb, out, available);

          // RMS
	  float sum = 0.0f;
	  for (int i = 0; i < frames; i++)
	  {
	      float sample = (float)out[i] / 32768.0f;
	      sum += sample * sample;
	  }
	  v->rmsout = sqrtf(sum / frames);


          v->vowel = VOWELDETECTOR_ANALIZEFROMPCM((const short *)out, available, SAMPLE_RATE);
          AUDIOGAIN_FILTER(out, available, v->outframecount++, v->outmax, GAINNUMFRAMES);
        }
        v->isprebuffered = FALSE; 
    }
}

static CRESULT STATETYCHO_INIT_MIC(void)
{
    if (!v || v->micinitialized)
    {
        return CSUCCESS;
    }

    int samplesnum = 16000 * 120;
    v->micstorage = malloc(samplesnum * sizeof(short));
    if (!v->micstorage)
    {
        return CFAILED;
    }
    v->micrb = RINGBUFFER_CREATE(v->micstorage, samplesnum, 1);

    ma_device_config micconfig = ma_device_config_init(ma_device_type_capture);
    micconfig.capture.format   = ma_format_s16;
    micconfig.capture.channels = 1;
    micconfig.sampleRate       = 16000;
    micconfig.dataCallback     = STATETYCHO_MICCALLBACK;
    micconfig.pUserData        = v;

    ma_result res = ma_device_init(NULL, &micconfig, &v->mic);
    if (res != MA_SUCCESS)
    {
        E("[Audio Error]: ma_device_init failed (%d)", res);
        return CFAILED;
    }

    res = ma_device_start(&v->mic);
    if (res != MA_SUCCESS)
    {
        E("[Audio Error]: ma_device_start failed (%d)", res);
        ma_device_uninit(&v->mic);
        return CFAILED;
    }

    v->micinitialized = TRUE;
    return CSUCCESS;
}


void STATETYCHO_ONRECEIVE(struct lws *wsi, BUSPACKAGE *bp)
{
    if(!wsi || !bp) 
    {
        return;
    }
    
    if (bp->type == 1) 
    { 
        E("[Text Received]: %.*s", (int)bp->payloadlen, bp->payload);
        bp->payload[bp->payloadlen] = '\0';
        SUBTITLES_PUSH(v->subtitles, bp->payload); 
    } 
    else if (bp->type == 2) 
    { 
        int incomingsamples = bp->payloadlen / sizeof(short);
        
        // Push incoming websocket audio packets straight into the ring buffer
        if(RINGBUFFER_AVAILABLEWRITE(v->audiorb) >= incomingsamples) 
        {
            RINGBUFFER_WRITE(v->audiorb, (const short *)bp->payload, incomingsamples);
        }
        else
        {
            E("[Audio Warning]: Ring buffer full, dropping %d samples!", incomingsamples);
        }
    }
}

CRESULT STATETYCHO_START(int step)
{
    switch(step)
    {
        case 0:
        {
            v = malloc(sizeof(STATETYCHO));
            if(!v)
            {
                return CFAILED;
            }
            memset(v, 0, sizeof(STATETYCHO));          
        } break;
        case 10:
        { 
            v->wsc.host = COMMONS_GETENVIROMENTOR("PERSONACLIENT_HOST", "yvonta.net");
            if(!COMMONS_PARSEINT(COMMONS_GETENVIROMENTOR("PERSONACLIENT_PORT", "8078"), &v->wsc.port))
            {   
              v->wsc.port = 8078; 
            }  
            v->wsc.path = "/";
            if(!COMMONS_PARSEINT(COMMONS_GETENVIROMENTOR("PERSONACLIENT_SSL", "1"), &v->wsc.use_ssl))
            {   
              v->wsc.use_ssl = 1;  
            } 
            v->wsc.user_data = v;
            v->wsc.onreceivefun = STATETYCHO_ONRECEIVE;
            v->ws = WEBSOCKETCLIENT_CREATE(&v->wsc);
            if(!v->ws)
            {
                return CFAILED;
            }
        } break; 
        case 20:
        {
          v->sa = Spectrum_Init();
          if(!v->sa)
          {
            return CFAILED; 
          }
        } break;
        case 30:
        {
            v->isprebuffered = FALSE;
            int samplesnum = 16000 * 600; // 10 min capacity
            v->storage = malloc(samplesnum * sizeof(short));
            if(!v->storage)
            {
                return CFAILED;
            }
            v->audiorb = RINGBUFFER_CREATE(v->storage, samplesnum, 1);
            
            v->audio = LoadAudioStream(SAMPLE_RATE, 16, 1);
                        
            // Bind the hardware-timed audio callback
            SetAudioStreamCallback(v->audio, STATETYCHO_AUDIOCALLBACK);
            
            PlayAudioStream(v->audio);
        } break;
        case 40:
        {
           if(!COMMONS_PARSEFLOAT(COMMONS_GETENVIROMENTOR("PERSONACLIENT_THRESHOLD", "0.02f"), &v->vadthreshold))
           {   
              v->vadthreshold = 0.02f; 
           }  
#ifndef __ANDROID__
            return STATETYCHO_INIT_MIC();
#endif
        } break;
        case 50:
        {
           v->subtitles = SUBTITLES_CREATE();
        } break;
        case 60:
        {
          const char *isenable = COMMONS_GETENVIROMENTOR("PERSONACLIENT_LCUSRELAYENABLE", "false");
          const char *device = COMMONS_GETENVIROMENTOR("PERSONACLIENT_LCUSRELAYDEVICE", "/dev/ttyUSB0");
          if(isenable && device && strcmp((char*)isenable, "true") == 0)
          {
            v->lights = LCUSRELAY_CREATE((char*)device, 1);
          }  
        } break;
        case 70:
        {
          if(displaymanager_type == DISPLAYTYPE_3D)
          {
            v->camera.position   = (Vector3){ 0.0f, 1.5f, 8.0f };
            v->camera.target     = (Vector3){ 0.0f, 1.5f, 0.0f };
            v->camera.up         = (Vector3){ 0.0f, 1.0f, 0.0f };
            v->camera.fovy       = 90.0f;
            v->camera.projection = CAMERA_PERSPECTIVE;   
          }
          v->clonemanager = CLONEMANAGER_CREATE(
            (CLONEMANAGER_BIRTH)CLONEDEUS_BIRTH, 
            (CLONEMANAGER_DIE)CLONEDEUS_DIE,
            (CLONEMANAGER_LIVE)CLONEDEUS_LIVE,
            (CLONEMANAGER_APPEARENCE)CLONEDEUS_APPEARENCE
          );
          if(!v->clonemanager)
          {
            return CFAILED;
          }
        } break;
    }
    return CSUCCESS;
}

CRESULT STATETYCHO_FINISH(int step)
{
    switch(step)
    {
        case 0:
        {
            free(v);
        } break;
        case 10:
        {
            WEBSOCKETCLIENT_DESTROY(v->ws);
            v->ws = NULL;
        } break;
        case 20:
        {
          if(v->sa)
          {
            Spectrum_Free(v->sa);
            v->sa = NULL;
          }
        } break;
        case 30:
        {
            // Note: RemoveAudioStreamCallback isn't strictly required before unloading in Raylib, 
            // but unloading safely tears down the stream.
            UnloadAudioStream(v->audio);
            RINGBUFFER_DESTROY(v->audiorb);
            v->audiorb = NULL;
            free(v->storage);
        } break;
        case 40:
        {
          ma_device_uninit(&v->mic);    
          RINGBUFFER_DESTROY(v->micrb);
          v->micrb = NULL;
          free(v->micstorage);
        } break;
        case 50:
        {
          SUBTITLES_DESTROY(v->subtitles);
          v->subtitles = NULL;
        } break;
        case 60:
        {
          if(v->lights)
          {
            LCUSRELAY_DESTROY(v->lights, true);
          }
        } break;
        case 70:
        {
          CLONEMANAGER_DESTROY(v->clonemanager);
          v->clonemanager = NULL;
        } break;
    }
    return CSUCCESS;
}

BOOL STATETYCHO_RENDER(void *display, float dt)
{
#ifdef __ANDROID__
  static BOOL requestonce = TRUE;        

  if(!v->micpermissiongranted)
  {
      ANDROID_REQUEST_MIC_PERMISSION();
  }
  else if(requestonce)
  {
      STATETYCHO_INIT_MIC();
      requestonce = FALSE;    
  }
#endif

  WEBSOCKETCLIENT_SERVICE(v->ws, -1);

  v->time += dt;
    
  CLONEMANAGER_RENDER(v->clonemanager, display, dt, v->rmsout, v->lastvowel);
    
  if(v->lastvowel != v->vowel && v->time >= v->goal)
  {
    v->lastvowel = v->vowel;
    v->goal = v->time + 0.001f;
  }
  
  if(displaymanager_type == DISPLAYTYPE_3D)
  { 
    // mic display
    int saw = 200;
    int sah = 100;
    int sax = GetScreenWidth() - saw - 200;
    int say = GetScreenHeight() - sah - 200;
    int saspacing = 5;
    float bar_width = (float)(saw-saspacing*2) / VISUAL_BINS;
    Color c1 = GRAY;
    Color c2 = BLACK;
    if(v->isassistanttalking)
    {
      c1 = GREEN;
      c2 = DARKGREEN; 
    }
    else if(v->lights && v->voiceindicator < 0.94f)
    {
      c1 = RED;
      c2 = MAROON;
    }
    else if(v->isspeaking)
    {
      c1 = BLUE;
      c2 = DARKBLUE;
    }
    if(v->lights)
    {
      LCUSRELAY_SET(v->lights, v->isspeaking);
    }

    for(int i = 0; i < VISUAL_BINS; i++) 
    {
      // Calculate height for the main bar
      float h = 0;
      if(v && v->sa) 
      {
        h = v->sa->bins[i] * 10.f;// * 0.25f;
      } 
      if(h > (sah-saspacing*2)) 
      {
        h = (sah-saspacing*2);
      }
      
      // Calculate height for the peak line
      float ph = 0;
      if(v && v->sa) 
      {
        ph = v->sa->peaks[i] * 5.f; // * 0.5f; 
      }
      if(ph > (sah-saspacing*2)) 
      {
        ph = (sah-saspacing*2);
      }
      // Draw the peak line (a thin 2-pixel tall line)
      DrawRectangle(sax + saspacing + i * bar_width, say + saspacing + ((sah-saspacing*2) - ph)/2, bar_width - 2, ph, c2);
      // Draw the main bar
      DrawRectangle(sax + saspacing + i * bar_width, say + saspacing + ((sah-saspacing*2) - h)/2, bar_width - 2, h, c1);
    }
    DrawRectangleLinesEx((Rectangle){sax, say, saw, sah}, 4, c1);            
    
    
    SUBTITLES_UPDATE(v->subtitles, dt);
    SUBTITLES_DRAW(v->subtitles, GetScreenWidth(), GetScreenHeight());
    
    INPUTSWIPEDIRECTION swipe = INPUT_DETECTSWIPE(80.f, 120.f);
    if(swipe != SWIPE_NONE)
    {
      E("SWIPE %i!", (int)swipe);
    } 

    if(IsKeyPressed(KEY_RIGHT) || swipe == SWIPE_LEFT)
    {
      //v->isvoiceprofilefirst = TRUE;
      CLONEMANAGER_SWITCH(
       v->clonemanager,
       (CLONEMANAGER_BIRTH)CLONESANTA_BIRTH, 
       (CLONEMANAGER_DIE)CLONESANTA_DIE,
       (CLONEMANAGER_LIVE)CLONESANTA_LIVE,
       (CLONEMANAGER_APPEARENCE)CLONESANTA_APPEARENCE
      );
      return TRUE;
    }
    if(IsKeyPressed(KEY_LEFT) || swipe == SWIPE_RIGHT)
    {
      //v->isvoiceprofilefirst = TRUE;
      CLONEMANAGER_SWITCH(
        v->clonemanager,
        (CLONEMANAGER_BIRTH)CLONEDEUS_BIRTH, 
        (CLONEMANAGER_DIE)CLONEDEUS_DIE,
        (CLONEMANAGER_LIVE)CLONEDEUS_LIVE,
        (CLONEMANAGER_APPEARENCE)CLONEDEUS_APPEARENCE
      );
      return TRUE;
    }
  } 
    
  if(v->micrb)
  {
    int micavailable = RINGBUFFER_AVAILABLEREAD(v->micrb);
    if(micavailable >= STREAM_CHUNK_SIZE)
    { 
      short sendbuffer[STREAM_CHUNK_SIZE];
      memset(sendbuffer, 0, sizeof(sendbuffer));
      
      if(micavailable > STREAM_CHUNK_SIZE)
      {
        micavailable = STREAM_CHUNK_SIZE;
      }
      RINGBUFFER_READ(v->micrb, sendbuffer, micavailable);
      WEBSOCKETCLIENT_SENDPCM(v->ws, (char*)sendbuffer, micavailable * sizeof(short));
    }
  }
  return TRUE;
}
