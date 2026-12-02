#pragma once

#include <math.h>
#include <stddef.h>
#include <stdlib.h>


#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define VOICE_NUM_BANDS 24
#define INT16_SCALE (1.0 / 32768.0)

int extract_voice_profile_s16(
    const short *samples,
    size_t num_samples,
    int sample_rate,
    size_t fft_size,
    size_t hop_size,
    float rms_threshold,
    float out_profile[VOICE_NUM_BANDS]
);
float voice_similarity_s16(const float a[VOICE_NUM_BANDS], const float b[VOICE_NUM_BANDS]);
