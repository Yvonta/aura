#include "voiceprofile.h"

void fft_radix2(float *re, float *im, size_t n) {
    size_t j = 0;
    for (size_t i = 0; i < n; i++) {
        if (i < j) {
            float tr = re[i], ti = im[i];
            re[i] = re[j]; im[i] = im[j];
            re[j] = tr;    im[j] = ti;
        }
        size_t m = n >> 1;
        while (m >= 1 && j >= m) {
            j -= m;
            m >>= 1;
        }
        j += m;
    }

    for (size_t len = 2; len <= n; len <<= 1) {
        size_t half = len >> 1;
        double angle = -2.0 * M_PI / (double)len;
        double wlen_r = cos(angle);
        double wlen_i = sin(angle);

        for (size_t i = 0; i < n; i += len) {
            double wr = 1.0, wi = 0.0;
            for (size_t k = 0; k < half; k++) {
                size_t u = i + k;
                size_t v = u + half;
                double tr = wr * re[v] - wi * im[v];
                double ti = wr * im[v] + wi * re[v];

                re[v] = (float)(re[u] - tr);
                im[v] = (float)(im[u] - ti);
                re[u] = (float)(re[u] + tr);
                im[u] = (float)(im[u] + ti);

                double next_wr = wr * wlen_r - wi * wlen_i;
                wi = wr * wlen_i + wi * wlen_r;
                wr = next_wr;
            }
        }
    }
}

void l2_normalize(float *v, size_t len) {
    double sum_sq = 0.0;
    for (size_t i = 0; i < len; i++) {
        sum_sq += (double)v[i] * (double)v[i];
    }
    if (sum_sq <= 1e-12) {
        return;
    }
    double inv_norm = 1.0 / sqrt(sum_sq);
    for (size_t i = 0; i < len; i++) {
        v[i] = (float)((double)v[i] * inv_norm);
    }
}

/* Extracts a VOICE_NUM_BANDS feature vector from mono 16-bit PCM (short) samples.
 * fft_size must be a power of 2 (e.g., 512 or 1024).
 * rms_threshold is in short units (e.g., 500.0f); pass <= 0.0f for default (~490.0f).
 * Returns 1 on success, 0 if no voiced frames were found or allocation failed. */
int extract_voice_profile_s16(
    const short *samples,
    size_t num_samples,
    int sample_rate,
    size_t fft_size,
    size_t hop_size,
    float rms_threshold,
    float out_profile[VOICE_NUM_BANDS]
) {
    if (!samples || num_samples < fft_size || sample_rate <= 0 || hop_size == 0) {
        return 0;
    }
    if (fft_size < 16 || (fft_size & (fft_size - 1)) != 0) {
        return 0;
    }

    float *re = malloc(fft_size * sizeof(float));
    float *im = malloc(fft_size * sizeof(float));
    if (!re || !im) {
        free(re);
        free(im);
        return 0;
    }

    for (size_t b = 0; b < VOICE_NUM_BANDS; b++) {
        out_profile[b] = 0.0f;
    }

    const double gate = (rms_threshold > 0.0f) ? (double)rms_threshold : (0.015 * 32768.0);
    const double f_min = 80.0;
    const double nyquist = 0.5 * (double)sample_rate;
    const double f_max = nyquist * 0.95;
    size_t voiced_frames = 0;

    for (size_t start = 0; start + fft_size <= num_samples; start += hop_size) {
        double sum_sq = 0.0;
        for (size_t i = 0; i < fft_size; i++) {
            double s = (double)samples[start + i];
            sum_sq += s * s;
        }
        double rms = sqrt(sum_sq / (double)fft_size);
        if (rms < gate) {
            continue;
        }

        for (size_t i = 0; i < fft_size; i++) {
            double norm_sample = (double)samples[start + i] * INT16_SCALE;
            double hann = 0.5 * (1.0 - cos(2.0 * M_PI * (double)i / (double)(fft_size - 1)));
            re[i] = (float)(norm_sample * hann);
            im[i] = 0.0f;
        }

        fft_radix2(re, im, fft_size);

        for (size_t b = 0; b < VOICE_NUM_BANDS; b++) {
            double t0 = (double)b / (double)VOICE_NUM_BANDS;
            double t1 = (double)(b + 1) / (double)VOICE_NUM_BANDS;
            double lo_hz = f_min * pow(f_max / f_min, t0);
            double hi_hz = f_min * pow(f_max / f_min, t1);

            size_t k_start = (size_t)floor(lo_hz * (double)fft_size / (double)sample_rate);
            size_t k_end   = (size_t)ceil(hi_hz  * (double)fft_size / (double)sample_rate);
            if (k_start < 1) k_start = 1;
            if (k_end > fft_size / 2) k_end = fft_size / 2;
            if (k_end <= k_start) k_end = k_start + 1;

            double band_energy = 0.0;
            size_t count = 0;
            for (size_t k = k_start; k < k_end; k++) {
                double mag2 = (double)re[k] * (double)re[k] + (double)im[k] * (double)im[k];
                band_energy += mag2;
                count++;
            }
            double avg_energy = (count > 0) ? (band_energy / (double)count) : 0.0;
            out_profile[b] += (float)log10(1.0 + avg_energy);
        }

        voiced_frames++;
    }

    free(re);
    free(im);

    if (voiced_frames == 0) {
        return 0;
    }

    for (size_t b = 0; b < VOICE_NUM_BANDS; b++) {
        out_profile[b] /= (float)voiced_frames;
    }
    l2_normalize(out_profile, VOICE_NUM_BANDS);
    return 1;
}

float voice_similarity_s16(const float a[VOICE_NUM_BANDS], const float b[VOICE_NUM_BANDS]) {
    double dot = 0.0;
    for (size_t i = 0; i < VOICE_NUM_BANDS; i++) {
        dot += (double)a[i] * (double)b[i];
    }
    return (float)dot;
}
