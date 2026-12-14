/* The recompilation's settings backend; see recomp_settings.h. */
#include "recomp_settings.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../patches/uncensored/env_kill_color.h"
#include "../patches/uncensored/asset_overlay.h"
#include "../patches/cheats/cheats.h"
#include "../patches/widescreen/widescreen.h"
#include "../patches/frame_cap.h"

#ifdef _WIN32
#include <windows.h>
#define RS_CAS(p, o, n) (InterlockedCompareExchange((volatile LONG *)(p), (n), (o)) == (o))
#define RS_STORE(p, v) InterlockedExchange((volatile LONG *)(p), (v))
#define RS_LOAD(p) InterlockedCompareExchange((volatile LONG *)(p), 0, 0)
#define RS_YIELD() SwitchToThread()
#else
#include <sched.h>
#define RS_CAS(p, o, n) __sync_bool_compare_and_swap((p), (o), (n))
#define RS_STORE(p, v) __atomic_store_n((p), (v), __ATOMIC_SEQ_CST)
#define RS_LOAD(p) __atomic_load_n((p), __ATOMIC_SEQ_CST)
#define RS_YIELD() sched_yield()
#endif

static volatile long s_lock;
static void lock(void) { while (!RS_CAS(&s_lock, 0, 1)) RS_YIELD(); }
static void unlock(void) { RS_STORE(&s_lock, 0); }

static const int kCaps[3] = {60, 120, 0};

/* settings.ini keys; -1 = absent. */
typedef struct { int scale, fps, uncensored, widescreen, surround; } Ini;

static int s_ready;
static Ini read_ini(void);
static int s_uncensored;          /* what the F1 menu and the page show */
static int s_scale_now = 1;       /* PUNISHER_RENDER_SCALE at start */
static int s_wide_now;            /* started at 32:9: twice the width (d3d11_renderer.cpp) */
static int s_wide_allowed = 1;    /* PUNISHER_RENDER_WIDE=0 turns that off */
static int s_scale_saved;         /* settings.ini render_scale (0 = none) */
static int s_surround_now;        /* RECOMP_AUDIO_SURROUND at start */
static int s_surround_saved;      /* what the player chose, for the next start */
static int s_fps_cap;             /* limit in force, 0 = uncapped */
static volatile long s_full_request;
static volatile long s_full_on, s_full_supported = -1;   /* -1: not reported yet */


static void init(void)
{
    const char *v;
    if (s_ready)
        return;
    s_uncensored = punisher_env_kill_color_available() ? punisher_env_kill_color_live() != 0
                                                       : punisher_asset_overlay_installed() != 0;
    v = getenv("PUNISHER_RENDER_SCALE");
    s_scale_now = v && atoi(v) >= 1 && atoi(v) <= 4 ? atoi(v) : 1;
    v = getenv("PUNISHER_RENDER_WIDE");
    s_wide_allowed = !(v && v[0] == '0');
    v = getenv("PUNISHER_WIDESCREEN");
    s_wide_now = s_wide_allowed && v && !strcmp(v, "32:9");
    v = getenv("PUNISHER_FRAME_CAP");
    s_fps_cap = v && atoi(v) >= 10 && atoi(v) <= 1000 ? atoi(v) : 0;
    {
        Ini saved = read_ini();
        s_scale_saved = saved.scale > 0 ? saved.scale : 0;
        v = getenv("RECOMP_AUDIO_SURROUND");
        s_surround_now = v && !strcmp(v, "1");
        s_surround_saved = saved.surround >= 0 ? saved.surround : s_surround_now;
    }
    s_ready = 1;
}

static const char *ini_path(void)
{
    const char *p = getenv("PUNISHER_SETTINGS");
    return p && *p ? p : NULL;
}

