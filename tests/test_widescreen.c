/* Widescreen hook: writes the game's own widescreen aspect only over its own
 * 4:3 value, respects the debug switch and size bounds, and parses modes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "patches/widescreen/widescreen.h"

static int failures;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %d: %s\n", __LINE__, #x); ++failures; } } while (0)

static void put_i(uint8_t *m, uint32_t va, int32_t v) { memcpy(m + va, &v, 4); }
static void put_f(uint8_t *m, uint32_t va, float v) { memcpy(m + va, &v, 4); }
static float get_f(const uint8_t *m, uint32_t va) { float v; memcpy(&v, m + va, 4); return v; }

int main(void)
{
    uint8_t *m = calloc(1, 0x00E00000u);
    if (!m) return 2;
    CHECK(punisher_widescreen_mode(NULL) == PUNISHER_WIDESCREEN_OFF);
    CHECK(punisher_widescreen_mode("") == PUNISHER_WIDESCREEN_OFF);
    CHECK(punisher_widescreen_mode("0") == PUNISHER_WIDESCREEN_OFF);
    CHECK(punisher_widescreen_mode("1") == PUNISHER_WIDESCREEN_ON);
    CHECK(punisher_widescreen_mode("yes") == PUNISHER_WIDESCREEN_INVALID);

    put_i(m, 0x00D43B58u, 640); put_i(m, 0x00D43B5Cu, 480);
    m[0x0038EAA8u] = 1;
    float four_three = (640.0f / 480.0f) * 0.75f, wide = (640.0f / 480.0f) * 0.5625f;
    put_f(m, 0x00BA7B9Cu, four_three);
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_OFF) == 0);
    CHECK(get_f(m, 0x00BA7B9Cu) == four_three);
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_ON) == 1);
    CHECK(get_f(m, 0x00BA7B9Cu) == wide);
    /* Already widescreen: no second write. */
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_ON) == 0);
    CHECK(get_f(m, 0x00BA7B9Cu) == wide);
    /* A value the game did not compute for this size is left alone. */
    put_f(m, 0x00BA7B9Cu, 0.9f);
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_ON) == 0);
    CHECK(get_f(m, 0x00BA7B9Cu) == 0.9f);
    /* Off restores the game's own 4:3 value only where the widescreen value is. */
    put_f(m, 0x00BA7B9Cu, wide);
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_OFF) == 1);
    CHECK(get_f(m, 0x00BA7B9Cu) == four_three);
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_OFF) == 0);
    /* Debug switch off: the game's own widescreen branch would not run. */
    put_f(m, 0x00BA7B9Cu, four_three); m[0x0038EAA8u] = 0;
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_ON) == 0);
    CHECK(get_f(m, 0x00BA7B9Cu) == four_three);
    /* Invalid size is never used. */
    m[0x0038EAA8u] = 1; put_i(m, 0x00D43B5Cu, 0);
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_ON) == 0);
    /* A recomputation at another size is converted for that size. */
    put_i(m, 0x00D43B58u, 720); put_i(m, 0x00D43B5Cu, 480);
    put_f(m, 0x00BA7B9Cu, (720.0f / 480.0f) * 0.75f);
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_ON) == 1);
    CHECK(get_f(m, 0x00BA7B9Cu) == (720.0f / 480.0f) * 0.5625f);

    /* Ultrawide (issue #3): parsed, converted from 4:3 or another mode of this
     * hook, and back to 4:3; a foreign value is still never touched. */
    CHECK(punisher_widescreen_mode("16:9") == PUNISHER_WIDESCREEN_ON);
    CHECK(punisher_widescreen_mode("21:9") == PUNISHER_WIDESCREEN_21_9);
    CHECK(punisher_widescreen_mode("32:9") == PUNISHER_WIDESCREEN_32_9);
    CHECK(punisher_widescreen_mode("2") == PUNISHER_WIDESCREEN_INVALID);
    CHECK(strcmp(punisher_widescreen_display_aspect(PUNISHER_WIDESCREEN_OFF), "") == 0);
    CHECK(strcmp(punisher_widescreen_display_aspect(PUNISHER_WIDESCREEN_ON), "16:9") == 0);
    CHECK(strcmp(punisher_widescreen_display_aspect(PUNISHER_WIDESCREEN_21_9), "64:27") == 0);
    CHECK(strcmp(punisher_widescreen_display_aspect(PUNISHER_WIDESCREEN_32_9), "32:9") == 0);
    put_i(m, 0x00D43B58u, 640); put_i(m, 0x00D43B5Cu, 480);
    put_f(m, 0x00BA7B9Cu, four_three);
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_32_9) == 1);
    CHECK(get_f(m, 0x00BA7B9Cu) == (640.0f / 480.0f) * (9.0f / 32.0f));
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_32_9) == 0);
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_21_9) == 1);
    CHECK(get_f(m, 0x00BA7B9Cu) == (640.0f / 480.0f) * (27.0f / 64.0f));
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_ON) == 1);
    CHECK(get_f(m, 0x00BA7B9Cu) == wide);
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_32_9) == 1);
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_OFF) == 1);
    CHECK(get_f(m, 0x00BA7B9Cu) == four_three);
    put_f(m, 0x00BA7B9Cu, 0.9f);
    CHECK(punisher_widescreen_apply(m, PUNISHER_WIDESCREEN_32_9) == 0);
    CHECK(punisher_widescreen_apply(m, 7) == 0);
    free(m);
    printf("widescreen hook: %d failures\n", failures);
    return failures != 0;
}
