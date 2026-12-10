/*
 * In-game F1 menu: Linux glue (SDL2 events, SDL_Renderer present path; the
 * D3D11 window presenter's path is f1_menu_gpu.cpp).
 *
 * The menu itself is src/ui/f1_menu_ui.cpp, shared with Windows
 * (src/ui/f1_menu.cpp); see docs/F1_MENU.md. Drawn with Dear ImGui
 * (external/imgui, pinned; MIT) through the framework's optional SDL overlay
 * hooks (patches/xboxrecomp/...-fb-sdl-overlay-hooks.patch), all on the
 * presenter's window thread.
 *
 * Same semantics as Windows: F1 or a controller's Back+Start (or Guide) opens
 * and closes it; U (while open) flips Uncensored; the game sees the pads at rest
 * while the menu uses them (src/runtime/pad_menu_filter.h). While it is open,
 * key presses, text and the mouse go to the menu only; key releases still reach the game so nothing stays held.
 * F11 and Alt+Enter toggle fullscreen, as the Windows presenter does.
 */
#include <SDL.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_sdlrenderer2.h"
#include "f1_menu_ui.h"
#include "f1_menu_linux.h"
extern "C" {
#include "pad_raw_sdl.h"
}

extern "C" {
extern void (*g_fb_sdl_overlay_init)(SDL_Window *window, SDL_Renderer *renderer);
extern int  (*g_fb_sdl_overlay_event)(const SDL_Event *event);
extern int  (*g_fb_sdl_overlay_draw)(SDL_Renderer *renderer, uint32_t width, uint32_t height);
/* Framework input filter hook (patch input-filter-hook). */
extern void (*g_xbox_input_filter)(DWORD port, XBOX_INPUT_STATE *state);
}

namespace {

SDL_Window *s_window;
SDL_Renderer *s_renderer;
bool s_ready;

void toggle_fullscreen()
{
    if (!s_window)
        return;
    bool full = (SDL_GetWindowFlags(s_window) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
    SDL_SetWindowFullscreen(s_window, full ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

void controllers()
{
    int n = 0;
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            const char *name = SDL_GameControllerNameForIndex(i);
            ImGui::BulletText("SDL controller %d: %s", i + 1, name ? name : "(unnamed)");
            ++n;
        }
    }
    if (!n)
        ImGui::TextDisabled("No SDL game controller connected.");
}

void quit()
{
    SDL_Event ev{};
    ev.type = SDL_QUIT;
    SDL_PushEvent(&ev);                         // the presenter ends the session, as closing the window does
}

// render_scale: only the D3D11 window presenter has it (f1_linux_gpu_ready).
bool is_fullscreen()
{
    return s_window && (SDL_GetWindowFlags(s_window) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
}

F1MenuPlatform s_platform = {"Linux (SDL2 + SDL_Renderer)", toggle_fullscreen, controllers, quit, false,
                             is_fullscreen};
std::recursive_mutex s_imgui_mutex;

// What the game sees of a pad while the menu uses it: the same rule as Windows
// (src/runtime/pad_menu_filter.h), applied by the framework's input reader.
PadMenuFilter s_filter;

void filter_pad(DWORD port, XBOX_INPUT_STATE *state) { punisher_pad_filter_xbox(&s_filter, port, state); }

void on_init(SDL_Window *window, SDL_Renderer *renderer)
{
    s_window = window;
    s_renderer = renderer;
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    f1_menu_ui_setup();
    ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer2_Init(renderer);
    s_ready = true;
}

void pad_tick(uint64_t now)
{
    f1_menu_ui_pad(punisher_pad_raw_sdl_buttons(), now);
    static bool owned;
    if (owned != f1_menu_ui_is_open()) {
        owned = f1_menu_ui_is_open();
        pad_menu_filter_set_owned(&s_filter, owned);
    }
}

int on_draw(SDL_Renderer *renderer, uint32_t w, uint32_t h)
{
    uint64_t now = SDL_GetTicks64();
    std::lock_guard<std::recursive_mutex> lock(s_imgui_mutex);
    f1_menu_ui_tick(now);
    if (!s_ready)
        return 0;
    f1_menu_ui_service(s_platform);
    pad_tick(now);
    if (!f1_menu_ui_wants_frame(now))
        return 0;
    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    f1_menu_ui_draw(w, h, s_platform);
    ImGui::Render();
    ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);
    return 1;  // keep redrawing while the menu or its hint is up
}

bool is_fullscreen_key(const SDL_KeyboardEvent &k)
{
    return k.keysym.sym == SDLK_F11 || (k.keysym.sym == SDLK_RETURN && (k.keysym.mod & KMOD_ALT));
}

int on_event(const SDL_Event *ev)
{
    std::lock_guard<std::recursive_mutex> lock(s_imgui_mutex);
    if (ev->type == SDL_KEYDOWN || ev->type == SDL_KEYUP) {
        const SDL_KeyboardEvent &k = ev->key;
        if (k.keysym.sym == SDLK_F1) {
            if (ev->type == SDL_KEYDOWN && !k.repeat)
                f1_menu_ui_toggle_open();
            return 1;
        }
        if (is_fullscreen_key(k)) {
            if (ev->type == SDL_KEYDOWN && !k.repeat)
                toggle_fullscreen();
            return 1;                           // the game never saw these on Windows either
        }
    }
    if (!f1_menu_ui_is_open() || !s_ready)
        return 0;
    if (ev->type == SDL_KEYDOWN && ev->key.keysym.sym == SDLK_u && !ev->key.repeat) {
        f1_menu_ui_toggle_uncensored();         // same as clicking the checkbox
        return 1;
    }
    if (ev->type == SDL_KEYDOWN && ev->key.keysym.sym == SDLK_w && !ev->key.repeat) {
        f1_menu_ui_toggle_widescreen();
        return 1;
    }
    ImGui_ImplSDL2_ProcessEvent(ev);
    switch (ev->type) {
    case SDL_KEYDOWN:
    case SDL_TEXTINPUT:
    case SDL_TEXTEDITING:
    case SDL_MOUSEMOTION:
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
    case SDL_MOUSEWHEEL:
        return 1;
    default:
        return 0;                               // key releases, window events etc. reach the game
    }
}

} // namespace

std::recursive_mutex &f1_linux_mutex() { return s_imgui_mutex; }
F1MenuPlatform &f1_linux_platform() { return s_platform; }
void f1_linux_pad_tick(uint64_t now_ms) { pad_tick(now_ms); }
void f1_linux_gpu_ready(SDL_Window *window)
{
    s_window = window;
    s_platform.name = "Linux (SDL2 + D3D11 on DXVK)";
    s_platform.render_scale = true;
    s_ready = true;
}

extern "C" void punisher_f1_menu_install(void)
{
    const char *off = getenv("PUNISHER_F1_MENU");
    if (off && off[0] == '0')
        return;
    g_fb_sdl_overlay_init = on_init;
    g_fb_sdl_overlay_event = on_event;
    g_fb_sdl_overlay_draw = on_draw;
    g_xbox_input_filter = filter_pad;
#ifdef PUNISHER_HAVE_D3D11
    f1_menu_gpu_install();                      // the D3D11 window presenter's overlay
#endif
}
