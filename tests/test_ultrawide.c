/* src/patches/ultrawide_math.h: FOV widening and interface scaling. */
#include "patches/ultrawide_math.h"
#include <stdio.h>
static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failed = 1; } } while (0)
static double tan_half(double degrees, double gain) { return tan(degrees * gain * 3.14159265358979323846 / 360.0); }
int main(void)
{
    static const float aspect_factor[4] = {0.75f, 0.5625f, 27.0f / 64.0f, 9.0f / 32.0f}; /* widescreen.c */
    const float gain = 1.11f;
    int mode, fov;
    CHECK(!uw_is_ultrawide(0) && !uw_is_ultrawide(1) && uw_is_ultrawide(2) && uw_is_ultrawide(3) && !uw_is_ultrawide(-1));
    for (mode = 2; mode <= 3; ++mode)
        for (fov = 5; fov <= 120; fov += 5) {
            double before = tan_half(fov, gain), after = tan_half(uw_widen_fov((float)fov, gain, mode), gain);
            /* Same vertical view as the game's 16:9: tan(h) * factor. */
            CHECK(fabs(after * aspect_factor[mode] / (before * aspect_factor[1]) - 1.0) < 1e-4);
        }
    CHECK(uw_widen_fov(60.0f, gain, 1) > 59.999f && uw_widen_fov(60.0f, gain, 1) < 60.001f);
    CHECK(uw_widen_fov(0.0f, gain, 3) == 0.0f && uw_widen_fov(175.0f, gain, 3) == 175.0f);
    for (mode = 2; mode <= 3; ++mode) {
        /* 100 x 100 guest pixels are square on the display: the frame is
         * 640x480 shown at (16/9) * widening. */
        float w = uw_hud_x(370.0f, uw_centre(640), mode) - uw_hud_x(270.0f, uw_centre(640), mode);
        double shown = w / 640.0 * (16.0 / 9.0 * uw_widening(mode)), tall = 100.0 / 480.0;
        CHECK(fabs(shown / tall - 1.0) < 1e-4);
        CHECK(uw_hud_x(uw_centre(640), uw_centre(640), mode) == uw_centre(640));
    }
    CHECK(uw_spans(-0.5f, 639.5f, 640) && uw_spans(0.0f, 640.0f, 640) && !uw_spans(0.0f, 320.0f, 640) && !uw_spans(100.0f, 640.0f, 640));
    {
        int32_t x = 100, w = 200;
        uw_hud_rect(&x, &w, uw_centre(640), 640, 3);      /* 320 -/+ ... * 0.375 */
        CHECK(x == 237 && x + w == 313);
        x = 0; w = 4;
        uw_hud_rect(&x, &w, 0.0f, 640, 3);
        CHECK(x == 0 && w >= 1);
    }
    if (!failed) puts("ultrawide math ok");
    return failed;
}
