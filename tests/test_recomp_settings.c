/* src/ui/recomp_settings.c, the settings shared by the F1 menu and Options >
 * Recomp Options: values, stepping, settings.ini round trip, defaults,
 * restart markers and the fullscreen hand-off. The game hooks it drives are
 * stubs here that record what was asked of them. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/ui/recomp_settings.h"

static int g_kill_colour = 1, g_overlay_active = 1, g_overlay_installed = 1, g_wide = 1, g_cap = -1;
static int g_cheat[4], g_unlock_state;
int punisher_env_kill_color_available(void) { return 1; }
int punisher_env_kill_color_live(void) { return g_kill_colour; }
void punisher_env_kill_color_set(int colour) { g_kill_colour = colour; }
int punisher_asset_overlay_installed(void) { return g_overlay_installed; }
void punisher_asset_overlay_set_active(int active) { g_overlay_active = active; }
void punisher_widescreen_set(int on) { g_wide = on; }
int punisher_widescreen_get(void) { return g_wide; }
const char *punisher_widescreen_display_aspect(int m) { static const char *d[4] = {"", "16:9", "64:27", "32:9"}; return m >= 0 && m < 4 ? d[m] : ""; }
void punisher_frame_cap_set(int fps) { g_cap = fps; }
const char *punisher_cheat_name(int cheat) { static const char *n[4] = {"a", "b", "c", "d"}; return n[cheat]; }
void punisher_cheat_set(int cheat, int on) { g_cheat[cheat] = on; }
int punisher_cheat_get(int cheat) { return g_cheat[cheat]; }
void punisher_unlock_all_request(void) { g_unlock_state = 1; }
int punisher_unlock_all_state(void) { return g_unlock_state; }

static int failures;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)

static char g_ini[512];
static void read_file(char *out, size_t n)
{
    FILE *f = fopen(g_ini, "r");
    size_t got = f ? fread(out, 1, n - 1, f) : 0;
    out[got] = 0;
    if (f) fclose(f);
}

static void set_env(const char *k, const char *v)
{
#ifdef _WIN32
    _putenv_s(k, v);
#else
    setenv(k, v, 1);
#endif
}

int main(int argc, char **argv)
{
    char text[512];
    FILE *f;
    snprintf(g_ini, sizeof g_ini, "%s", argc > 1 ? argv[1] : "test_recomp_settings.ini");
    f = fopen(g_ini, "w");
    fputs("render_scale=2\nfps_cap=120\n", f);
    fclose(f);
    set_env("PUNISHER_SETTINGS", g_ini);
    set_env("PUNISHER_RENDER_SCALE", "2");
    set_env("PUNISHER_FRAME_CAP", "120");

    /* Starts from what is running. */
    CHECK(recomp_setting_get(RECOMP_SET_UNCENSORED) == 1);
    CHECK(recomp_setting_get(RECOMP_SET_WIDESCREEN) == 1);
    CHECK(recomp_setting_get(RECOMP_SET_FRAME_RATE) == 1);
    CHECK(recomp_setting_get(RECOMP_SET_RENDER_SCALE) == 1);
    CHECK(!recomp_setting_needs_restart(RECOMP_SET_RENDER_SCALE));
    CHECK(strcmp(recomp_setting_value_text(RECOMP_SET_FRAME_RATE, 1), "120 FPS") == 0);
    CHECK(strcmp(recomp_setting_value_text(RECOMP_SET_RENDER_SCALE, 3), "4X") == 0);
    CHECK(strcmp(recomp_setting_value_text(RECOMP_SET_UNCENSORED, 0), "Off") == 0);

    /* Stepping wraps both ways and applies at once. */
    CHECK(recomp_setting_step(RECOMP_SET_FRAME_RATE, 1, "test") == 2 && g_cap == 0);
    CHECK(recomp_setting_step(RECOMP_SET_FRAME_RATE, 1, "test") == 0 && g_cap == 60);
    CHECK(recomp_setting_step(RECOMP_SET_FRAME_RATE, -1, "test") == 2 && g_cap == 0);
    CHECK(recomp_setting_step(RECOMP_SET_UNCENSORED, 1, "test") == 0 && !g_kill_colour && !g_overlay_active);
    CHECK(recomp_setting_step(RECOMP_SET_WIDESCREEN, -1, "test") == 0 && g_wide == 0);
    /* Aspect ratio (issue #3): 4:3, 16:9, 21:9, 32:9; the display shape follows. */
    CHECK(recomp_setting_choices(RECOMP_SET_WIDESCREEN) == 4);
    CHECK(strcmp(recomp_setting_value_text(RECOMP_SET_WIDESCREEN, 3), "32:9") == 0);
    CHECK(recomp_setting_set(RECOMP_SET_WIDESCREEN, 3, "test") == 1 && g_wide == 3);
    CHECK(getenv("RECOMP_DISPLAY_ASPECT") && strcmp(getenv("RECOMP_DISPLAY_ASPECT"), "32:9") == 0);
    read_file(text, sizeof text);
    CHECK(strstr(text, "widescreen=3\n") != NULL);
    /* Issue #5: 32:9 draws twice the width, from the next start. */
    CHECK(recomp_settings_width_now() == 1280 && recomp_settings_width_next(4) == 5120);
    CHECK(recomp_setting_needs_restart(RECOMP_SET_RENDER_SCALE));
    CHECK(recomp_setting_step(RECOMP_SET_WIDESCREEN, -1, "test") == 2 && g_wide == 2);
    CHECK(recomp_settings_width_next(4) == 2560 && !recomp_setting_needs_restart(RECOMP_SET_RENDER_SCALE));
    CHECK(getenv("RECOMP_DISPLAY_ASPECT") && strcmp(getenv("RECOMP_DISPLAY_ASPECT"), "64:27") == 0);
    CHECK(recomp_setting_set(RECOMP_SET_WIDESCREEN, 0, "test") == 1 && g_wide == 0);
    CHECK(!getenv("RECOMP_DISPLAY_ASPECT") || !*getenv("RECOMP_DISPLAY_ASPECT"));
    CHECK(recomp_setting_step(RECOMP_SET_RENDER_SCALE, -1, "test") == 0);
    CHECK(recomp_setting_needs_restart(RECOMP_SET_RENDER_SCALE));
    /* Surround (issue #4): off without a key, saved for the next start. */
    CHECK(recomp_setting_get(RECOMP_SET_SURROUND) == 0 && !recomp_setting_needs_restart(RECOMP_SET_SURROUND));
    CHECK(recomp_setting_step(RECOMP_SET_SURROUND, 1, "test") == 1);
    CHECK(recomp_setting_needs_restart(RECOMP_SET_SURROUND));
    CHECK(recomp_setting_set(RECOMP_SET_CHEAT_AMMO, 1, "test") == 1 && g_cheat[3] == 1);
    CHECK(recomp_setting_set(RECOMP_SET_CHEAT_AMMO, 1, "test") == 0);   /* unchanged */
    CHECK(recomp_setting_set(RECOMP_SET_FRAME_RATE, 3, "test") == 0);  /* out of range */

    /* Saved for the launcher: every key, cheats not. */
    read_file(text, sizeof text);
    CHECK(strstr(text, "uncensored=0\n") != NULL);
    CHECK(strstr(text, "widescreen=0\n") != NULL);
    CHECK(strstr(text, "fps_cap=0\n") != NULL);
    CHECK(strstr(text, "render_scale=1\n") != NULL);
    CHECK(strstr(text, "surround=1\n") != NULL);
    CHECK(strstr(text, "cheat") == NULL);

    /* Uncensored on in a run started retail: blood tables need a restart. */
    g_overlay_installed = 0;
    recomp_setting_set(RECOMP_SET_UNCENSORED, 1, "test");
    CHECK(g_kill_colour == 1 && recomp_setting_needs_restart(RECOMP_SET_UNCENSORED));
    g_overlay_installed = 1;
    CHECK(!recomp_setting_needs_restart(RECOMP_SET_UNCENSORED));

    /* Defaults. */
    recomp_settings_restore_defaults("test");
    CHECK(recomp_setting_get(RECOMP_SET_UNCENSORED) == 1 && g_wide == 1 && g_cap == 60);
    CHECK(recomp_setting_get(RECOMP_SET_RENDER_SCALE) == 0 && g_cheat[3] == 0);
    read_file(text, sizeof text);
    CHECK(strstr(text, "uncensored=1\n") && strstr(text, "widescreen=1\n") && strstr(text, "fps_cap=60\n")
          && strstr(text, "render_scale=1\n") && strstr(text, "surround=0\n"));

    /* Fullscreen: another thread asks, the window thread carries it out once. */
    recomp_settings_note_fullscreen(0, 1);
    CHECK(recomp_setting_available(RECOMP_SET_FULLSCREEN));
    CHECK(!recomp_settings_take_fullscreen_request());
    CHECK(recomp_setting_step(RECOMP_SET_FULLSCREEN, 1, "test") == 0);   /* window state unchanged yet */
    CHECK(recomp_settings_take_fullscreen_request());
    CHECK(!recomp_settings_take_fullscreen_request());
    recomp_settings_note_fullscreen(1, 1);
    CHECK(recomp_setting_get(RECOMP_SET_FULLSCREEN) == 1);
    recomp_settings_note_fullscreen(0, 0);
    CHECK(!recomp_setting_available(RECOMP_SET_FULLSCREEN));
    CHECK(recomp_setting_set(RECOMP_SET_FULLSCREEN, 1, "test") == 0 && !recomp_settings_take_fullscreen_request());

    /* Unlock all: one request. */
    recomp_settings_unlock_all("test");
    CHECK(recomp_settings_unlock_all_state() == 1);

    remove(g_ini);
    if (failures)
        return 1;
    puts("recomp settings: all checks passed");
    return 0;
}
