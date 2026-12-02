#include "deuscloud.h"


DEUSCLOUD *DEUSCLOUD_CREATE(int count) 
{
  DEUSCLOUD *v = malloc(sizeof(DEUSCLOUD));
  if(!v)
  {
    return NULL;
  }
  memset(v, 0, sizeof(DEUSCLOUD));

  v->pCount = count;
  v->particles = (DEUSCLOUDPARTICLE *)calloc((size_t)count, sizeof(DEUSCLOUDPARTICLE));
  if(!v->particles) 
  {
    v->pCount = 0;
    free(v);
    return NULL;
  }

  Image img = GenImageGradientRadial(64, 64, 0.5f, WHITE, BLANK);
  v->cloudTex = LoadTextureFromImage(img);
  UnloadImage(img);
  if(v->cloudTex.id == 0)
  {
    return NULL;
  }
  
  for(int i = 0; i < count; i++) 
  {
    // Gaussian distribution: creates a clumpy cloud shape
    v->particles[i].origin = (Vector3){ 
        (float)(GetRandomValue(-50, 50) + GetRandomValue(-50, 50)) / 20.0f,
        (float)(GetRandomValue(-50, 50) + GetRandomValue(-50, 50)) / 20.0f,
        (float)(GetRandomValue(-50, 50) + GetRandomValue(-50, 50)) / 20.0f
    };
    v->particles[i].position = v->particles[i].origin;
    v->particles[i].size = (float)GetRandomValue(5, 15) / 10.0f;
  }
  return v;
}

void DEUSCLOUD_DESTROY(DEUSCLOUD *v) 
{
  if(!v)
  {
    return;
  }
  
  if(v->particles) 
  {
    free(v->particles);
    v->particles = NULL;
  }
  v->pCount = 0;
  if(v->cloudTex.id > 0) 
  {
    UnloadTexture(v->cloudTex);
    v->cloudTex = (Texture2D){ 0 };
  }
  
  free(v);
}

void DEUSCLOUD_UPDATE(DEUSCLOUD *v, float volume, VOWEL vowel, float dt) 
{ 
  if(!v || v->pCount <= 0 || !v->particles || v->cloudTex.id == 0)
  {
    return;
  }
  
  float time = GetTime();

  // Calculate breathing factor: oscillate between 0.9 and 1.1
  // Adjust 0.5f for speed and 0.1f for intensity
  float breathing = 1.0f + sinf(time * 1.5f) * 0.1f;

  for(int i = 0; i < v->pCount; i++) 
  {
    // 1. Slow drifting motion
    Vector3 drift = {
      sinf(time * 0.2f + i) * 2.2f,
      cosf(time * 0.3f + i) * 2.2f,
      sinf(time * 0.1f + i) * 2.2f
    };

    // 2. Apply breathing to the origin
    Vector3 breathedOrigin = Vector3Scale(v->particles[i].origin, breathing);
    Vector3 target = Vector3Add(breathedOrigin, drift);

    // 3. Vowel Shaping Logic (Existing)
    if(vowel == VOWEL_O) 
    {
      Vector3 dir = Vector3Normalize(v->particles[i].position);
      target = Vector3Add(target, Vector3Scale(dir, 2.0f + volume * 3.0f));
    }
    else if(vowel == VOWEL_A) 
    {
      target.y += (v->particles[i].position.y > 0 ? 3.0f : -3.0f) * (1.0f + volume);
    } 
    else if(vowel == VOWEL_E)
    {
      target.x += (v->particles[i].position.x > 0 ? 4.0f : -4.0f) * (1.0f + volume);
    }

    v->particles[i].position = Vector3Lerp(v->particles[i].position, target, 3.0f * dt);

    // 4. Dynamic Pulse coloring (Existing)
    float glow = volume * 150.0f;
    v->particles[i].color = (Color){ 
      (unsigned char)(40 + glow * 0.5f), 
      (unsigned char)(60 + glow), 
      (unsigned char)(120 + glow), 
      100 
    };
  }
}

/* Must be called inside the same BeginMode3D(camera) as the rest of the scene.
 * Nested BeginMode3D + EndMode3D here pops to 2D and breaks drawing (cloud vanishes). */
void DEUSCLOUD_DRAW(DEUSCLOUD *v, void *display) 
{
  if(!v || v->pCount <= 0 || !v->particles || v->cloudTex.id == 0)
  {
    return;
  }  
  
  rlDisableDepthMask();
  rlDisableDepthTest();
  BeginBlendMode(BLEND_ADDITIVE);
  for(int i = 0; i < v->pCount; i++) 
  {
    DrawBillboard(((DISPLAY3D*)display)->camera, v->cloudTex, v->particles[i].position, v->particles[i].size, v->particles[i].color);
  }
  EndBlendMode();
  rlEnableDepthTest();
  rlEnableDepthMask();
}
