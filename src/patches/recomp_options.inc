/*
 * "Recomp Options": the recompilation's settings inside the game's own
 * Options menu, drawn and driven by the game's own menu code
 * (docs/RECOMP_OPTIONS.md). Included by shared_hooks.inc, so Windows and
 * Linux run the same adapter. Settings live in src/ui/recomp_settings.c,
 * shared with the F1 overlay; nothing here keeps a value.
 *
 * How (the Saints Row recomp's trick, re-derived for this engine): no new
 * screen. Options gets a fifth entry; picking it opens the game's own GAME
 * SETTINGS screen (state 0xC) with a flag set, and while the flag is set
 * that screen shows our rows, values, title and prompts:
 *   - its two list models (labels 0xC1615C, values 0xC16214) point at
 *     guest arrays we own (count +0x14, char** items +0x24);
 *   - the title slot (screen 0xC162D0 + 0x84) points at "Recomp Options";
 *   - the per-frame value refresh (vtable method 10, 0x000BB260) writes our
 *     value texts instead of the profile's;
 *   - the input handler (0x000BB350) runs with the selected row forced to
 *     its first row and the profile pointer on a scratch copy: whatever it
 *     does to that row's 3-way field (left = minus one, right or A = plus
 *     one) says which way to step our setting, and the game plays its own
 *     sounds. Our "Restore Default Settings" row runs as the game's row 6
 *     (its own confirm box); the box's callback 0x000BB220 restores ours.
 * Back leaves through the game's own path; Options' entry function
 * (0x000BE750) puts the screen back when it is entered again.
 *
 * Guest addresses are the USA XBE's (the only supported disc). The game's
 * font has capitals only, so texts are written in mixed case like its own.
 * PUNISHER_RECOMP_OPTIONS=0 leaves the menu untouched.
 */
#include "../ui/recomp_settings.h"

extern uint32_t xbox_HeapAlloc(uint32_t size, uint32_t alignment);

extern void sub_000BE750_gen(void);   /* Options: enter */
extern void sub_000BE5D0_gen(void);   /* Options: input */
extern void sub_000BB960_gen(void);   /* Game Settings: enter */
extern void sub_000BB350_gen(void);   /* Game Settings: input */
extern void sub_000BB260_gen(void);   /* Game Settings: value refresh (vtable 10) */
extern void sub_000BB220_gen(void);   /* Game Settings: restore defaults (confirm callback) */
extern void sub_00188FC0(void);       /* action pressed (pad, action, 0) */
extern void sub_00094BA0(void);       /* play sound (esi sound, edi -1; 0, 1.0f) */
extern void sub_000C3210(void);       /* open state (eax screen, edx state, esi 0; flag) */
extern void sub_000AEA80(void);       /* list widget (esi): select row (arg) */
extern void sub_000AE9F0(void);       /* list widget (eax): relayout */
extern void sub_000C2280(void);       /* the refresh's tail */

