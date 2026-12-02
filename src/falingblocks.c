#include "falingblocks.h"

void FALINGBLOCKS(int step, float dt)
{
    if (step < 0) step = 0;
    if (step > 100) step = 100;
    float t = (float)step / 100.0f;

    int w = GetScreenWidth();
    int h = GetScreenHeight();    
    float minDim = (w < h) ? (float)w : (float)h;

    static int initialized = 0;
    static float time = 0.0f;
    static FallingSquare squares[NUM_SQUARES];

    if (!initialized) {
        srand(1337);
        for (int i = 0; i < NUM_SQUARES; i++) {
            float r1 = (float)rand() / (float)RAND_MAX;
            float r2 = (float)rand() / (float)RAND_MAX;
            float r3 = (float)rand() / (float)RAND_MAX;
            float r4 = (float)rand() / (float)RAND_MAX;
            float r5 = (float)rand() / (float)RAND_MAX;

            squares[i].xRatio    = r1; //0.12f + r1 * 0.76f;
            squares[i].size      = minDim * (0.045f + r2 * 0.085f);
            squares[i].y         = -squares[i].size - r3 * (h + squares[i].size * 2.0f);
            squares[i].speed     = minDim * (0.06f + r4 * 0.14f);
            squares[i].driftFreq = 0.6f + r5 * 1.2f;
            squares[i].driftAmp  = minDim * (0.008f + r1 * 0.02f);
            squares[i].phase     = r2 * 6.2831853f;
            squares[i].alpha     = (unsigned char)(28 + (int)(r3 * 52.0f)); // ~11%-31% alpha
        }
        initialized = 1;
    }

    time += dt;

    // Dark minimalist ground so overlapping semi-transparent white squares build softly
    unsigned char bgTone = (unsigned char)(16 + t * 24.0f);
    DrawRectangle(0, 0, w, h, (Color){ bgTone, bgTone, bgTone, 255 });
    Color topBlue   = (Color){ 10, 32, 68, 255 };
    Color horizonBlue = (Color){ 46, 98, 156, 255 };
    DrawRectangleGradientV(0, 0, w, h, topBlue, horizonBlue);



    for (int i = 0; i < NUM_SQUARES; i++) {
        FallingSquare *s = &squares[i];

        // Gentle speed lift as loading progresses
        s->y += s->speed * (0.75f + 0.5f * t) * dt * 2;

        // Wrap back above top edge when past bottom
        if (s->y - s->size > (float)h) {
            float r1 = (float)rand() / (float)RAND_MAX;
            float r2 = (float)rand() / (float)RAND_MAX;
            s->xRatio = r1;//0.12f + r1 * 0.76f;
            s->size   = minDim * (0.045f + r2 * 0.085f);
            s->y      = -s->size - r1 * minDim * 0.25f;
        }

        float driftX = sinf(time * s->driftFreq + s->phase) * s->driftAmp;
        float x = s->xRatio * (float)w + driftX - s->size * 0.5f;

        // Semi-transparent white squares overlapping cleanly
        DrawRectangleRec(
            (Rectangle){ x, s->y, s->size, s->size },
            (Color){ 255, 255, 255, s->alpha }
        );
    }
}

void DrawRotatingLogoY(Model model, Vector3 position, Vector3 scale, Color color, float speedDegPerSec, float *rotationAngle) {
    if (rotationAngle != NULL) {
        *rotationAngle += speedDegPerSec * GetFrameTime();
        if (*rotationAngle >= 360.0f) *rotationAngle -= 360.0f;
        if (*rotationAngle < 0.0f)    *rotationAngle += 360.0f;
    }

    float angle = (rotationAngle != NULL) ? *rotationAngle : 0.0f;

    DrawModelEx(
        model,
        position,
        (Vector3){ 0.0f, 1.0f, 0.0f }, // Rotatie rond de Y-as
        angle,
        scale,
        color
    );
}

