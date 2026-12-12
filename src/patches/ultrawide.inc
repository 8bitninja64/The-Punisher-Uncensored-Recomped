/*
 * 21:9 and 32:9 (GitHub issue #5): field of view and interface shape.
 * Included by shared_hooks.inc, so Windows and Linux are the same.
 *
 * Field of view. sub_001722B0 sets every perspective camera up: eax = eye,
 * (matrix, horizontal FOV in degrees, byte). It keeps the horizontal FOV and
 * derives the vertical one from the aspect float (widescreen.c), so a wider
 * aspect alone cuts the top and bottom off: at 32:9 half of the height 16:9
 * shows. The ultrawide modes widen the FOV argument instead, so the vertical
 * view is exactly the game's own 16:9 one and the extra width is extra view.
 * The frustum planes (sub_001714E0), the projection (sub_00171FB0) and the
 * world-to-screen conversions all follow from the same argument. Cameras that
 * do not cover the screen's width (the weapon icon's) are left alone.
 *
 * Level of detail. The detail distance is distance * tan(FOV / 2), read from
 * the horizontal projection scale at 0x00D43E2C, so a wider view would drop
 * detail earlier although objects are as tall as at 16:9. The functions that
 * choose it see the 16:9 scale.
 *
 * Interface. Every 2D draw (text, bitmaps, rectangles) ends in sub_00179E60
 * with its screen-space vertices in the buffer at [0x00519E94], format 0x244,
 * 64 bytes each. In the ultrawide modes x is scaled about the screen centre so
 * the interface has its original 4:3 shape. A draw as wide as the screen
 * (fades, menu backgrounds, full-screen effects) keeps its width. Menus and
 * the HUD also clip lists, maps and gauges to a part of the screen
 * (sub_0016FE10 -> sub_0031E940, SetViewport): that rectangle moves the same
 * way, and everything drawn in it is scaled. Only the back buffer is touched,
 * never pictures drawn into targets of their own. The
 * lock-on brackets (sub_0009D520) are built from projected points and stay
 * where they are; the human-shield icon (sub_000A1B80) keeps the point it is
 * projected to and is scaled about it.
 *
 * Nothing here runs at 4:3 and 16:9. PUNISHER_ULTRAWIDE_HUD=0 leaves the
 * interface stretched, PUNISHER_ULTRAWIDE_FOV=0 the old field of view.
 */
#include <math.h>
#include "ultrawide_math.h"
extern int punisher_widescreen_get(void);

#define UW_SCREEN_W    0x00D43B58u
#define UW_VIEW_X      0x00D43B60u
#define UW_VIEW_W      0x00D43B68u
#define UW_PROJ_X      0x00D43E2Cu
#define UW_VERTS       0x00519E94u
#define UW_VERT_COUNT  0x00519E88u
#define UW_VERT_FORMAT 0x00519E8Cu

static int uw_switch(const char *name, int *cache)
{
    if (*cache < 0) {
        const char *v = getenv(name);
        *cache = !(v && v[0] == '0');
    }
    return *cache;
}
static int uw_fov_switch = -1, uw_hud_switch = -1;
static int uw_exempt;            /* inside a draw that must not be scaled */
static int uw_anchor_next;       /* the next projected point is an anchor */
static int uw_anchored;
static float uw_anchor;
/* Direct3D device: the colour target and the back buffer (as sub_0031E940). */
static int uw_back_buffer(void)
{
    uint32_t dev = MEM32(0x0032E928u);
    return dev && MEM32(dev + 0x1A04u) == MEM32(dev + 0x1A14u);
}
static int uw_interface_mode(void)
{
    int mode = punisher_widescreen_get();
    return uw_is_ultrawide(mode) && !uw_exempt && uw_switch("PUNISHER_ULTRAWIDE_HUD", &uw_hud_switch)
        && uw_back_buffer() ? mode : 0;
}
static int uw_full_view(void)
{
    int32_t w = (int32_t)MEM32(UW_SCREEN_W), v = (int32_t)MEM32(UW_VIEW_W);
    return w > 0 && v >= w - 2;
}

extern void sub_001722B0_gen(void);
void sub_001722B0(void)
{
    int mode = punisher_widescreen_get();
    if (uw_is_ultrawide(mode) && uw_switch("PUNISHER_ULTRAWIDE_FOV", &uw_fov_switch) && uw_full_view())
        MEMF(g_esp + 8) = uw_widen_fov(MEMF(g_esp + 8), MEMF(0x0038EA84u), mode);
    sub_001722B0_gen();
}