/* Guest addresses (USA default.xbe). */
#define RO_OPT_MODEL        0x00C167E0u   /* Options list model */
#define RO_OPT_SELECTED     0x00C16878u   /* Options list widget + 0x60: selected row */
#define RO_OPT_SCREEN       0x00C16898u
#define RO_GS_SCREEN        0x00C162D0u
#define RO_GS_TITLE         0x00C16354u   /* screen + 0x84: title string slot */
#define RO_GS_LABELS        0x00C1615Cu   /* label list model */
#define RO_GS_VALUES        0x00C16214u   /* value list model */
#define RO_GS_LABEL_LIST    0x00C16198u   /* label list widget */
#define RO_GS_VALUE_LIST    0x00C16250u   /* value list widget */
#define RO_GS_VALUE_WIDTH   0x00C16284u   /* value list widget + 0x34: width */
#define RO_OPT_HEIGHT       0x00C16850u   /* Options list widget + 0x38: height (clips rows) */
#define RO_OPT_ROW_HEIGHT   0x00C16874u   /* Options list widget + 0x5C */
#define RO_OPT_BG_HEIGHT    0x00393B98u   /* "op_menu_bg" widget + 0x38: height (reset from the layout each entry) */
#define RO_LIST_HEIGHT      0x38u         /* in a list widget: height (clips rows) ... */
#define RO_LIST_ROW_HEIGHT  0x5Cu         /* ... and the height of one row */
#define RO_VALUE_WIDTH      0x8Cu         /* room for "(1X RESTART)"; ends at the paper's edge */
#define RO_GS_SELECTED      0x00C161F8u   /* label list widget + 0x60 */
#define RO_GS_PROMPT_A      0x00C163F4u   /* "A ..." prompt slot in use */
#define RO_GS_PROMPT_TOGGLE 0x00C163ECu   /* holds the "Toggle" slot */
#define RO_GS_PROMPT_ACCEPT 0x00C163F0u   /* holds the "Accept" slot */
#define RO_GS_RESTORE_SLOT  0x00C163B4u   /* holds the "Restore Default Settings" slot */
#define RO_PROFILE_PTR      0x0038E3CCu
#define RO_GS_ROW0_ENABLED  0x0038D584u   /* label model +0x30 -> enabled bytes; row 0 (difficulty) is off in-game */
#define RO_SOUND_SELECT     0x00443F90u
#define RO_SOUND_BACK       0x00443F8Cu
#define RO_MODEL_COUNT      0x14u
#define RO_MODEL_ENABLED    0x30u         /* one byte per row; the game's has seven */
#define RO_MODEL_ITEMS      0x24u
#define RO_ACTION_SELECT    0x11u
#define RO_ACTION_BACK      0x12u
#define RO_STATE_GS         0x0Cu
#define RO_GS_RESTORE_ROW   6u

/* Rows of our two pages. A row is a setting, or an action. */
enum { RO_ROW_CHEATS = 100, RO_ROW_UNLOCK, RO_ROW_RESTORE };
#define RO_MAX_ROWS 8
typedef struct { int n, values; int row[RO_MAX_ROWS]; } RoPage;
static const RoPage ro_pages[2] = {
    {8, 6, {RECOMP_SET_UNCENSORED, RECOMP_SET_WIDESCREEN, RECOMP_SET_FULLSCREEN, RECOMP_SET_FRAME_RATE,
            RECOMP_SET_RENDER_SCALE, RECOMP_SET_SURROUND, RO_ROW_CHEATS, RO_ROW_RESTORE}},
    {5, 4, {RECOMP_SET_CHEAT_INVULNERABLE, RECOMP_SET_CHEAT_SLAUGHTER, RECOMP_SET_CHEAT_ENV_KILLS,
            RECOMP_SET_CHEAT_AMMO, RO_ROW_UNLOCK}},
};

/* One guest block: text buffers, their string slots (char*), and the item
 * arrays (char**) the list models point at. */
#define RO_TEXT 64u
enum { RO_T_TITLE, RO_T_ENTRY, RO_T_LABEL0, RO_T_VALUE0 = RO_T_LABEL0 + RO_MAX_ROWS,
       RO_T_COUNT = RO_T_VALUE0 + RO_MAX_ROWS };
static uint32_t ro_block, ro_text, ro_slots, ro_opt_items, ro_label_items, ro_value_items, ro_enabled_rows, ro_scratch;
static int ro_enabled = -1, ro_active, ro_page;
static uint32_t ro_saved_title, ro_saved_labels[2], ro_saved_values[2], ro_saved_width, ro_saved_height[2], ro_saved_enabled;
static int ro_saved;

static int ro_on(void)
{
    if (ro_enabled < 0) {
        const char *v = getenv("PUNISHER_RECOMP_OPTIONS");
        ro_enabled = !(v && *v == '0');
    }
    if (ro_enabled && !ro_block) {
        /* text, slots, 5 + 8 + 8 items, profile scratch (0x400) */
        uint32_t size = RO_T_COUNT * RO_TEXT + RO_T_COUNT * 4u + (5u + 2u * RO_MAX_ROWS) * 4u + RO_MAX_ROWS + 0x400u;
        ro_block = xbox_HeapAlloc(size, 16);
        if (!ro_block) {
            fprintf(stderr, "[RECOMP OPTIONS] no guest memory; menu entry disabled\n");
            ro_enabled = 0;
            return 0;
        }
        memset((void *)XBOX_PTR(ro_block), 0, size);
        ro_text = ro_block;
        ro_slots = ro_text + RO_T_COUNT * RO_TEXT;
        ro_opt_items = ro_slots + RO_T_COUNT * 4u;
        ro_label_items = ro_opt_items + 5u * 4u;
        ro_value_items = ro_label_items + RO_MAX_ROWS * 4u;
        ro_enabled_rows = ro_value_items + RO_MAX_ROWS * 4u;
        memset((void *)XBOX_PTR(ro_enabled_rows), 1, RO_MAX_ROWS);
        ro_scratch = (ro_enabled_rows + RO_MAX_ROWS + 15u) & ~15u;
        for (int i = 0; i < RO_T_COUNT; ++i)
            MEM32(ro_slots + i * 4u) = ro_text + i * RO_TEXT;
    }
    return ro_enabled;
}

