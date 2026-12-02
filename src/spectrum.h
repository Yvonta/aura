#pragma once

#include <math.h>
#include <stdlib.h>

#include "commons.h"
#include "config.h"
#include "linkedlist.h"
#include "log.h"

#define VISUAL_BINS 19 //38       // Number of output "bars" for your UI
#define FFT_SIZE 2048 // Vaste grootte voor stabiliteit

typedef struct {
    float r;
    float i;
} fft_cpx;

typedef struct fft_state {
    int nfft;
    int inverse;
    int* bitrev;
    fft_cpx* twiddles;
} fft_cfg;

typedef struct {
    fft_cfg *cfg;
    fft_cpx *in;
    fft_cpx *out;
    float bins[VISUAL_BINS];
    float peaks[VISUAL_BINS];
} SpectrumAnalyzer;

SpectrumAnalyzer* Spectrum_Init();
void Spectrum_Free(SpectrumAnalyzer* spec);
void Spectrum_Update(SpectrumAnalyzer* spec, const short* pcm_in, size_t samples, float dt);

