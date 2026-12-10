/*
 * In-game F1 menu, Linux D3D11 window presenter path: the Windows renderer on
 * DXVK-native presents to the SDL window itself
 * (src/renderer/window_present_linux.inc) and draws the menu over the frame
 * through punisher_gpu_overlay_init/draw, on its submit thread. The same shared
 * menu (src/ui/f1_menu_ui.cpp) as every other path, drawn with Dear ImGui's
 * DX11 renderer backend, as on Windows, and its SDL2 platform backend for the
 * window. Events arrive on the window thread (f1_menu_sdl.cpp on_event); both
 * sides hold f1_linux_mutex().
 *
 * Compiled with DXVK's headers (platform/linux/CMakeLists.txt).
 */
#include <d3d11.h>
#include <SDL.h>
#include <stdint.h>

#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_dx11.h"
#include "f1_menu_ui.h"
#include "f1_menu_linux.h"

extern "C" void (*punisher_gpu_overlay_init)(void *window, void *device, void *context);
extern "C" int (*punisher_gpu_overlay_draw)(void *render_target, uint32_t width, uint32_t height);

namespace {

ID3D11DeviceContext *s_context;
bool s_ready;

void gpu_init(void *window, void *device, void *context)
{
    std::lock_guard<std::recursive_mutex> lock(f1_linux_mutex());
    if (s_ready)
        return;
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    f1_menu_ui_setup();
    ImGui_ImplSDL2_InitForD3D(static_cast<SDL_Window *>(window));
    ImGui_ImplDX11_Init(static_cast<ID3D11Device *>(device), static_cast<ID3D11DeviceContext *>(context));
    s_context = static_cast<ID3D11DeviceContext *>(context);
    f1_linux_gpu_ready(static_cast<SDL_Window *>(window));
    s_ready = true;
}

int gpu_draw(void *render_target, uint32_t w, uint32_t h)
{
    const uint64_t now = SDL_GetTicks64();
    std::lock_guard<std::recursive_mutex> lock(f1_linux_mutex());
    f1_menu_ui_tick(now);
    if (!s_ready)
        return 0;
    f1_menu_ui_service(f1_linux_platform());
    f1_linux_pad_tick(now);
    if (!f1_menu_ui_wants_frame(now))
        return 0;
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    f1_menu_ui_draw(w, h, f1_linux_platform());
    ImGui::Render();
    ID3D11RenderTargetView *rtv = static_cast<ID3D11RenderTargetView *>(render_target);
    s_context->OMSetRenderTargets(1, &rtv, nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    return 1;  // keep presenting while the menu or its hint is up
}

} // namespace

void f1_menu_gpu_install(void)
{
    punisher_gpu_overlay_init = gpu_init;
    punisher_gpu_overlay_draw = gpu_draw;
}