static void ro_set_text(int t, const char *s)
{
    char *dst = (char *)XBOX_PTR(ro_text + (uint32_t)t * RO_TEXT);
    size_t n = strlen(s);
    if (n >= RO_TEXT) n = RO_TEXT - 1;
    memcpy(dst, s, n);
    dst[n] = 0;
}
static uint32_t ro_slot(int t) { return ro_slots + (uint32_t)t * 4u; }

/* Call a generated function as the guest would: arguments pushed right to
 * left below the caller's live stack, a dummy return address, every
 * register put back afterwards. Returns eax. */
typedef struct { uint32_t r[10]; } RoRegs;
static void ro_save(RoRegs *s)
{
    s->r[0] = g_eax; s->r[1] = g_ebx; s->r[2] = g_ecx; s->r[3] = g_edx; s->r[4] = g_esi;
    s->r[5] = g_edi; s->r[6] = g_esp; s->r[7] = g_ebp; s->r[8] = g_seh_ebp; s->r[9] = g_eflags;
}
static void ro_restore(const RoRegs *s)
{
    g_eax = s->r[0]; g_ebx = s->r[1]; g_ecx = s->r[2]; g_edx = s->r[3]; g_esi = s->r[4];
    g_edi = s->r[5]; g_esp = s->r[6]; g_ebp = s->r[7]; g_seh_ebp = s->r[8]; g_eflags = s->r[9];
}
static uint32_t ro_call(void (*fn)(void), int n, const uint32_t *args)
{
    RoRegs saved;
    uint32_t eax;
    ro_save(&saved);
    g_esp -= 64;
    for (int i = n - 1; i >= 0; --i) { g_esp -= 4; MEM32(g_esp) = args[i]; }
    g_esp -= 4; MEM32(g_esp) = 0;
    fn();
    eax = g_eax;
    ro_restore(&saved);
    return eax;
}
static int ro_pressed(uint32_t pad, uint32_t action)
{
    uint32_t a[3] = {pad, action, 0};
    return ro_call(sub_00188FC0, 3, a) != 0;
}
static void ro_sound(uint32_t which)
{
    RoRegs saved;
    uint32_t a[2] = {0, 0x3F800000u};
    ro_save(&saved);
    g_esi = MEM32(which);
    g_edi = 0xFFFFFFFFu;
    {
        uint32_t esi = g_esi, edi = g_edi;
        g_esp -= 64;
        for (int i = 1; i >= 0; --i) { g_esp -= 4; MEM32(g_esp) = a[i]; }
        g_esp -= 4; MEM32(g_esp) = 0;
        g_esi = esi; g_edi = edi;
        sub_00094BA0();
    }
    ro_restore(&saved);
}
static void ro_select_row(uint32_t list, uint32_t row)
{
    RoRegs saved;
    ro_save(&saved);
    g_esp -= 64;
    g_esp -= 4; MEM32(g_esp) = row;
    g_esp -= 4; MEM32(g_esp) = 0;
    g_esi = list;
    sub_000AEA80();
    ro_restore(&saved);
}

/* Fill our label and value texts for the current page and point the
 * screen's two list models at them. */