static Ini read_ini(void)
{
    Ini s = {-1, -1, -1, -1, -1};
    const char *path = ini_path();
    FILE *f = path ? fopen(path, "r") : NULL;
    char line[160];
    int v;
    if (!f)
        return s;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "render_scale=%d", &v) == 1 && v >= 1 && v <= 4) s.scale = v;
        else if (sscanf(line, "fps_cap=%d", &v) == 1 && v >= 0 && v <= 1000) s.fps = v;
        else if (sscanf(line, "uncensored=%d", &v) == 1 && (v == 0 || v == 1)) s.uncensored = v;
        else if (sscanf(line, "widescreen=%d", &v) == 1 && v >= 0 && v < PUNISHER_WIDESCREEN_MODES) s.widescreen = v;
        else if (sscanf(line, "surround=%d", &v) == 1 && (v == 0 || v == 1)) s.surround = v;
    }
    fclose(f);
    return s;
}

static int write_ini(const Ini *s)
{
    const char *path = ini_path();
    FILE *f = path ? fopen(path, "w") : NULL;
    if (!f)
        return 0;
    fputs("# Recomp settings (F1 menu or Options > Recomp Options); read by the launcher at start.\n", f);
    if (s->uncensored >= 0) fprintf(f, "uncensored=%d\n", s->uncensored);
    if (s->widescreen >= 0) fprintf(f, "widescreen=%d\n", s->widescreen);
    if (s->fps >= 0) fprintf(f, "fps_cap=%d\n", s->fps);
    if (s->scale > 0) fprintf(f, "render_scale=%d\n", s->scale);
    if (s->surround >= 0) fprintf(f, "surround=%d\n", s->surround);
    return fclose(f) == 0;
}

/* Change one key of settings.ini (callers hold the lock). */
static void save_key(int which, int value)
{
    Ini s = read_ini();
    switch (which) {
    case 0: s.uncensored = value; break;
    case 1: s.widescreen = value; break;
    case 2: s.fps = value; break;
    case 3: s.scale = value; break;
    case 4: s.surround = value; break;
    }
    write_ini(&s);
}

static void log_change(const char *who, const char *what, const char *value)
{
    fprintf(stderr, "[RECOMP SETTINGS] %s: %s %s\n", who ? who : "?", what, value);
    fflush(stderr);
}

const char *recomp_setting_label(int id)
{
    static const char *const labels[RECOMP_SET_COUNT] = {
        "Uncensored", "Aspect Ratio", "Fullscreen", "Frame Rate", "Render Scale", "Surround Sound",
        "Invulnerable", "Infinite Slaughter Mode", "Unlimited Environment Kills", "Unlimited Ammo"};
    return id >= 0 && id < RECOMP_SET_COUNT ? labels[id] : "";
}

int recomp_setting_choices(int id)
{
    switch (id) {
    case RECOMP_SET_WIDESCREEN: return PUNISHER_WIDESCREEN_MODES;
    case RECOMP_SET_FRAME_RATE: return 3;
    case RECOMP_SET_RENDER_SCALE: return 4;
    default: return id >= 0 && id < RECOMP_SET_COUNT ? 2 : 0;
    }
}

static int fps_index(int fps)
{
    return fps == 120 ? 1 : fps == 0 ? 2 : 0;   /* any other limit shows as the 60 row's slot */
}

int recomp_setting_get(int id)
{
    init();
    switch (id) {
    case RECOMP_SET_UNCENSORED: return s_uncensored;
    case RECOMP_SET_WIDESCREEN: return punisher_widescreen_get();
    case RECOMP_SET_FULLSCREEN: return RS_LOAD(&s_full_on) != 0;
    case RECOMP_SET_FRAME_RATE: return fps_index(s_fps_cap);
    case RECOMP_SET_RENDER_SCALE: return (s_scale_saved ? s_scale_saved : s_scale_now) - 1;
    case RECOMP_SET_SURROUND: return s_surround_saved;
    case RECOMP_SET_CHEAT_INVULNERABLE: return punisher_cheat_get(PUNISHER_CHEAT_INVULNERABLE) != 0;
    case RECOMP_SET_CHEAT_SLAUGHTER: return punisher_cheat_get(PUNISHER_CHEAT_SLAUGHTER) != 0;
    case RECOMP_SET_CHEAT_ENV_KILLS: return punisher_cheat_get(PUNISHER_CHEAT_ENV_ACTIONS) != 0;
    case RECOMP_SET_CHEAT_AMMO: return punisher_cheat_get(PUNISHER_CHEAT_AMMO) != 0;
    }
    return 0;
}