/*void FALINGBLOCKS2(int step, float dt)
{
    if (step < 0) step = 0;
    if (step > 100) step = 100;
    float t = (float)step / 100.0f;

    int w = GetScreenWidth();
    int h = GetScreenHeight();
    float cx = (float)w * 0.5f;
    float cy = (float)h * 0.5f;
    float minDim = (w < h) ? (float)w : (float)h;
    float maxRadius = hypotf(cx, cy) + minDim * 0.08f;

    // Begin met een ruim leeg midden; krimpt naarmate t richting 1 gaat
    float startEmptyRadius = minDim * 0.38f;
    float endEmptyRadius   = minDim * 0.05f;
    float minRadius = startEmptyRadius + (endEmptyRadius - startEmptyRadius) * t;

    const int trainLength = 8; // aantal blokken per rups
    static int initialized = 0;
    static FallingSquare squares[NUM_SQUARES];
    static float radii[NUM_SQUARES];
    static float angles[NUM_SQUARES];
    static float angularSpeeds[NUM_SQUARES];
    static float inwardSpeeds[NUM_SQUARES];
    static Model logoModel;
    Color logoRed = (Color){ 215, 0, 0, 255 };
    static float rotationY = 0.0f;
    static Camera3D camera = {
          .position   = (Vector3){ 0.0f, 0.0f, 140.0f },
          .target     = (Vector3){ 0.0f, 0.0f, 0.0f },
          .up         = (Vector3){ 0.0f, 1.0f, 0.0f },
          .fovy       = 45.0f,
          .projection = CAMERA_PERSPECTIVE
        };

    if (!initialized) {
        srand(1337);
        for (int i = 0; i < NUM_SQUARES; i++) {
            int chainIndex = i / trainLength;
            int slotInChain = i % trainLength;

            float r1 = (float)rand() / (float)RAND_MAX;
            float r2 = (float)rand() / (float)RAND_MAX;
            float r3 = (float)rand() / (float)RAND_MAX;

            // Elke rups krijgt eigen basiswaarden; blokken in dezelfde rups volgen achter elkaar
            float baseAngle  = r1 * 6.2831853f;
            float baseRadius = startEmptyRadius + r2 * (maxRadius - startEmptyRadius);
            float angSpeed   = 0.42f + (chainIndex % 3) * 0.10f; // iets vlottere draaisnelheid
            float inSpeed    = minDim * (0.036f + r3 * 0.022f); // iets sneller naar binnen
            float size       = minDim * (0.042f + ((chainIndex + slotInChain) % 3) * 0.014f);

            squares[i].size  = size;
            angles[i]        = baseAngle - slotInChain * 0.14f;
            radii[i]         = baseRadius + slotInChain * (size * 0.35f);
            angularSpeeds[i] = angSpeed;
            inwardSpeeds[i]  = inSpeed;
            squares[i].alpha = (unsigned char)(35 + (int)(r2 * 40.0f));
        }
        
        
        logoModel = LoadModel("images/yvonta_circle_3d.stl");
        
        initialized = 1;
    }

    Color topBlue     = (Color){ 10, 32, 68, 255 };
    Color horizonBlue = (Color){ 46, 98, 156, 255 };
    DrawRectangleGradientV(0, 0, w, h, topBlue, horizonBlue);

	BeginMode3D(camera);
	DrawRotatingLogoY(
	    logoModel,
	    (Vector3){ 0.0f, 0.0f, 0.0f },
	    (Vector3){ 1.0f, 1.0f, 1.0f },
	    logoRed,
	    60.0f,
	    &rotationY
	);
	EndMode3D();

    // Iets sneller totaal tempo met opbouw richting het einde
    float speedMult = 0.95f + 0.65f * t;

    for (int i = 0; i < NUM_SQUARES; i++) {
        int slotInChain = i % trainLength;
        FallingSquare *s = &squares[i];

        angles[i] += angularSpeeds[i] * speedMult * dt;
        radii[i]  -= inwardSpeeds[i]  * speedMult * dt;

        // Duw blokken rustig mee als de open kern verkleint
        if (radii[i] < minRadius) {
            radii[i] += (minRadius - radii[i]) * 3.5f * dt;
        }

        // Zodra een blok binnen de huidige grens komt, opnieuw aan de buitenrand starten
        if (radii[i] <= minRadius + s->size * 0.25f) {
            int leaderIdx = i - slotInChain;
            float leaderAngle = (slotInChain == 0)
                ? ((float)rand() / (float)RAND_MAX) * 6.2831853f
                : angles[leaderIdx];

            radii[i]  = maxRadius + slotInChain * (s->size * 0.35f);
            angles[i] = leaderAngle - slotInChain * 0.14f;
        }

        float x = cx + cosf(angles[i]) * radii[i] - s->size * 0.5f;
        float y = cy + sinf(angles[i]) * radii[i] - s->size * 0.5f;

        DrawRectangleRec(
            (Rectangle){ x, y, s->size, s->size },
            (Color){ 255, 255, 255, s->alpha }
        );
    }
    
    
}*/

