/*
 * Optional native widescreen: the game's own anamorphic 16:9 projection.
 *
 * The supplied retail XBE (SHA-256 890b2343..., checked by
 * scripts/prepare_native_probe.py) builds its D3D present parameters in
 * sub_00176ED0. When XGetVideoFlags (sub_001C9C18, its only caller is here)
 * reports the console's widescreen setting and the debug-console byte
 * "widescreen" at 0x0038EAA8 is set (retail .data value 1), it stores
 *     aspect = width / height * 0.5625     (constant at 0x003817D4)
 * instead of
 *     aspect = width / height * 0.75       (constant at 0x00381694)
 * in the float at 0x00BA7B9C, with width/height the ints at 0x00D43B58/5C.
 * That float has one reader, the projection setup at 0x00172384. The branch
 * also sets D3DPRESENTFLAG_WIDESCREEN, which on a console only selects the TV
 * encoder's anamorphic output; reporting the setting through the emulated
 * EEPROM makes the XDK's display-mode path stall in this runtime.
 *
 * So the host applies exactly the game's widescreen value: whenever the float
 * holds the game's own 4:3 result for the current size, it is replaced with
 * the widescreen result computed the same way. A recomputation (device reset)
 * is caught at the next call. The presenter shows the frame at 16:9
 * (RECOMP_DISPLAY_ASPECT). The HUD is drawn as the game draws it in its own
 * widescreen mode.
 *
 * PUNISHER_WIDESCREEN=1 (or 16:9), 21:9 or 32:9 enables it; unset or 0 leaves
 * the game untouched.
 */
#include "widescreen.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define WS_ASPECT_VA   0x00BA7B9Cu
#define WS_WIDTH_VA    0x00D43B58u
#define WS_HEIGHT_VA   0x00D43B5Cu
#define WS_DEBUG_VA    0x0038EAA8u

static int s_mode = -1;

/* Projection factor per mode: the game multiplies width/height by 0.75 for
 * 4:3 and 0.5625 (9/16) for its own 16:9. The ultrawide modes use the same
 * formula with the display's height/width: 21:9 is 64:27 (2560x1080 and, within
 * a few pixels, 3440x1440), 32:9 is 5120x1440 / 3840x1080 (issue #3). */
static const float k_factor[4] = {0.75f, 0.5625f, 27.0f / 64.0f, 9.0f / 32.0f};
static const char *const k_display[4] = {"", "16:9", "64:27", "32:9"};

int punisher_widescreen_mode(const char *value)
{
    if (value == NULL || value[0] == '\0' || strcmp(value, "0") == 0)
        return PUNISHER_WIDESCREEN_OFF;
    if (strcmp(value, "1") == 0 || strcmp(value, "16:9") == 0)
        return PUNISHER_WIDESCREEN_ON;
    if (strcmp(value, "21:9") == 0)
        return PUNISHER_WIDESCREEN_21_9;
    if (strcmp(value, "32:9") == 0)
        return PUNISHER_WIDESCREEN_32_9;
    return PUNISHER_WIDESCREEN_INVALID;
}

const char *punisher_widescreen_display_aspect(int mode)
{
    return mode >= 0 && mode < PUNISHER_WIDESCREEN_MODES ? k_display[mode] : "";
}

int punisher_widescreen_apply(uint8_t *guest_base, int mode)
{
    float aspect, target, ratio;
    int32_t w, h;
    int m, known;

    if (guest_base == NULL || mode < 0 || mode >= PUNISHER_WIDESCREEN_MODES)
        return 0;
    /* The game's own switch must still allow widescreen. */
    if (mode != PUNISHER_WIDESCREEN_OFF && guest_base[WS_DEBUG_VA] == 0)
        return 0;
    memcpy(&w, guest_base + WS_WIDTH_VA, 4);
    memcpy(&h, guest_base + WS_HEIGHT_VA, 4);
    if (w <= 0 || h <= 0 || w > 4096 || h > 4096)
        return 0;
    memcpy(&aspect, guest_base + WS_ASPECT_VA, 4);
    /* Same operations and order as sub_00176ED0: cvtsi2ss, divss, mulss. */
    ratio = (float)w / (float)h;
    target = ratio * k_factor[mode];
    if (aspect == target)
        return 0;
    /* Only ever replace the game's own 4:3 value or one this hook wrote for
     * this size (a live change between modes, or back to 4:3). */
    known = 0;
    for (m = 0; m < PUNISHER_WIDESCREEN_MODES; ++m)
        if (aspect == ratio * k_factor[m])
            known = 1;
    if (!known)
        return 0;
    memcpy(guest_base + WS_ASPECT_VA, &target, 4);
    return 1;
}

static volatile int s_live = -1;   /* -1: follow PUNISHER_WIDESCREEN */
static int s_touched;              /* widescreen was ever applied this run */

void punisher_widescreen_set(int mode)
{
    s_live = mode >= 0 && mode < PUNISHER_WIDESCREEN_MODES ? mode : PUNISHER_WIDESCREEN_OFF;
}

int punisher_widescreen_get(void)
{
    int mode;
    if (s_live >= 0)
        return s_live;
    mode = punisher_widescreen_mode(getenv("PUNISHER_WIDESCREEN"));
    return mode > 0 ? mode : PUNISHER_WIDESCREEN_OFF;
}

int punisher_widescreen_tick(uint8_t *guest_base)
{
    if (s_mode < 0)
        s_mode = punisher_widescreen_mode(getenv("PUNISHER_WIDESCREEN"));
    if (s_mode == PUNISHER_WIDESCREEN_INVALID)
        return -1;
    {
        int mode = s_live >= 0 ? s_live : s_mode;
        /* Off only ever undoes this hook's own value. */
        if (mode == PUNISHER_WIDESCREEN_OFF && !s_touched)
            return 0;
        if (mode != PUNISHER_WIDESCREEN_OFF)
            s_touched = 1;
        return punisher_widescreen_apply(guest_base, mode);
    }
}
