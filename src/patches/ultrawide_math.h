/* Arithmetic of src/patches/ultrawide.inc (tests/test_ultrawide.c). Modes are
 * punisher_widescreen_get()'s: 2 = 21:9 (64:27), 3 = 32:9. */
#ifndef PUNISHER_ULTRAWIDE_MATH_H
#define PUNISHER_ULTRAWIDE_MATH_H
#include <math.h>
#include <stdint.h>

static int uw_is_ultrawide(int mode) { return mode == 2 || mode == 3; }
/* Display width over a 16:9 display's of the same height. */
static float uw_widening(int mode) { return mode == 3 ? 2.0f : mode == 2 ? 4.0f / 3.0f : 1.0f; }
/* The 4:3 width over the display's: the interface's original shape. */
static float uw_hud_scale(int mode) { return 0.75f / uw_widening(mode); }
/* The horizontal FOV argument (degrees; the game multiplies it by `gain`)
 * whose half-angle tangent is uw_widening times the original's. */
static float uw_widen_fov(float degrees, float gain, int mode)
{
    const double half = 3.14159265358979323846 / 360.0 * gain;
    if (!(degrees > 0.0f) || !(gain > 0.0f) || degrees * gain >= 179.0f) return degrees;
    return (float)(atan(tan(degrees * half) * uw_widening(mode)) / half);
}
static float uw_centre(int32_t width) { return (float)width * 0.5f - 0.5f; }
static int uw_spans(float lo, float hi, int32_t width) { return lo <= 1.0f && hi >= (float)width - 2.0f; }
static float uw_hud_x(float x, float about, int mode) { return about + (x - about) * uw_hud_scale(mode); }
/* A clip rectangle [x, x + width), outward to whole guest pixels, on screen. */
static void uw_hud_rect(int32_t *x, int32_t *width, float about, int32_t screen, int mode)
{
    float left = floorf(uw_hud_x((float)*x - 0.5f, about, mode) + 0.5f);
    float right = ceilf(uw_hud_x((float)(*x + *width) - 0.5f, about, mode) + 0.5f);
    if (left < 0.0f) left = 0.0f;
    if (right > (float)screen) right = (float)screen;
    if (right < left + 1.0f) right = left + 1.0f;
    *x = (int32_t)left;
    *width = (int32_t)(right - left);
}
#endif
