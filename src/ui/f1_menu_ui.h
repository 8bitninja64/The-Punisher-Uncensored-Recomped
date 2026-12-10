/*
 * Shared, platform-free part of the in-game F1 menu (Dear ImGui).
 *
 * Windows (src/ui/f1_menu.cpp: Win32 + D3D11) and Linux (SDL2 + OpenGL3,
 * platform/linux) each supply only the backend glue and the callbacks below,
 * so the menu players see is identical on both. Call everything from the
 * presenter's window thread, inside an ImGui frame where noted.
 *
 * Layout and controller handling follow the Tenchu Z recomp's menu: sections
 * on the left, options on the right; D-pad/left stick move, A selects,
 * B goes back to the section list, LB/RB switch sections, Back+Start (or
 * Guide) opens and closes it.
 */
#pragma once
#include <stdint.h>

struct F1MenuPlatform {
    const char *name;                  // "Windows (D3D11)" / "Linux (SDL2 + OpenGL)"
    void (*toggle_fullscreen)(void);   // same action as F11
    void (*controllers)(void);         // ImGui widgets listing connected pads
    void (*quit)(void);                // ends the game process (after the menu's confirmation)
    bool render_scale;                 // the renderer supports PUNISHER_RENDER_SCALE (Graphics page)
    bool (*is_fullscreen)(void);       // the window's state (NULL: unknown)
};

// XInput button bits used for the pad (the left stick folds into the D-pad).
enum : uint16_t {
    F1_PAD_UP = 0x0001, F1_PAD_DOWN = 0x0002, F1_PAD_LEFT = 0x0004, F1_PAD_RIGHT = 0x0008,
    F1_PAD_START = 0x0010, F1_PAD_BACK = 0x0020, F1_PAD_LB = 0x0100, F1_PAD_RB = 0x0200,
    F1_PAD_GUIDE = 0x0400, F1_PAD_A = 0x1000, F1_PAD_B = 0x2000,
};

// After ImGui::CreateContext(): fonts, style, io settings, and the toggle's
// starting value read from the game.
void f1_menu_ui_setup(void);
// Once per presented frame, before deciding whether to draw.
void f1_menu_ui_tick(uint64_t now_ms);
// Once per presented frame on the window thread, after f1_menu_ui_tick: carries
// out a fullscreen change asked for elsewhere (Options > Recomp Options) and
// reports the window's state to the shared settings (src/ui/recomp_settings.h).
void f1_menu_ui_service(const F1MenuPlatform &platform);
// Once per presented frame, before ImGui::NewFrame(): every pad's physical
// buttons OR'ed together (the left stick folded into the D-pad). Opens/closes
// on Back+Start or Guide and, while open, feeds navigation keys to ImGui.
// PUNISHER_MENU_PAD_LIVE=<file> adds scripted presses (test hook).
void f1_menu_ui_pad(uint16_t held, uint64_t now_ms);
// Whether an ImGui frame is needed this present (menu open or start hint).
bool f1_menu_ui_wants_frame(uint64_t now_ms);
// Inside an ImGui frame: the menu (when open) or the start hint.
void f1_menu_ui_draw(uint32_t width, uint32_t height, const F1MenuPlatform &platform);

bool f1_menu_ui_is_open(void);
void f1_menu_ui_toggle_open(void);
void f1_menu_ui_close(void);
// The single Uncensored switch (also bound to U while the menu is open).
void f1_menu_ui_toggle_uncensored(void);
/* Next aspect ratio (4:3, 16:9, 21:9, 32:9): projection and display together. */
void f1_menu_ui_toggle_widescreen(void);
bool f1_menu_ui_uncensored(void);
