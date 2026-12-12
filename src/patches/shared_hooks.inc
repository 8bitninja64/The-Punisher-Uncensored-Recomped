/*
 * Game hooks shared by both hosts, so Windows and Linux behave identically:
 * included by src/probe_audio_capture.c (Windows) and
 * platform/linux/manual_hooks_posix.c (Linux). Portable C. Needs
 * recomp_types.h first.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------------
 * PUNISHER_NATIVE_MATMUL: the title's 4x4 matrix multiply (0x002921A6,
 * stdcall out, a, b; ret 12; the D3DX MatrixMultiply shape), about 7% of the
 * game thread in active play, as host code with the generated code's exact
 * arithmetic. Each element is (p0 + p2) + (p1 + p3), p_k = a[r][k] * b[k][c],
 * every operation in double and narrowed by the x87 precision-control word as
 * RECOMP_FP_PC does, stored as float. All three generated paths (plain, in
 * place on b, a == b == out through a stack copy of b) compute that from the
 * original inputs; their register, stack and argument-slot effects are
 * reproduced. Partially overlapping matrices or addresses outside plain RAM
 * run the generated code. 0 = generated (default), 1 = native, 2 = verify
 * (native plan, then the generated code, stop on any difference).
 * ------------------------------------------------------------------------ */
extern void sub_002921A6_gen(void);
typedef struct {
    uint32_t sp, out, a, b, ecx, edx, temp;  /* temp != 0: the a == b == out path */
    float r[16], bcopy[16];
    uint32_t saved[4];                       /* ebp, ebx, esi, edi as pushed */
} MatmulPlan;
static double matmul_pc(double x) { return (g_fp_control_word & 0x300u) ? x : recomp_fp_round24(x); }
static int matmul_apart(uint32_t x, uint32_t y) { return x == y || x + 64u <= y || y + 64u <= x; }
static int matmul_plan(MatmulPlan *p)
{
    uint32_t sp = g_esp;
    float a[16], b[16];
    unsigned r, c;
    p->sp = sp; p->out = MEM32(sp + 4); p->a = MEM32(sp + 8); p->b = MEM32(sp + 12);
    if (p->out > 0x03FFFFC0u || p->a > 0x03FFFFC0u || p->b > 0x03FFFFC0u || sp < 0x100u || sp > 0x03FFFFF0u)
        return 0;
    if (!matmul_apart(p->out, p->a) || !matmul_apart(p->out, p->b)) return 0;
    for (r = 0; r < 16; ++r) { a[r] = MEMF(p->a + r * 4u); b[r] = MEMF(p->b + r * 4u); }
    for (r = 0; r < 4; ++r)
        for (c = 0; c < 4; ++c) {
            double p0 = matmul_pc((double)a[r * 4] * (double)b[c]);
            double p1 = matmul_pc((double)a[r * 4 + 1] * (double)b[4 + c]);
            double p2 = matmul_pc((double)a[r * 4 + 2] * (double)b[8 + c]);
            double p3 = matmul_pc((double)a[r * 4 + 3] * (double)b[12 + c]);
            double s02 = matmul_pc(p2 + p0), s13 = matmul_pc(p1 + p3);
            p->r[r * 4 + c] = (float)matmul_pc(s02 + s13);
        }
    p->saved[0] = g_ebp; p->saved[1] = g_ebx; p->saved[2] = g_esi; p->saved[3] = g_edi;
    p->temp = 0;
    if (p->b != p->out) { p->ecx = p->a + 0x40u; p->edx = p->b; }
    else if (p->a != p->out) { p->ecx = p->a; p->edx = p->b; }
    else { p->temp = sp - 0x44u; memcpy(p->bcopy, b, sizeof b); p->ecx = p->a + 0x40u; p->edx = p->temp; }
    return 1;
}
static void matmul_apply(const MatmulPlan *p)
{
    unsigned i;
    MEM32(p->sp - 4u) = p->saved[0];
    MEM32(p->sp - 0x48u) = p->saved[1]; MEM32(p->sp - 0x4Cu) = p->saved[2]; MEM32(p->sp - 0x50u) = p->saved[3];
    if (p->temp) {
        for (i = 0; i < 16; ++i) MEMF(p->temp + i * 4u) = p->bcopy[i];
        MEM32(p->sp + 12u) = p->temp;
    }
    for (i = 0; i < 16; ++i) MEMF(p->out + i * 4u) = p->r[i];
    g_eax = p->out; g_ecx = p->ecx; g_edx = p->edx;
    g_seh_ebp = g_ebp;
    g_esp = p->sp + 16u;
}
static int matmul_mode = -1;
static unsigned long long matmul_native_calls, matmul_generated_calls, matmul_verified;
void sub_002921A6(void)
{
    MatmulPlan plan;
    if (matmul_mode < 0) {
        const char *v = getenv("PUNISHER_NATIVE_MATMUL");
        matmul_mode = v ? atoi(v) : 0;
        if (matmul_mode) fprintf(stderr, "[NATIVE MATMUL] mode=%d\n", matmul_mode);
    }
    if (!matmul_mode || !matmul_plan(&plan)) { matmul_generated_calls++; sub_002921A6_gen(); return; }
    if (matmul_mode == 1) { matmul_apply(&plan); matmul_native_calls++; return; }
    {
        uint32_t ebx = g_ebx, esi = g_esi, edi = g_edi, ebp = g_ebp;
        unsigned i;
        sub_002921A6_gen();
        int bad = g_eax != plan.out || g_ecx != plan.ecx || g_edx != plan.edx || g_esp != plan.sp + 16u ||
                  g_ebx != ebx || g_esi != esi || g_edi != edi || g_ebp != ebp || g_seh_ebp != ebp ||
                  MEM32(plan.sp - 4u) != plan.saved[0] || MEM32(plan.sp - 0x48u) != plan.saved[1] ||
                  MEM32(plan.sp - 0x4Cu) != plan.saved[2] || MEM32(plan.sp - 0x50u) != plan.saved[3];
        for (i = 0; i < 16; ++i) {
            float got = MEMF(plan.out + i * 4u);
            if (memcmp(&got, &plan.r[i], 4)) bad = 1;
            if (plan.temp) { float t = MEMF(plan.temp + i * 4u); if (memcmp(&t, &plan.bcopy[i], 4)) bad = 1; }
        }
        if (plan.temp && MEM32(plan.sp + 12u) != plan.temp) bad = 1;
        if (bad) {
            fprintf(stderr, "[STOP] native matmul differs: out=%08X a=%08X b=%08X cw=%04X\n", plan.out, plan.a, plan.b, g_fp_control_word);
            exit(96);
        }
        if (++matmul_verified % 100000u == 0) fprintf(stderr, "[NATIVE MATMUL] verified=%llu\n", matmul_verified);
    }
}