static void ro_values(void)
{
    const RoPage *p = &ro_pages[ro_page];
    for (int i = 0; i < p->values; ++i) {
        int id = p->row[i];
        char text[RO_TEXT];
        const char *v = recomp_setting_available(id) ? recomp_setting_value_text(id, recomp_setting_get(id))
                                                     : "N/A";
        if (recomp_setting_needs_restart(id))
            snprintf(text, sizeof text, "%s Restart", v);   /* drawn "(1X RESTART)" */
        else
            snprintf(text, sizeof text, "%s", v);
        ro_set_text(RO_T_VALUE0 + i, text);
    }
}
static void ro_labels(void)
{
    const RoPage *p = &ro_pages[ro_page];
    for (int i = 0; i < p->n; ++i) {
        int id = p->row[i];
        const char *label = id == RO_ROW_CHEATS ? "Cheats"
                          : id == RO_ROW_UNLOCK ? (recomp_settings_unlock_all_state() == 2 ? "All Missions Unlocked"
                                                                                           : "Unlock All Missions")
                          : id == RO_ROW_RESTORE ? NULL
                          : id == RECOMP_SET_CHEAT_ENV_KILLS ? "Unlimited Env Kills"   /* fits the column */
                          : recomp_setting_label(id);
        MEM32(ro_label_items + i * 4u) = label ? ro_slot(RO_T_LABEL0 + i) : MEM32(RO_GS_RESTORE_SLOT);
        if (label)
            ro_set_text(RO_T_LABEL0 + i, label);
    }
    for (int i = 0; i < p->values; ++i)
        MEM32(ro_value_items + i * 4u) = ro_slot(RO_T_VALUE0 + i);
    ro_values();
}
static void ro_show_page(int page, int relayout, uint32_t row)
{
    ro_page = page;
    ro_set_text(RO_T_TITLE, page ? "Cheats" : "Recomp Options");
    ro_labels();
    MEM32(RO_GS_TITLE) = ro_slot(RO_T_TITLE);
    MEM32(RO_GS_LABELS + RO_MODEL_COUNT) = (uint32_t)ro_pages[page].n;
    MEM32(RO_GS_LABELS + RO_MODEL_ITEMS) = ro_label_items;
    MEM32(RO_GS_VALUES + RO_MODEL_COUNT) = (uint32_t)ro_pages[page].values;
    MEM32(RO_GS_VALUES + RO_MODEL_ITEMS) = ro_value_items;
    if (relayout) {
        RoRegs saved;
        ro_select_row(RO_GS_LABEL_LIST, row);
        ro_select_row(RO_GS_VALUE_LIST, 0xFFFFFFFFu);
        /* As the screen's enter does: mark the list and give it the focus
         * (eax = list, ecx = its parent). */
        MEM8(RO_GS_LABEL_LIST + 0x22u) = 1;
        if (MEM32(RO_GS_LABEL_LIST + 0x28u)) {
            ro_save(&saved);
            g_esp -= 64; g_esp -= 4; MEM32(g_esp) = 0;
            g_eax = RO_GS_LABEL_LIST;
            g_ecx = MEM32(RO_GS_LABEL_LIST + 0x28u);
            sub_000AE9F0();
            ro_restore(&saved);
        }
    }
}

/* Put the Game Settings screen back as the game built it. */
static void ro_leave(void)
{
    if (!ro_saved)
        return;
    MEM32(RO_GS_TITLE) = ro_saved_title;
    MEM32(RO_GS_LABELS + RO_MODEL_COUNT) = ro_saved_labels[0];
    MEM32(RO_GS_LABELS + RO_MODEL_ITEMS) = ro_saved_labels[1];
    MEM32(RO_GS_VALUES + RO_MODEL_COUNT) = ro_saved_values[0];
    MEM32(RO_GS_VALUES + RO_MODEL_ITEMS) = ro_saved_values[1];
    MEM32(RO_GS_VALUE_WIDTH) = ro_saved_width;
    MEM32(RO_GS_LABELS + RO_MODEL_ENABLED) = ro_saved_enabled;
    MEM32(RO_GS_LABEL_LIST + RO_LIST_HEIGHT) = ro_saved_height[0];
    MEM32(RO_GS_VALUE_LIST + RO_LIST_HEIGHT) = ro_saved_height[1];
    ro_saved = 0;
    if (ro_active)
        fprintf(stderr, "[RECOMP OPTIONS] closed\n");
    ro_active = 0;
}

