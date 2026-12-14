/* HRTF convolution with the donor's arithmetic order and filter state.
 * Derived from xboxrecomp's xemu-adapted apu_state.h, LGPL-2.0-or-later.
 * Copyright (c) 2012 espes; 2018-2019 Jannik Vogel;
 * 2019-2025 Matt Borgerson. See external/xboxrecomp/src/apu/apu_state.h
 * and third_party for retained donor notices and license text.
 * The pinned xboxrecomp apu_state.h supplies HrtfFilter.
 * Products use SSE's per-lane float operations; accumulation retains tap order.
 * No floating-point mode, coefficient, or output threshold is changed. */
#pragma once
#include "apu_state.h"
#include <xmmintrin.h>

static inline __m128 punisher_hrtf_reverse4(const float *buf, int idx)
{
    if (idx >= 3) {
        __m128 values = _mm_loadu_ps(buf + idx - 3);
        return _mm_shuffle_ps(values, values, _MM_SHUFFLE(0,1,2,3));
    }
    return _mm_set_ps(buf[(idx + HRTF_BUFLEN - 3) % HRTF_BUFLEN],
                      buf[(idx + HRTF_BUFLEN - 2) % HRTF_BUFLEN],
                      buf[(idx + HRTF_BUFLEN - 1) % HRTF_BUFLEN], buf[idx]);
}

static inline void punisher_hrtf_process(HrtfFilter *f, float in[][2], float out[][2])
{
    float moved[2][HRTF_NUM_TAPS];
    if (!f->params_set) {
        hrtf_filter_settle_parameters(f);
        f->params_set = true;
    }
    /* Equal bits: cur + (tar - cur) * w is cur for every w. */
    const int settled = !memcmp(&f->itd_cur, &f->itd_tar, sizeof f->itd_cur)
                     && !memcmp(f->ch[0].hrir_coeff_cur, f->ch[0].hrir_coeff_tar, sizeof moved[0])
                     && !memcmp(f->ch[1].hrir_coeff_cur, f->ch[1].hrir_coeff_tar, sizeof moved[1]);
    for (int n = 0; n < HRTF_SAMPLES_PER_FRAME; ++n) {
        const float w = n / (float)HRTF_SAMPLES_PER_FRAME;
        if (!settled) for (int ch = 0; ch < 2; ++ch) {
            const float *cur = f->ch[ch].hrir_coeff_cur, *tar = f->ch[ch].hrir_coeff_tar;
            const __m128 weight = _mm_set1_ps(w);
            int k = 0;
            for (; k + 4 <= HRTF_NUM_TAPS; k += 4) {
                __m128 c = _mm_loadu_ps(cur + k);
                _mm_storeu_ps(moved[ch] + k, _mm_add_ps(c, _mm_mul_ps(_mm_sub_ps(_mm_loadu_ps(tar + k), c), weight)));
            }
            for (; k < HRTF_NUM_TAPS; ++k) moved[ch][k] = cur[k] + (tar[k] - cur[k]) * w;
        }
        const float itd = settled ? f->itd_cur : f->itd_cur + (f->itd_tar - f->itd_cur) * w;
        for (int ch = 0; ch < 2; ++ch) {
            float *buf = f->ch[ch].buf;
            const float *coeff = settled ? f->ch[ch].hrir_coeff_cur : moved[ch];
            buf[f->buf_pos] = in[n][ch];
            float d = itd * (ch == 0 ? +1.0f : -1.0f);
            if (d < 0.0f) d = 0.0f;
            int di = (int)d;
            float dfrac = d - di;
            int idx = f->buf_pos - di;
            if (idx < 0) idx += HRTF_BUFLEN;
            float acc = 0.0f;
            int k = 0;
            if (dfrac > 0.0f) {
                __m128 fraction = _mm_set1_ps(dfrac), rest = _mm_set1_ps(1 - dfrac);
                for (; k + 4 <= HRTF_NUM_TAPS; k += 4) {
                    int next = idx ? idx - 1 : HRTF_BUFLEN - 1;
                    __m128 samples = _mm_add_ps(_mm_mul_ps(punisher_hrtf_reverse4(buf, idx), rest),
                                               _mm_mul_ps(punisher_hrtf_reverse4(buf, next), fraction));
                    float products[4];
                    _mm_storeu_ps(products, _mm_mul_ps(_mm_loadu_ps(coeff + k), samples));
                    acc += products[0]; acc += products[1]; acc += products[2]; acc += products[3];
                    idx = idx >= 4 ? idx - 4 : idx + HRTF_BUFLEN - 4;
                }
                for (; k < HRTF_NUM_TAPS; ++k) {
                    int next = idx ? idx - 1 : HRTF_BUFLEN - 1;
                    float s = buf[idx] * (1 - dfrac) + buf[next] * dfrac;
                    acc += coeff[k] * s;
                    idx = next;
                }
            } else {
                for (; k + 4 <= HRTF_NUM_TAPS; k += 4) {
                    float products[4];
                    _mm_storeu_ps(products, _mm_mul_ps(_mm_loadu_ps(coeff + k), punisher_hrtf_reverse4(buf, idx)));
                    acc += products[0]; acc += products[1]; acc += products[2]; acc += products[3];
                    idx = idx >= 4 ? idx - 4 : idx + HRTF_BUFLEN - 4;
                }
                for (; k < HRTF_NUM_TAPS; ++k) {
                    acc += coeff[k] * buf[idx];
                    idx = idx ? idx - 1 : HRTF_BUFLEN - 1;
                }
            }
            out[n][ch] = acc;
        }
        f->buf_pos = f->buf_pos + 1 == HRTF_BUFLEN ? 0 : f->buf_pos + 1;
    }
    hrtf_filter_settle_parameters(f);
}