/* ------------------------------------------------------------------------
 * PUNISHER_TEST_UNLOCK_ALL=<trigger file> (test runs only, on a copy of the
 * saves): when that file appears, runs the game's own `unlock_all`
 * debug-console handler (0x000B8D70, registered by sub_0028AA10 as "unlock
 * everything in the game") once, on the game thread at the top of the
 * end-of-frame function, and deletes the file. Touch it after the profile is
 * loaded (loading the profile replaces what the handler sets). Needs the level
 * table (count at 0x00448FB8) and the profile (0x0038E3CC). The game then
 * marks the session as cheated ("You will not be able to complete levels"),
 * and every mission can be picked from Replay Mission for multi-level tests.
 * ------------------------------------------------------------------------ */
extern void sub_000B8D70(void);
extern int punisher_unlock_all_take(void);       /* F1 menu request (cheats.c) */
extern void punisher_unlock_all_note_done(void);
static int unlock_all_state = -1;   /* -1 unread, 0 off, 1 armed */
static char unlock_all_trigger[512];
static unsigned unlock_all_poll;

/* ------------------------------------------------------------------------
 * PUNISHER_FRAME_CAP=<fps> (0 or unset: off): a frame limiter on the game
 * thread, at the top of the end-of-frame function (once per game frame).
 * Each frame waits for its deadline, one period after the previous one; a late
 * frame moves the next deadline to now + period rather than letting frames
 * catch up in a burst. The engine's variable timestep (minimum 1/120 s) sees
 * an even period, so motion is even, and a frame that runs late simply has a
 * longer step -- no halving to 30 as a vsync wait would give. Most of the wait
 * is slept on a high-resolution timer; the last 0.7 ms is spun for accuracy.
 * ------------------------------------------------------------------------ */
