/* Offline differential and timing fixture. No title assets or audio device. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "audio_hrtf.h"

static uint32_t random_state = 0x712abc49;
static float noise(void) {
    random_state ^= random_state << 13;
    random_state ^= random_state >> 17;
    random_state ^= random_state << 5;
    return ((int32_t)(random_state & 65535) - 32768) / 32768.0f;
}
static void init(HrtfFilter *f, int position, float delay, int decay) {
    hrtf_filter_init(f);
    f->buf_pos = position;
    f->itd_cur = f->itd_tar = delay;
    f->params_set = position % 5 != 0;   /* some start as a new voice */
    for (int ch = 0; ch < 2; ++ch) {
        for (int k = 0; k < HRTF_BUFLEN; ++k) f->ch[ch].buf[k] = noise();
        for (int k = 0; k < HRTF_NUM_TAPS; ++k) {
            f->ch[ch].hrir_coeff_cur[k] = noise() / HRTF_NUM_TAPS;
            f->ch[ch].hrir_coeff_tar[k] = decay ? 0.0f : noise() / HRTF_NUM_TAPS;
        }
    }
}
__declspec(noinline) static void reference(HrtfFilter *f, float in[][2], float out[][2]) {
    hrtf_filter_process(f, in, out);
}
__declspec(noinline) static void candidate(HrtfFilter *f, float in[][2], float out[][2]) {
    punisher_hrtf_process(f, in, out);
}
static int verify(int broken) {
    unsigned cases = 0;
    for (int pos = 0; pos < HRTF_BUFLEN; ++pos)
    for (int delay = -84; delay <= 84; ++delay)
    for (int inplace = 0; inplace < 2; ++inplace) {
        HrtfFilter a, b;
        float ia[HRTF_SAMPLES_PER_FRAME][2], ib[HRTF_SAMPLES_PER_FRAME][2];
        float oa[HRTF_SAMPLES_PER_FRAME][2], ob[HRTF_SAMPLES_PER_FRAME][2];
        init(&a, pos, delay * 0.5f, 0); b = a;
        for (int n = 0; n < HRTF_SAMPLES_PER_FRAME; ++n)
            for (int ch = 0; ch < 2; ++ch) ia[n][ch] = noise();
        memcpy(ib, ia, sizeof ia);
        if (broken) b.ch[1].hrir_coeff_cur[HRTF_NUM_TAPS-1] = b.ch[1].hrir_coeff_tar[HRTF_NUM_TAPS-1] = 0;
        reference(&a, ia, inplace ? ia : oa); candidate(&b, ib, inplace ? ib : ob);
        if (memcmp(&a, &b, sizeof a) || memcmp(inplace ? ia : oa, inplace ? ib : ob, sizeof oa)) {
            fprintf(stderr, "Mismatch position=%d delay=%g inplace=%d\n", pos, delay * 0.5, inplace);
            return 1;
        }
        ++cases;
    }
    /* Changing parameters, silence/impulses, and gradual underflow remain
     * byte exact. Do not alter the calling thread's floating-point controls. */
    HrtfFilter a, b;
    init(&a, 0, 21.25f, 1); b = a;
    for (unsigned frame = 0; frame < 4096; ++frame) {
        float input[HRTF_SAMPLES_PER_FRAME][2] = {{0}}, oa[HRTF_SAMPLES_PER_FRAME][2], ob[HRTF_SAMPLES_PER_FRAME][2];
        if (frame % 3 == 0) for (int n=0;n<HRTF_SAMPLES_PER_FRAME;++n)
            for(int ch=0;ch<2;++ch) input[n][ch]=noise();
        if (frame % 137 == 0) input[0][frame & 1] = 1;
        if (frame == 2000) a.itd_tar = b.itd_tar = -41.75f;
        if (frame == 3000) { hrtf_filter_clear_history(&a); hrtf_filter_clear_history(&b); }
        if (frame == 3050) {
            float coeff[2][HRTF_NUM_TAPS];
            for (int ch=0;ch<2;++ch) for(int k=0;k<HRTF_NUM_TAPS;++k) coeff[ch][k]=noise();
            hrtf_filter_set_target_params(&a,coeff,41.875f);
            hrtf_filter_set_target_params(&b,coeff,41.875f);
        }
        reference(&a, input, oa); candidate(&b, input, ob);
        if (memcmp(&a, &b, sizeof a) || memcmp(oa, ob, sizeof oa)) {
            fprintf(stderr, "Decay mismatch frame=%u\n", frame); return 1;
        }
        ++cases;
    }
    printf("{\"exact_cases\":%u,\"samples\":%u,\"state_bytes_per_case\":%zu}\n",
           cases, cases * HRTF_SAMPLES_PER_FRAME * 2, sizeof(HrtfFilter));
    return 0;
}
static void timing(void) {
    LARGE_INTEGER freq, start, end;
    QueryPerformanceFrequency(&freq);
    for (int delay = 0; delay < 4; ++delay) {
        HrtfFilter initial;
        init(&initial, 17, delay ? 21.25f : 0.0f, 0);
        if (delay >= 2) for (int ch=0;ch<2;++ch) for(int k=0;k<HRTF_NUM_TAPS;++k) {
            if (delay == 2) initial.ch[ch].hrir_coeff_cur[k]=initial.ch[ch].hrir_coeff_tar[k];
            else { initial.ch[ch].hrir_coeff_cur[k]=1.0e-37f; initial.ch[ch].hrir_coeff_tar[k]=0.0f; }
        }
        float input[HRTF_SAMPLES_PER_FRAME][2];
        for (int n=0;n<HRTF_SAMPLES_PER_FRAME;++n) for(int ch=0;ch<2;++ch) input[n][ch]=noise();
        for (int pass = 0; pass < 6; ++pass) {
            HrtfFilter state = initial;
            float output[HRTF_SAMPLES_PER_FRAME][2];
            QueryPerformanceCounter(&start);
            for (unsigned frame = 0; frame < 20000; ++frame)
                if (pass & 1) candidate(&state,input,output); else reference(&state,input,output);
            QueryPerformanceCounter(&end);
            printf("{\"scenario\":\"%s\",\"backend\":\"%s\",\"frames\":20000,\"ms\":%.6f,\"checksum\":%.9g}\n",
                   (const char*[]){"integer","fractional","settled","decay"}[delay], pass&1 ? "candidate" : "reference",
                   1000.0*(end.QuadPart-start.QuadPart)/freq.QuadPart, (double)output[0][0]);
        }
    }
}
int main(int argc,char **argv) {
    if (argc == 2 && !strcmp(argv[1],"--time")) { timing(); return 0; }
    return verify(argc == 2 && !strcmp(argv[1],"--broken"));
}