/* Level-of-detail choosers: run them with the 16:9 horizontal scale. */
static int uw_lod_depth;
static void uw_with_lod(void (*body)(void))
{
    int mode = punisher_widescreen_get();
    if (uw_lod_depth || !uw_is_ultrawide(mode) || !uw_switch("PUNISHER_ULTRAWIDE_FOV", &uw_fov_switch)) {
        body();
        return;
    }
    {
        float was = MEMF(UW_PROJ_X), now = was * uw_widening(mode);
        MEMF(UW_PROJ_X) = now;
        ++uw_lod_depth;
        body();
        --uw_lod_depth;
        if (MEMF(UW_PROJ_X) == now) MEMF(UW_PROJ_X) = was;
    }
}
extern void sub_00026500_gen(void);
extern void sub_0002B710_gen(void);
extern void sub_0003B260_gen(void);
extern void sub_00051A40_gen(void);
extern void sub_00173060_gen(void);
extern void sub_001A7C80_gen(void);
void sub_00026500(void) { uw_with_lod(sub_00026500_gen); }
void sub_0002B710(void) { uw_with_lod(sub_0002B710_gen); }
void sub_0003B260(void) { uw_with_lod(sub_0003B260_gen); }
void sub_00051A40(void) { uw_with_lod(sub_00051A40_gen); }
void sub_00173060(void) { uw_with_lod(sub_00173060_gen); }
void sub_001A7C80(void) { uw_with_lod(sub_001A7C80_gen); }

/* The 2D commit. */
extern void sub_00179E60_gen(void);
void sub_00179E60(void)
{
    int mode = MEM32(UW_VERT_FORMAT) == 0x244u ? uw_interface_mode() : 0;
    if (mode) {
        uint32_t at = MEM32(UW_VERTS), n = MEM32(UW_VERT_COUNT), i;
        int32_t w = (int32_t)MEM32(UW_SCREEN_W);
        if (at && n && n <= 256u && w > 0) {
            float lo = MEMF(at), hi = lo;
            for (i = 1; i < n; ++i) {
                float x = MEMF(at + i * 64u);
                if (x < lo) lo = x;
                if (x > hi) hi = x;
            }
            if (!uw_full_view() || !uw_spans(lo, hi, w))
                for (i = 0; i < n; ++i)
                    MEMF(at + i * 64u) = uw_hud_x(MEMF(at + i * 64u), uw_anchored ? uw_anchor : uw_centre(w), mode);
        }
    }
    sub_00179E60_gen();
}

/* The clip rectangle: edx x, ecx width, eax height, (y) -> SetViewport({x, y,
 * width, height, min z, max z}). The game's own copy of it stays as it is. */
extern void sub_0016FE10_gen(void);
extern void sub_0031E940_gen(void);
static int uw_in_clip;
void sub_0016FE10(void) { ++uw_in_clip; sub_0016FE10_gen(); --uw_in_clip; }
void sub_0031E940(void)
{
    int mode = uw_in_clip ? uw_interface_mode() : 0;
    if (mode && !uw_full_view()) {
        uint32_t rect = MEM32(g_esp + 4);
        int32_t w = (int32_t)MEM32(UW_SCREEN_W);
        if (rect && w > 0) {
            int32_t x = (int32_t)MEM32(rect), cx = (int32_t)MEM32(rect + 8);
            uw_hud_rect(&x, &cx, uw_anchored ? uw_anchor : uw_centre(w), w, mode);
            MEM32(rect) = (uint32_t)x;
            MEM32(rect + 8) = (uint32_t)cx;
        }
    }
    sub_0031E940_gen();
}

/* World to screen (ebx = point; x*, y*, scale*, clamp). */
extern void sub_00174620_gen(void);
void sub_00174620(void)
{
    uint32_t out = MEM32(g_esp + 4);
    sub_00174620_gen();
    if (uw_anchor_next && out && (g_eax & 0xFFu)) {
        uw_anchor = MEMF(out) + (float)(int32_t)MEM32(UW_VIEW_X);
        uw_anchored = 1;
    }
}
extern void sub_000A1B80_gen(void);
void sub_000A1B80(void)
{
    uw_anchor_next = 1;
    sub_000A1B80_gen();
    uw_anchor_next = uw_anchored = 0;
}
extern void sub_0009D520_gen(void);
void sub_0009D520(void) { ++uw_exempt; sub_0009D520_gen(); --uw_exempt; }

/* Off-screen pictures drawn in the corner of the frame or in targets of their
 * own: the weapon icon, light-space shadow pictures, glow passes. */
extern void sub_0009E1F0_gen(void);
extern void sub_001A6A60_gen(void);
extern void sub_00174910_gen(void);
extern void sub_00175070_gen(void);
extern void sub_00176150_gen(void);
void sub_0009E1F0(void) { ++uw_exempt; sub_0009E1F0_gen(); --uw_exempt; }
void sub_001A6A60(void) { ++uw_exempt; sub_001A6A60_gen(); --uw_exempt; }
void sub_00174910(void) { ++uw_exempt; sub_00174910_gen(); --uw_exempt; }
void sub_00175070(void) { ++uw_exempt; sub_00175070_gen(); --uw_exempt; }
void sub_00176150(void) { ++uw_exempt; sub_00176150_gen(); --uw_exempt; }