/* Options: enter. Adds the fifth entry and puts Game Settings back. */
void sub_000BE750(void)
{
    if (!ro_on()) {
        sub_000BE750_gen();
        return;
    }
    ro_leave();
    /* Before the game's own enter, which sizes the in-game panel from it. */
    if (MEM32(RO_OPT_MODEL + RO_MODEL_COUNT) == 4u) {
        uint32_t items = MEM32(RO_OPT_MODEL + RO_MODEL_ITEMS);
        if (items != ro_opt_items) {
            for (uint32_t i = 0; i < 4u; ++i)
                MEM32(ro_opt_items + i * 4u) = MEM32(items + i * 4u);
            ro_set_text(RO_T_ENTRY, "Recomp Options");
            MEM32(ro_opt_items + 16u) = ro_slot(RO_T_ENTRY);
            MEM32(RO_OPT_MODEL + RO_MODEL_ITEMS) = ro_opt_items;
        }
        MEM32(RO_OPT_MODEL + RO_MODEL_COUNT) = 5u;
    }
    sub_000BE750_gen();
    /* The list clips to its height, laid out for four rows. */
    if (MEM32(RO_OPT_MODEL + RO_MODEL_COUNT) == 5u && MEM32(RO_OPT_ROW_HEIGHT) - 1u < 64u
            && MEM32(RO_OPT_HEIGHT) < 5u * MEM32(RO_OPT_ROW_HEIGHT))
        MEM32(RO_OPT_HEIGHT) = 5u * MEM32(RO_OPT_ROW_HEIGHT);
    /* The in-game paper behind the list ("op_menu_bg"): the enter above grows
     * it by one row from its layout value, as it does the list; one row more. */
    if (MEM32(RO_OPT_MODEL + RO_MODEL_COUNT) == 5u && MEM32(RO_OPT_ROW_HEIGHT) - 1u < 64u)
        MEM32(RO_OPT_BG_HEIGHT) += MEM32(RO_OPT_ROW_HEIGHT);
}

/* Options: input (pad, screen). The game's switch knows four entries; A on
 * the fifth opens Game Settings as Recomp Options. */
void sub_000BE5D0(void)
{
    uint32_t pad = MEM32(g_esp + 4), screen = MEM32(g_esp + 8);
    if (ro_on() && screen == RO_OPT_SCREEN && !MEM32(0x00C1693Cu) && MEM32(RO_OPT_SELECTED) == 4u
            && ro_pressed(pad, RO_ACTION_SELECT)) {
        RoRegs saved;
        ro_sound(RO_SOUND_SELECT);
        ro_active = 1;
        ro_page = 0;
        fprintf(stderr, "[RECOMP OPTIONS] opened\n");
        ro_save(&saved);
        g_esp -= 64;
        g_esp -= 4; MEM32(g_esp) = MEM8(0x00C1B1D4u) & 1u;   /* in-game flag, as the game passes it */
        g_esp -= 4; MEM32(g_esp) = 0;
        g_eax = RO_OPT_SCREEN; g_edx = RO_STATE_GS; g_esi = 0;
        sub_000C3210();
        ro_restore(&saved);
        g_esp += 4;                     /* ret */
        return;
    }
    sub_000BE5D0_gen();
}

/* Game Settings: enter. */
void sub_000BB960(void)
{
    sub_000BB960_gen();
    if (!ro_active) {
        ro_leave();
        return;
    }
    if (!ro_saved) {
        ro_saved_title = MEM32(RO_GS_TITLE);
        ro_saved_labels[0] = MEM32(RO_GS_LABELS + RO_MODEL_COUNT);
        ro_saved_labels[1] = MEM32(RO_GS_LABELS + RO_MODEL_ITEMS);
        ro_saved_values[0] = MEM32(RO_GS_VALUES + RO_MODEL_COUNT);
        ro_saved_values[1] = MEM32(RO_GS_VALUES + RO_MODEL_ITEMS);
        ro_saved_width = MEM32(RO_GS_VALUE_WIDTH);
        ro_saved_enabled = MEM32(RO_GS_LABELS + RO_MODEL_ENABLED);
        ro_saved_height[0] = MEM32(RO_GS_LABEL_LIST + RO_LIST_HEIGHT);
        ro_saved_height[1] = MEM32(RO_GS_VALUE_LIST + RO_LIST_HEIGHT);
        ro_saved = 1;
    }
    MEM8(RO_GS_ROW0_ENABLED) = 1;      /* our first row is no difficulty; the screen's enter sets it again */
    MEM32(RO_GS_LABELS + RO_MODEL_ENABLED) = ro_enabled_rows;
    if (MEM32(RO_GS_VALUE_WIDTH) < RO_VALUE_WIDTH)
        MEM32(RO_GS_VALUE_WIDTH) = RO_VALUE_WIDTH;
    for (int i = 0; i < 2; ++i) {      /* room for one row more than the game's seven */
        uint32_t list = i ? RO_GS_VALUE_LIST : RO_GS_LABEL_LIST, row = MEM32(list + RO_LIST_ROW_HEIGHT);
        if (row - 1u < 64u && MEM32(list + RO_LIST_HEIGHT) < RO_MAX_ROWS * row)
            MEM32(list + RO_LIST_HEIGHT) = RO_MAX_ROWS * row;
    }
    ro_show_page(0, 1, 0);             /* select row 0: in-game the list skipped it while it was off */
}

