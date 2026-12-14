/*
 * The recompilation's own settings, in one place (platform-free C).
 *
 * Two front ends show the same settings and change them only through this
 * file: the F1 overlay (src/ui/f1_menu_ui.cpp, ImGui) and "Recomp Options"
 * inside the game's own Options menu (src/patches/recomp_options.inc, the
 * game's menu widgets). Neither keeps a copy of a value.
 *
 * Every change applies at once where the game allows it and is saved to the
 * play profile's settings.ini (PUNISHER_SETTINGS), which the launchers read
 * at start (scripts/play_native.py, scripts/play_native_linux.py):
 *   uncensored=0|1  widescreen=0..3 (4:3, 16:9, 21:9, 32:9)  fps_cap=N  render_scale=1..4  surround=0|1
 * Render scale needs a restart (the renderer's targets are sized at start).
 * Fullscreen is the window's state; the cheats are off at every start.
 *
 * Thread-safe: the game thread (in-game page) and the presenter thread (F1)
 * may both call it.
 */
#ifndef PUNISHER_RECOMP_SETTINGS_H
#define PUNISHER_RECOMP_SETTINGS_H
#ifdef __cplusplus
extern "C" {
#endif

enum RecompSetting {
    RECOMP_SET_UNCENSORED,      /* 0 off, 1 on */
    RECOMP_SET_WIDESCREEN,      /* aspect ratio: 0 4:3, 1 16:9, 2 21:9, 3 32:9 */
    RECOMP_SET_FULLSCREEN,      /* 0 window, 1 fullscreen */
    RECOMP_SET_FRAME_RATE,      /* 0 60 fps, 1 120 fps, 2 uncapped */
    RECOMP_SET_RENDER_SCALE,    /* 0..3 = 1x..4x (next start) */
    RECOMP_SET_SURROUND,        /* 0 stereo, 1 5.1 (next start) */
    RECOMP_SET_CHEAT_INVULNERABLE,
    RECOMP_SET_CHEAT_SLAUGHTER,
    RECOMP_SET_CHEAT_ENV_KILLS,
    RECOMP_SET_CHEAT_AMMO,
    RECOMP_SET_COUNT
};

const char *recomp_setting_label(int id);          /* "Frame Rate" */
int recomp_setting_choices(int id);                /* number of values */
int recomp_setting_get(int id);                    /* current value, 0..choices-1 */
/* Value text for the game's menu (its font is capitals only); "60 FPS". */
const char *recomp_setting_value_text(int id, int value);
/* Set, apply and save. Returns 1 when the value changed. */
int recomp_setting_set(int id, int value, const char *who);
/* Next/previous value, wrapping. Returns the new value. */
int recomp_setting_step(int id, int dir, const char *who);
/* Whether the platform supports it (render scale and fullscreen may not). */
int recomp_setting_available(int id);
/* 1 when the saved value differs from what is running (render scale, surround). */
int recomp_setting_needs_restart(int id);
/* Defaults: uncensored, 16:9, 60 fps, 1x, stereo, cheats off (fullscreen unchanged). */
void recomp_settings_restore_defaults(const char *who);

/* Render scale running now (1..4) and the frame limit now in force (0 off). */
int recomp_settings_scale_now(void);
/* Width drawn now, and at the next start with `scale` (1..4) and the aspect
 * ratio chosen now: 640 per step, twice that at 32:9. The height is 480 per step. */
int recomp_settings_width_now(void);
int recomp_settings_width_next(int scale);
int recomp_settings_fps_cap(void);
/* Set the frame limit directly (F1 may show a launcher-given odd limit). */
void recomp_settings_set_fps_cap(int fps, const char *who);

/* Fullscreen belongs to the presenter's window thread: a change made on
 * another thread is a request the presenter takes (f1_menu_ui_tick), and the
 * presenter reports the window's state back. */
int recomp_settings_take_fullscreen_request(void);   /* 1 once per request */
void recomp_settings_note_fullscreen(int on, int supported);

/* Unlock all missions (one-shot, the game's own developer command). */
void recomp_settings_unlock_all(const char *who);
int recomp_settings_unlock_all_state(void);           /* 0 idle, 1 pending, 2 done */

#ifdef __cplusplus
}
#endif
#endif