const char *recomp_setting_value_text(int id, int value)
{
    static const char *const fps[3] = {"60 FPS", "120 FPS", "Uncapped"};
    static const char *const scale[4] = {"1X", "2X", "3X", "4X"};
    static const char *const aspect[PUNISHER_WIDESCREEN_MODES] = {"4:3", "16:9", "21:9", "32:9"};
    if (id == RECOMP_SET_WIDESCREEN)
        return value >= 0 && value < PUNISHER_WIDESCREEN_MODES ? aspect[value] : "";
    if (id == RECOMP_SET_FRAME_RATE)
        return value >= 0 && value < 3 ? fps[value] : "";
    if (id == RECOMP_SET_RENDER_SCALE)
        return value >= 0 && value < 4 ? scale[value] : "";
    return value ? "On" : "Off";
}

int recomp_setting_available(int id)
{
    init();
    if (id == RECOMP_SET_RENDER_SCALE || id == RECOMP_SET_SURROUND)   /* both need a place to be saved */
        return ini_path() != NULL;
    if (id == RECOMP_SET_FULLSCREEN)
        return RS_LOAD(&s_full_supported) != 0;
    return id >= 0 && id < RECOMP_SET_COUNT;
}

int recomp_setting_needs_restart(int id)
{
    init();
    /* Uncensored turned on in a run the launcher started retail: the kill
     * colour changes now, the blood tables (asset overlay) at the next start. */
    if (id == RECOMP_SET_UNCENSORED)
        return s_uncensored && !punisher_asset_overlay_installed();
    if (id == RECOMP_SET_SURROUND)
        return s_surround_saved != s_surround_now;
    if (id != RECOMP_SET_RENDER_SCALE)
        return 0;
    /* Switched to 32:9 in this run: its double width needs a start too. */
    return (s_scale_saved && s_scale_saved != s_scale_now)
        || (!s_wide_now && recomp_settings_width_next(1) > 640);
}

static void apply_uncensored(int on, const char *who)
{
    s_uncensored = on;
    punisher_env_kill_color_set(on);
    punisher_asset_overlay_set_active(on);
    save_key(0, on);
    log_change(who, "uncensored", on ? "on" : "off");
}

/* mode: 0 4:3, 1 16:9, 2 21:9, 3 32:9. The game's projection follows at its
 * next frame; the presenters read the display shape every frame. */
static void apply_widescreen(int mode, const char *who)
{
    static const char *const names[PUNISHER_WIDESCREEN_MODES] = {"4:3", "16:9", "21:9", "32:9"};
    const char *shape = punisher_widescreen_display_aspect(mode);
    punisher_widescreen_set(mode);
#ifdef _WIN32
    _putenv_s("RECOMP_DISPLAY_ASPECT", shape);
#else
    if (*shape) setenv("RECOMP_DISPLAY_ASPECT", shape, 1); else unsetenv("RECOMP_DISPLAY_ASPECT");
#endif
    save_key(1, mode);
    log_change(who, "aspect ratio", names[mode]);
}

void recomp_settings_set_fps_cap(int fps, const char *who)
{
    char text[24];
    lock();
    init();
    punisher_frame_cap_set(fps);
    s_fps_cap = fps;
    save_key(2, fps);
    unlock();
    snprintf(text, sizeof text, fps ? "%d fps" : "uncapped", fps);
    log_change(who, "frame rate", text);
}