/* Game Settings: value refresh, every frame (ecx = screen). */
void sub_000BB260(void)
{
    if (!ro_active) {
        sub_000BB260_gen();
        return;
    }
    {
        const RoPage *p = &ro_pages[ro_page];
        uint32_t row = MEM32(RO_GS_SELECTED);
        int action = row >= (uint32_t)p->values;
        ro_labels();
        MEM32(RO_GS_PROMPT_A) = MEM32(action ? RO_GS_PROMPT_ACCEPT : RO_GS_PROMPT_TOGGLE);
    }
    sub_000C2280();                     /* the original's tail call */
}

/* Game Settings: the confirm box's "yes" for Restore Default Settings. */
void sub_000BB220(void)
{
    if (!ro_active) {
        sub_000BB220_gen();
        return;
    }
    recomp_settings_restore_defaults("Recomp Options");
    g_esp += 4;                         /* ret */
}

/* Game Settings: input (pad, screen). */
void sub_000BB350(void)
{
    uint32_t pad, row, profile, saved_row;
    const RoPage *p;
    int id;
    if (!ro_active || MEM32(g_esp + 8) != RO_GS_SCREEN || MEM8(0x00BA7789u) || MEM8(0x0044947Du)
            || MEM32(0x00C16374u)) {
        sub_000BB350_gen();
        return;
    }
    pad = MEM32(g_esp + 4);
    p = &ro_pages[ro_page];
    row = MEM32(RO_GS_SELECTED);
    if (row >= (uint32_t)p->n) row = 0;
    id = p->row[row];
    if (ro_pressed(pad, RO_ACTION_BACK)) {
        if (ro_page) {                  /* Cheats -> Recomp Options */
            ro_sound(RO_SOUND_BACK);
            ro_show_page(0, 1, 6);      /* back on the Cheats row */
            g_esp += 4;
            return;
        }
        sub_000BB350_gen();             /* the game's own way back to Options */
        return;
    }
    if (id == RO_ROW_RESTORE) {         /* run as the game's row 6: its confirm box */
        MEM32(RO_GS_SELECTED) = RO_GS_RESTORE_ROW;
        sub_000BB350_gen();
        MEM32(RO_GS_SELECTED) = row;
        return;
    }
    if (id == RO_ROW_CHEATS || id == RO_ROW_UNLOCK) {
        if (ro_pressed(pad, RO_ACTION_SELECT)) {
            ro_sound(RO_SOUND_SELECT);
            if (id == RO_ROW_CHEATS)
                ro_show_page(1, 1, 0);
            else
                recomp_settings_unlock_all("Recomp Options");
        }
        g_esp += 4;
        return;
    }
    /* A setting row: let the game's handler work on row 0's three-way field
     * of a scratch profile copy, then read which way it went. */
    profile = MEM32(RO_PROFILE_PTR);
    if (!profile) { g_esp += 4; return; }
    memcpy((void *)XBOX_PTR(ro_scratch), (const void *)XBOX_PTR(profile), 0x400u);
    MEM32(ro_scratch + 0x260u) = 1u;
    saved_row = MEM32(RO_GS_SELECTED);
    MEM32(RO_GS_SELECTED) = 0;
    MEM32(RO_PROFILE_PTR) = ro_scratch;
    sub_000BB350_gen();
    MEM32(RO_PROFILE_PTR) = profile;
    MEM32(RO_GS_SELECTED) = saved_row;
    {
        uint32_t v = MEM32(ro_scratch + 0x260u);
        if (v != 1u && recomp_setting_available(id)) {
            recomp_setting_step(id, v == 0u ? -1 : 1, "Recomp Options");
            ro_values();
        }
    }
}