static Model LoadLogoWithFallback(const char *path, float targetSize)
{
    Model model = LoadModel(path);

    if (model.meshCount == 0 || model.meshes == NULL) {
        TraceLog(LOG_WARNING, "LOGO: Fallback mesh gebruiken voor [%s]", path);
        if (model.meshCount > 0 || model.materialCount > 0) {
            UnloadModel(model);
        }
        Mesh fallbackMesh = GenMeshTorus(0.22f, 1.0f, 16, 32);
        model = LoadModelFromMesh(fallbackMesh);
    }

    if (model.meshCount > 0 && model.meshes != NULL) {
        BoundingBox box = GetMeshBoundingBox(model.meshes[0]);
        float dx = box.max.x - box.min.x;
        float dy = box.max.y - box.min.y;
        float dz = box.max.z - box.min.z;
        float maxExtent = fmaxf(dx, fmaxf(dy, dz));

        if (maxExtent > 0.0001f) {
            float normScale = targetSize / maxExtent;
            model.transform = MatrixScale(normScale, normScale, normScale);
        }
    }
    
    if (model.materialCount > 0 && model.materials != NULL) {
      model.materials[0].maps[MATERIAL_MAP_ALBEDO].color = WHITE;
    }

    return model;
}


void FALINGBLOCKS2(int step, float dt)
{
    if (step < 0) step = 0;
    if (step > 100) step = 100;
    float t = (float)step / 100.0f;

    int w = GetScreenWidth();
    int h = GetScreenHeight();
    float cx = (float)w * 0.5f;
    float cy = (float)h * 0.5f;
    float minDim = (w < h) ? (float)w : (float)h;
    float maxRadius = hypotf(cx, cy) + minDim * 0.08f;

    // Begin met een ruim leeg midden; krimpt naarmate t richting 1 gaat
    float startEmptyRadius = minDim * 0.38f;
    float endEmptyRadius   = minDim * 0.05f;
    float minRadius = startEmptyRadius + (endEmptyRadius - startEmptyRadius) * t;

    const int trainLength = 8; // aantal blokken per rups
    static int initialized = 0;
    static FallingSquare squares[NUM_SQUARES];
    static float radii[NUM_SQUARES];
    static float angles[NUM_SQUARES];
    static float angularSpeeds[NUM_SQUARES];
    static float inwardSpeeds[NUM_SQUARES];
    static Model logoModel;
    static float rotationY = 0.0f;
    static Camera3D camera = {
        .position   = (Vector3){ 0.0f, 0.0f, 150.0f },
        .target     = (Vector3){ 0.0f, 0.0f, 0.0f },
        .up         = (Vector3){ 0.0f, 1.0f, 0.0f },
        .fovy       = 45.0f,
        .projection = CAMERA_PERSPECTIVE
    };

    Color logoRed     = (Color){ 215, 0, 0, 255 };
    Color topBlue     = (Color){ 10, 32, 68, 255 };
    Color horizonBlue = (Color){ 46, 98, 156, 255 };

    if (!initialized) {
        srand(1337);
        for (int i = 0; i < NUM_SQUARES; i++) {
            int chainIndex = i / trainLength;
            int slotInChain = i % trainLength;

            float r1 = (float)rand() / (float)RAND_MAX;
            float r2 = (float)rand() / (float)RAND_MAX;
            float r3 = (float)rand() / (float)RAND_MAX;

            float baseAngle  = r1 * 6.2831853f;
            float baseRadius = startEmptyRadius + r2 * (maxRadius - startEmptyRadius);
            float angSpeed   = 0.42f + (chainIndex % 3) * 0.10f;
            float inSpeed    = minDim * (0.036f + r3 * 0.022f);
            float size       = minDim * (0.042f + ((chainIndex + slotInChain) % 3) * 0.014f);

            squares[i].size  = size;
            angles[i]        = baseAngle - slotInChain * 0.14f;
            radii[i]         = baseRadius + slotInChain * (size * 0.35f);
            angularSpeeds[i] = angSpeed;
            inwardSpeeds[i]  = inSpeed;
            squares[i].alpha = (unsigned char)(35 + (int)(r2 * 40.0f));
        }

        // Gebruik de verse STL (of pas het pad aan als hij in images/ staat)
        //logoModel = LoadLogoWithFallback("images/yvonta_circle_3d.obj", 40.0f);

        initialized = 1;
    }

    // 1. Eerst de achtergrondgradient tekenen
    DrawRectangleGradientV(0, 0, w, h, topBlue, horizonBlue);

    // 2. Daarna het roterende 3D-logo in het midden tekenen
    // 2. Daarna het roterende 3D-logo in het midden tekenen
    // 2. Daarna het roterende 3D-logo in het midden tekenen
    /*rlClearScreenBuffers();
    BeginMode3D(camera);
        rlEnableDepthTest();
        rlDisableBackfaceCulling();
        rlSetShader(rlGetShaderIdDefault(), rlGetShaderLocsDefault());

        DrawRotatingLogoY(
            logoModel,
            (Vector3){ 0.0f, 0.0f, 0.0f },
            (Vector3){ 1.0f, 1.0f, 1.0f },
            logoRed,
            60.0f,
            &rotationY
        );

        rlSetShader(rlGetShaderIdDefault(), rlGetShaderLocsDefault());
        rlEnableBackfaceCulling();
    EndMode3D();*/
    // 3. Tot slot de 2D-blokjes eroverheen tekenen
    float speedMult = 0.95f + 0.65f * t;

    for (int i = 0; i < NUM_SQUARES; i++) {
        int slotInChain = i % trainLength;
        FallingSquare *s = &squares[i];

        angles[i] += angularSpeeds[i] * speedMult * dt;
        radii[i]  -= inwardSpeeds[i]  * speedMult * dt;

        if (radii[i] < minRadius) {
            radii[i] += (minRadius - radii[i]) * 3.5f * dt;
        }

        if (radii[i] <= minRadius + s->size * 0.25f) {
            int leaderIdx = i - slotInChain;
            float leaderAngle = (slotInChain == 0)
                ? ((float)rand() / (float)RAND_MAX) * 6.2831853f
                : angles[leaderIdx];

            radii[i]  = maxRadius + slotInChain * (s->size * 0.35f);
            angles[i] = leaderAngle - slotInChain * 0.14f;
        }

        float x = cx + cosf(angles[i]) * radii[i] - s->size * 0.5f;
        float y = cy + sinf(angles[i]) * radii[i] - s->size * 0.5f;

        DrawRectangleRec(
            (Rectangle){ x, y, s->size, s->size },
            (Color){ 255, 255, 255, s->alpha }
        );
    }
}