#if defined(_WIN32)
#include <windows.h>
static int64_t cap_now_ns(void)
{
    static LARGE_INTEGER f;
    LARGE_INTEGER c;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (int64_t)((double)c.QuadPart * 1e9 / (double)f.QuadPart);
}
static void cap_sleep_ns(int64_t ns)
{
    static HANDLE timer;
    LARGE_INTEGER due;
    if (!timer) timer = CreateWaitableTimerExW(NULL, NULL, 0x00000002 /* HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
    if (!timer) timer = CreateWaitableTimerW(NULL, TRUE, NULL);
    if (!timer) { Sleep((DWORD)(ns / 1000000)); return; }
    due.QuadPart = -(ns / 100);
    if (SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE)) WaitForSingleObject(timer, INFINITE);
}
static void cap_relax(void) { YieldProcessor(); }
#else
#include <time.h>
static int64_t cap_now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}
static void cap_sleep_ns(int64_t ns)
{
    struct timespec t = { (time_t)(ns / 1000000000), (long)(ns % 1000000000) };
    nanosleep(&t, NULL);
}
static void cap_relax(void) {}
#endif
static int64_t cap_period_ns = -1, cap_next_ns;
static unsigned long long cap_frames, cap_late, cap_wait_ns, cap_report_ns;
/* The F1 menu's live choice (src/patches/frame_cap.h): -1 none pending. */
static volatile long cap_request = -1;
void punisher_frame_cap_set(int fps) { cap_request = fps < 0 ? 0 : fps; }
static void frame_cap_tick(void)
{
    int64_t now;
    long request = cap_request;
    if (cap_period_ns < 0 || request >= 0) {
        const char *v = getenv("PUNISHER_FRAME_CAP");
        int fps = request >= 0 ? (int)request : v ? atoi(v) : 0;
        if (request >= 0) cap_request = -1;
        cap_period_ns = fps >= 10 && fps <= 1000 ? 1000000000 / fps : 0;
        cap_next_ns = 0;
        if (cap_period_ns) fprintf(stderr, "[FRAME CAP] %d fps\n", fps);
        else if (request >= 0) fprintf(stderr, "[FRAME CAP] off\n");
    }
    if (!cap_period_ns) return;
    now = cap_now_ns();
    if (!cap_next_ns) { cap_next_ns = now + cap_period_ns; cap_report_ns = (unsigned long long)now; return; }
    cap_frames++;
    if (now < cap_next_ns) {
        int64_t start = now;
        if (cap_next_ns - now > 1500000) cap_sleep_ns(cap_next_ns - now - 700000);
        while ((now = cap_now_ns()) < cap_next_ns) cap_relax();
        cap_wait_ns += (unsigned long long)(now - start);
        cap_next_ns += cap_period_ns;
    } else {
        cap_late++;
        cap_next_ns = now + cap_period_ns;
    }
    if ((unsigned long long)now - cap_report_ns > 5000000000ull) {
        fprintf(stderr, "[FRAME CAP] frames=%llu late=%llu waited_ms=%.0f\n", cap_frames, cap_late, cap_wait_ns / 1e6);
        cap_report_ns = (unsigned long long)now;
    }
}

void sub_00194970_enter(void)
{
    uint32_t saved[10];
    int menu;
    frame_cap_tick();
    if (unlock_all_state < 0) {
        const char *v = getenv("PUNISHER_TEST_UNLOCK_ALL");
        unlock_all_state = v && *v && strlen(v) < sizeof unlock_all_trigger;
        if (unlock_all_state) strcpy(unlock_all_trigger, v);
    }
    menu = punisher_unlock_all_take();
    if (!menu) {
        if (unlock_all_state != 1 || (++unlock_all_poll & 31u)) return;
        FILE *trigger = fopen(unlock_all_trigger, "rb");
        if (!trigger) return;
        fclose(trigger);
    }
    {
        uint32_t levels = MEM32(0x00448FB8u), profile = MEM32(0x0038E3CCu);
        if ((int32_t)levels <= 0 || levels > 256u || profile < 0x1000u || profile > 0x03FF0000u) return;
    }
    saved[0] = g_eax; saved[1] = g_ebx; saved[2] = g_ecx; saved[3] = g_edx; saved[4] = g_esi;
    saved[5] = g_edi; saved[6] = g_esp; saved[7] = g_ebp; saved[8] = g_seh_ebp; saved[9] = g_eflags;
    g_esp -= 64;                         /* below the caller's live stack */
    g_esp -= 4; MEM32(g_esp) = 0;       /* return address slot the handler's ret pops */
    sub_000B8D70();
    g_eax = saved[0]; g_ebx = saved[1]; g_ecx = saved[2]; g_edx = saved[3]; g_esi = saved[4];
    g_edi = saved[5]; g_esp = saved[6]; g_ebp = saved[7]; g_seh_ebp = saved[8]; g_eflags = saved[9];
    if (menu) punisher_unlock_all_note_done();
    else remove(unlock_all_trigger);
    fprintf(stderr, "[TEST UNLOCK ALL] ran the game's unlock_all handler (levels=%u)\n", MEM32(0x00448FB8u));
}

/* Options > Recomp Options: the recomp settings in the game's own menu. */
#include "recomp_options.inc"

/* 21:9 and 32:9: field of view and interface shape. */
#include "ultrawide.inc"