int recomp_setting_set(int id, int value, const char *who)
{
    int n = recomp_setting_choices(id);
    if (n <= 0 || value < 0 || value >= n || !recomp_setting_available(id))
        return 0;
    if (recomp_setting_get(id) == value)
        return 0;
    if (id == RECOMP_SET_FRAME_RATE) {
        recomp_settings_set_fps_cap(kCaps[value], who);
        return 1;
    }
    lock();
    init();
    switch (id) {
    case RECOMP_SET_UNCENSORED: apply_uncensored(value, who); break;
    case RECOMP_SET_WIDESCREEN: apply_widescreen(value, who); break;
    case RECOMP_SET_FULLSCREEN:
        RS_STORE(&s_full_request, 1);
        log_change(who, "fullscreen", value ? "on (requested)" : "off (requested)");
        break;
    case RECOMP_SET_RENDER_SCALE: {
        char text[48];
        s_scale_saved = value + 1;
        save_key(3, value + 1);
        snprintf(text, sizeof text, "%dx (next start; running %dx)", value + 1, s_scale_now);
        log_change(who, "render scale", text);
        break;
    }
    case RECOMP_SET_SURROUND:   /* the game sets up its sound once, at start */
        s_surround_saved = value;
        save_key(4, value);
        log_change(who, "surround sound", value ? "on (next start)" : "off (next start)");
        break;
    default: {
        static const int cheat[4] = {PUNISHER_CHEAT_INVULNERABLE, PUNISHER_CHEAT_SLAUGHTER,
                                     PUNISHER_CHEAT_ENV_ACTIONS, PUNISHER_CHEAT_AMMO};
        int c = cheat[id - RECOMP_SET_CHEAT_INVULNERABLE];
        punisher_cheat_set(c, value);
        log_change(who, punisher_cheat_name(c), value ? "on" : "off");
    }
    }
    unlock();
    return 1;
}

int recomp_setting_step(int id, int dir, const char *who)
{
    int n = recomp_setting_choices(id);
    int v;
    if (n <= 0)
        return 0;
    v = (recomp_setting_get(id) + (dir < 0 ? n - 1 : 1)) % n;
    recomp_setting_set(id, v, who);
    return recomp_setting_get(id);
}

void recomp_settings_restore_defaults(const char *who)
{
    int id;
    recomp_setting_set(RECOMP_SET_UNCENSORED, 1, who);
    recomp_setting_set(RECOMP_SET_WIDESCREEN, 1, who);
    recomp_setting_set(RECOMP_SET_FRAME_RATE, 0, who);
    if (recomp_setting_available(RECOMP_SET_RENDER_SCALE))
        recomp_setting_set(RECOMP_SET_RENDER_SCALE, 0, who);
    if (recomp_setting_available(RECOMP_SET_SURROUND))
        recomp_setting_set(RECOMP_SET_SURROUND, 0, who);
    for (id = RECOMP_SET_CHEAT_INVULNERABLE; id <= RECOMP_SET_CHEAT_AMMO; ++id)
        recomp_setting_set(id, 0, who);
    log_change(who, "defaults", "restored");
}

int recomp_settings_scale_now(void) { init(); return s_scale_now; }
int recomp_settings_width_now(void) { init(); return 640 * s_scale_now * (s_wide_now ? 2 : 1); }
int recomp_settings_width_next(int scale)
{
    init();
    return 640 * scale * (s_wide_allowed && punisher_widescreen_get() == 3 ? 2 : 1);
}
int recomp_settings_fps_cap(void) { init(); return s_fps_cap; }

int recomp_settings_take_fullscreen_request(void)
{
    return RS_CAS(&s_full_request, 1, 0) ? 1 : 0;
}

void recomp_settings_note_fullscreen(int on, int supported)
{
    RS_STORE(&s_full_on, on ? 1 : 0);
    RS_STORE(&s_full_supported, supported ? 1 : 0);
}

void recomp_settings_unlock_all(const char *who)
{
    if (punisher_unlock_all_state() != 0)
        return;
    punisher_unlock_all_request();
    log_change(who, "unlock all missions", "requested");
}

int recomp_settings_unlock_all_state(void) { return punisher_unlock_all_state(); }
