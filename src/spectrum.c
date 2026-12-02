#include "spectrum.h"
#include <math.h>
#include <stdlib.h>

#ifndef PI
#define PI 3.14159265358979323846f
#endif
#include "spectrum.h"
#include <math.h>
#include <stdlib.h>

#define FFT_SIZE 2048 // Vaste grootte voor stabiliteit

#include "spectrum.h"
#include <math.h>
#include <stdlib.h>

#ifndef PI
#define PI 3.14159265358979323846f
#endif

#define FFT_SIZE 2048

static int is_power_of_two(int n) {
    return (n > 0) && ((n & (n - 1)) == 0);
}

static int compute_bitrev(int index, int bits) {
    int rev = 0;
    for (int i = 0; i < bits; i++) {
        rev = (rev << 1) | (index & 1);
        index >>= 1;
    }
    return rev;
}

fft_cfg *fft_alloc(int nfft, int inverse_fft, void* mem, size_t* lenmem) {
    (void)mem;
    (void)lenmem;

    if (!is_power_of_two(nfft)) {
        return NULL;
    }

    int bits = 0;
    for (int temp = nfft; temp > 1; temp >>= 1) {
        bits++;
    }

    struct fft_state* st = (struct fft_state*)malloc(sizeof(struct fft_state));
    if (!st) return NULL;

    st->nfft = nfft;
    st->inverse = inverse_fft ? 1 : 0;
    st->bitrev = (int*)malloc(sizeof(int) * (size_t)nfft);
    st->twiddles = (fft_cpx*)malloc(sizeof(fft_cpx) * (size_t)(nfft / 2));

    if (!st->bitrev || !st->twiddles) {
        free(st->bitrev);
        free(st->twiddles);
        free(st);
        return NULL;
    }

    float sign = st->inverse ? 2.0f : -2.0f;
    for (int i = 0; i < nfft; i++) {
        st->bitrev[i] = compute_bitrev(i, bits);
    }
    for (int k = 0; k < nfft / 2; k++) {
        float angle = sign * PI * (float)k / (float)nfft;
        st->twiddles[k].r = cosf(angle);
        st->twiddles[k].i = sinf(angle);
    }

    return (fft_cfg*)st;
}

void fft(fft_cfg *cfg, const fft_cpx* fin, fft_cpx* fout) {
    struct fft_state* st = (struct fft_state*)cfg;
    if (!st || !fin || !fout) return;

    int n = st->nfft;

    // 1. Bit-reversed copy into output buffer
    for (int i = 0; i < n; i++) {
        fout[i] = fin[st->bitrev[i]];
    }

    // 2. Iterative radix-2 butterfly stages
    for (int size = 2; size <= n; size <<= 1) {
        int half = size >> 1;
        int step = n / size;

        for (int i = 0; i < n; i += size) {
            for (int j = 0; j < half; j++) {
                fft_cpx w = st->twiddles[j * step];
                fft_cpx even = fout[i + j];
                fft_cpx odd = fout[i + j + half];

                fft_cpx t;
                t.r = odd.r * w.r - odd.i * w.i;
                t.i = odd.r * w.i + odd.i * w.r;

                fout[i + j].r = even.r + t.r;
                fout[i + j].i = even.i + t.i;

                fout[i + j + half].r = even.r - t.r;
                fout[i + j + half].i = even.i - t.i;
            }
        }
    }
}

void fft_free(fft_cfg *cfg) {
    struct fft_state* st = (struct fft_state*)cfg;
    if (!st) return;
    free(st->bitrev);
    free(st->twiddles);
    free(st);
}


SpectrumAnalyzer* Spectrum_Init() 
{
    SpectrumAnalyzer* spec = (SpectrumAnalyzer*)malloc(sizeof(SpectrumAnalyzer));
    
    // Eenmalige allocatie van alles
    spec->cfg = fft_alloc(FFT_SIZE, 0, NULL, NULL);
    if (spec->cfg == NULL) 
    {
        E("FFT: Allocatie mislukt!");
        return NULL; 
    }
    spec->in = (fft_cpx*)malloc(sizeof(fft_cpx) * FFT_SIZE);
    spec->out = (fft_cpx*)malloc(sizeof(fft_cpx) * FFT_SIZE);
    
    for (int i = 0; i < VISUAL_BINS; i++) 
    {
        spec->bins[i] = 0;
        spec->peaks[i] = 0;
    }
    return spec;
}

void Spectrum_Update(SpectrumAnalyzer* spec, const short* pcm_in, size_t samples, float dt) {
    if (!spec || !pcm_in || samples == 0) return;

    // Gebruik de kleinste van de twee om buffersize problemen te voorkomen
    int processSize = (samples < FFT_SIZE) ? (int)samples : FFT_SIZE;

    // 1. Convert & Window (Zonder malloc!)
    for (int i = 0; i < processSize; i++) {
        float window = 0.5f * (1.0f - cosf(2.0f * PI * i / (processSize - 1)));
        spec->in[i].r = ((float)pcm_in[i] / 32768.0f) * window;
        spec->in[i].i = 0.0f;
    }
    // Vul de rest van de FFT buffer met nullen (padding) als samples < 2048
    for (int i = processSize; i < FFT_SIZE; i++) {
        spec->in[i].r = 0;
        spec->in[i].i = 0;
    }

    // 2. Compute FFT (Altijd op FFT_SIZE!)
   fft(spec->cfg, spec->in, spec->out);

    // 3. Map naar Bins
    for (int i = 0; i < VISUAL_BINS; i++) {
        float low_freq_pct = (float)i / VISUAL_BINS;
        float high_freq_pct = (float)(i + 1) / VISUAL_BINS;
        
        // Gebruik FFT_SIZE voor index berekening
        int start_idx = (int)(powf(2.0f, low_freq_pct * 10.0f) / 1024.0f * (FFT_SIZE / 2));
        int end_idx = (int)(powf(2.0f, high_freq_pct * 10.0f) / 1024.0f * (FFT_SIZE / 2));
        
        if (end_idx <= start_idx) end_idx = start_idx + 1;

        float max_mag = 0;
        for (int j = start_idx; j < end_idx && j < (FFT_SIZE / 2); j++) {
            float mag = sqrtf(spec->out[j].r * spec->out[j].r + spec->out[j].i * spec->out[j].i);
            if (mag > max_mag) max_mag = mag;
        }

        float target = max_mag * 1.0f; // Iets meer boost voor Android mic

        // Snappy smoothing
        if (target > spec->bins[i]) spec->bins[i] = target;
        else spec->bins[i] -= 40.0f * dt; 

        if (spec->bins[i] < 0) spec->bins[i] = 0;

        if (spec->bins[i] > spec->peaks[i]) spec->peaks[i] = spec->bins[i];
        else spec->peaks[i] -= 10.0f * dt;
    }
}

void Spectrum_Free(SpectrumAnalyzer* spec) {
    if (!spec) return;
    fft_free(spec->cfg);
    free(spec->in);
    free(spec->out);
    free(spec);
}
