/*
 * In-game F1 menu: Windows glue (Win32 messages + D3D11 present path).
 *
 * The menu itself lives in f1_menu_ui.cpp and is shared with Linux; see
 * docs/F1_MENU.md. Drawn with Dear ImGui (external/imgui, pinned in
 * dependencies.json, MIT; third_party/imgui-LICENSE) through the framework's
 * optional overlay hooks (patches/xboxrecomp/...-fb-overlay-hooks.patch), all
 * on the presenter's window thread.
 *
 * F1 or a controller's Back+Start (or Guide) opens and closes it; U (while
 * open) flips Uncensored. While it is open, key presses, characters, the mouse
 * and the controllers go to the menu only; key releases still reach the game
 * so nothing stays held, and each pad stays at rest for the game after closing
 * until its buttons are released (controller_sdl.c). The GDI present path
 * (RECOMP_D3D_PRESENT=0) has no menu.
 */
#include <windows.h>
#include <xinput.h>
#include <d3d11.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"
#include "f1_menu_ui.h"

extern "C" {
/* src/runtime/controller_sdl.c (linked through xbox_input): physical pads,
 * and whether the menu owns them (the game then sees them at rest). */
DWORD WINAPI punisher_controller_raw_state(DWORD port, XINPUT_STATE *state);
void punisher_controller_set_menu_owned(int owned);
}

extern "C" {
extern void (*g_fb_overlay_init)(HWND hwnd, void *device, void *context);
extern void (*g_fb_overlay_draw)(void *render_target, uint32_t width, uint32_t height);
extern int  (*g_fb_overlay_wndproc)(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace {

HWND s_hwnd;
ID3D11DeviceContext *s_ctx;
bool s_ready;

void toggle_fullscreen() { PostMessage(s_hwnd, WM_KEYDOWN, VK_F11, 0); }

void controllers()
{
    int n = 0;
    for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
        XINPUT_STATE xs;
        if (punisher_controller_raw_state(i, &xs) == ERROR_SUCCESS) {
            ImGui::BulletText("Controller %lu connected", i + 1);
            ++n;
        }
    }
    if (!n)
        ImGui::TextDisabled("No controller connected.");
}

void quit() { PostMessage(s_hwnd, WM_CLOSE, 0, 0); }

// The presenter's fullscreen is a borderless popup over the monitor (fb_present.c).
bool is_fullscreen() { return s_hwnd && (GetWindowLongPtrA(s_hwnd, GWL_STYLE) & WS_POPUP) != 0; }

const F1MenuPlatform kPlatform = {"Windows (D3D11)", toggle_fullscreen, controllers, quit, true, is_fullscreen};

// Every pad's physical buttons; the left stick counts as the D-pad.
uint16_t pad_buttons()
{
    uint16_t held = 0;
    for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
        XINPUT_STATE xs;
        if (punisher_controller_raw_state(i, &xs) != ERROR_SUCCESS)
            continue;
        const XINPUT_GAMEPAD &g = xs.Gamepad;
        held |= g.wButtons;
        if (g.sThumbLY > 16000) held |= F1_PAD_UP;
        if (g.sThumbLY < -16000) held |= F1_PAD_DOWN;
        if (g.sThumbLX < -16000) held |= F1_PAD_LEFT;
        if (g.sThumbLX > 16000) held |= F1_PAD_RIGHT;
    }
    return held;
}

void on_init(HWND hwnd, void *device, void *context)
{
    s_hwnd = hwnd;
    s_ctx = static_cast<ID3D11DeviceContext *>(context);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    f1_menu_ui_setup();
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(static_cast<ID3D11Device *>(device), s_ctx);
    s_ready = true;
}

void on_draw(void *render_target, uint32_t w, uint32_t h)
{
    uint64_t now = GetTickCount64();
    f1_menu_ui_tick(now);
    if (!s_ready)
        return;
    f1_menu_ui_service(kPlatform);
    f1_menu_ui_pad(pad_buttons(), now);
    static bool owned;
    if (owned != f1_menu_ui_is_open()) {
        owned = f1_menu_ui_is_open();
        punisher_controller_set_menu_owned(owned);
    }
    if (!f1_menu_ui_wants_frame(now))
        return;
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    f1_menu_ui_draw(w, h, kPlatform);
    ImGui::Render();
    ID3D11RenderTargetView *rtv = static_cast<ID3D11RenderTargetView *>(render_target);
    s_ctx->OMSetRenderTargets(1, &rtv, nullptr);
    D3D11_VIEWPORT vp = {0.0f, 0.0f, (float)w, (float)h, 0.0f, 1.0f};
    s_ctx->RSSetViewports(1, &vp);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

int on_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_KEYDOWN && wp == VK_F1) {
        if (!(lp & (1 << 30)))
            f1_menu_ui_toggle_open();
        return 1;
    }
    if (msg == WM_KEYUP && wp == VK_F1)
        return 1;
    if (!f1_menu_ui_is_open() || !s_ready)
        return 0;
    if (msg == WM_KEYDOWN && wp == 'U' && !(lp & (1 << 30))) {
        f1_menu_ui_toggle_uncensored();         // same as clicking the checkbox
        return 1;
    }
    if (msg == WM_KEYDOWN && wp == 'W' && !(lp & (1 << 30))) {
        f1_menu_ui_toggle_widescreen();
        return 1;
    }
    ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp);
    switch (msg) {
    case WM_KEYDOWN:
        return wp == VK_F11 ? 0 : 1;            // fullscreen still works
    case WM_SYSKEYDOWN:
    case WM_CHAR:
    case WM_SYSCHAR:
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN: case WM_RBUTTONUP:
    case WM_MBUTTONDOWN: case WM_MBUTTONUP:
    case WM_MOUSEWHEEL:
        return 1;
    default:
        return 0;                               // key releases etc. reach the game
    }
}

} // namespace

extern "C" void punisher_f1_menu_install(void)
{
    const char *off = getenv("PUNISHER_F1_MENU");
    if (off && off[0] == '0')
        return;
    g_fb_overlay_init = on_init;
    g_fb_overlay_draw = on_draw;
    g_fb_overlay_wndproc = on_wndproc;
}
