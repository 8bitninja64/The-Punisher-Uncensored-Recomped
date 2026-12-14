/* Shared F1 menu contents; see f1_menu_ui.h. No platform headers here. */
#include "f1_menu_ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "imgui.h"
#include "imgui_internal.h"  // NavDisableHighlight (SetNavCursorVisible in later ImGui)

extern "C" {
#include "../patches/uncensored/env_kill_color.h"
#include "../patches/uncensored/asset_overlay.h"
#include "../patches/cheats/cheats.h"
#include "../patches/widescreen/widescreen.h"
#include "../patches/frame_cap.h"
#include "recomp_settings.h"
}

namespace {

volatile int s_open;
uint64_t s_start_ms;
uint64_t s_fps_t0, s_last_ms;
unsigned s_fps_frames;
float s_fps;
float s_frame_ms[120];
int s_frame_pos;

// Punisher colours: near-black panels, blood red accents, bone-white highlight.
const ImVec4 kRed(0.78f, 0.07f, 0.07f, 1.0f);
const ImVec4 kSteel(0.32f, 0.34f, 0.40f, 1.0f);
const ImVec4 kBone(0.93f, 0.90f, 0.82f, 1.0f);
ImFont *s_font_body, *s_font_title;
constexpr float kFontPx = 40.0f;  // rasterized large, scaled down to the window (stays sharp)

enum Section { kGame, kDisplay, kGraphics, kCheats, kPerformance, kControls, kAbout, kSectionCount };
const char *const kSectionNames[kSectionCount] = {"Game", "Display", "Graphics", "Cheats",
                                                  "Performance", "Controls", "About"};
int s_section;
// Two panes: choosing a section moves the highlight into its options; B
// (Backspace) moves it back to the list.
enum class Focus { None, Sections, Content };
Focus s_focus_to = Focus::Sections;

uint16_t s_pad_held, s_pad_pressed, s_pad_fed;
bool s_combo_latched;   // the combo that opened/closed the menu is still held
bool s_quit_popup;

// Every setting's value lives in recomp_settings.c (shared with Options >
// Recomp Options inside the game); this menu only shows and changes it.
const char *const kWho = "F1 menu";

void set_open(bool open)
{
    if ((s_open != 0) == open)
        return;
    s_open = open ? 1 : 0;
    s_focus_to = Focus::Sections;
    if (ImGui::GetCurrentContext()) {
        ImGui::GetIO().ClearInputKeys();
        s_pad_fed = 0;
        if (open)
            ImGui::GetCurrentContext()->NavDisableHighlight = false;
    }
    fprintf(stderr, "[F1 MENU] %s\n", open ? "opened" : "closed");
    fflush(stderr);
}

void load_fonts()
{
    ImGuiIO &io = ImGui::GetIO();
    auto load = [&](const char *const *paths, float px) -> ImFont * {
        for (; *paths; ++paths) {
            FILE *f = fopen(*paths, "rb");
            if (!f)
                continue;
            fclose(f);
            if (ImFont *font = io.Fonts->AddFontFromFileTTF(*paths, px))
                return font;
        }
        return nullptr;
    };
#ifdef _WIN32
    static const char *const body[] = {"C:/Windows/Fonts/segoeui.ttf", nullptr};
    static const char *const title[] = {"C:/Windows/Fonts/seguibl.ttf", "C:/Windows/Fonts/segoeuib.ttf", nullptr};
#else
    static const char *const body[] = {"/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/noto/NotoSans-Regular.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf", "/usr/share/fonts/dejavu/DejaVuSans.ttf", nullptr};
    static const char *const title[] = {"/usr/share/fonts/truetype/noto/NotoSans-Bold.ttf",
        "/usr/share/fonts/noto/NotoSans-Bold.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf", "/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf", nullptr};
#endif
    s_font_body = load(body, kFontPx);
    if (!s_font_body)
        s_font_body = io.Fonts->AddFontDefault();
    s_font_title = load(title, kFontPx * 1.4f);
    if (!s_font_title)
        s_font_title = s_font_body;
    io.FontDefault = s_font_body;
}

void apply_style()
{
    ImGuiStyle &s = ImGui::GetStyle();
    s.WindowRounding = 10;
    s.ChildRounding = 8;
    s.FrameRounding = 6;
    s.GrabRounding = 6;
    s.PopupRounding = 6;
    s.WindowBorderSize = 0;
    s.FrameBorderSize = 0;
    s.WindowPadding = ImVec2(18, 16);
    s.FramePadding = ImVec2(10, 6);
    s.ItemSpacing = ImVec2(10, 9);
    s.ScrollbarSize = 14;
    ImVec4 *c = s.Colors;
    c[ImGuiCol_WindowBg] = ImVec4(0.05f, 0.05f, 0.06f, 0.96f);
    c[ImGuiCol_ChildBg] = ImVec4(0.10f, 0.10f, 0.11f, 1.0f);
    c[ImGuiCol_PopupBg] = ImVec4(0.09f, 0.09f, 0.10f, 0.98f);
    c[ImGuiCol_Text] = ImVec4(0.95f, 0.94f, 0.92f, 1.0f);
    c[ImGuiCol_TextDisabled] = ImVec4(0.58f, 0.58f, 0.62f, 1.0f);
    c[ImGuiCol_FrameBg] = ImVec4(0.17f, 0.17f, 0.19f, 1.0f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.24f, 0.24f, 0.27f, 1.0f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.30f, 0.30f, 0.34f, 1.0f);
    c[ImGuiCol_CheckMark] = kRed;
    c[ImGuiCol_SliderGrab] = kRed;
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.95f, 0.15f, 0.15f, 1.0f);
    c[ImGuiCol_Button] = ImVec4(0.20f, 0.20f, 0.23f, 1.0f);
    c[ImGuiCol_ButtonHovered] = kSteel;
    c[ImGuiCol_ButtonActive] = kRed;
    c[ImGuiCol_Header] = ImVec4(0.22f, 0.22f, 0.26f, 1.0f);
    c[ImGuiCol_HeaderHovered] = kSteel;
    c[ImGuiCol_HeaderActive] = kRed;
    c[ImGuiCol_Separator] = ImVec4(0.30f, 0.30f, 0.34f, 1.0f);
    c[ImGuiCol_NavHighlight] = kBone;
    c[ImGuiCol_PlotLines] = kRed;
}

// Entering a section's options focuses its first control (call right before it).
void focus_first_option()
{
    if (s_focus_to != Focus::Content)
        return;
    ImGui::SetKeyboardFocusHere();
    s_focus_to = Focus::None;
}

// Test hook: PUNISHER_MENU_PAD_LIVE=<file>; each appended line "<hex buttons> <ms>"
// holds those buttons for that long, then releases them for 150 ms (the game's
// own scripted pad, RECOMP_PAD_LIVE, enters below the controller layer and is
// not seen by the menu). Shared, so both platforms run the same test.
uint16_t scripted_buttons(uint64_t now)
{
    static const char *path = getenv("PUNISHER_MENU_PAD_LIVE");
    static long offset;
    static unsigned queue_mask[64], queue_ms[64], head, tail;
    static unsigned active;
    static uint64_t until, gap_until;
    if (!path || !*path)
        return 0;
    if (FILE *f = fopen(path, "r")) {
        fseek(f, offset, SEEK_SET);
        char line[64];
        while (fgets(line, sizeof line, f) && strchr(line, '\n')) {
            unsigned mask = 0, ms = 0;
            if (sscanf(line, "%x %u", &mask, &ms) == 2 && tail - head < 64) {
                queue_mask[tail % 64] = mask;
                queue_ms[tail % 64] = ms;
                ++tail;
            }
            offset = ftell(f);
        }
        fclose(f);
    }
    if (active && now >= until) {
        active = 0;
        gap_until = now + 150;
    }
    if (!active && now >= gap_until && head != tail) {
        active = queue_mask[head % 64] | 0x10000u;
        until = now + queue_ms[head % 64];
        ++head;
    }
    return (uint16_t)(active & 0xFFFF);
}

void feed_navigation()
{
    ImGuiIO &io = ImGui::GetIO();
    const uint16_t held = s_open ? s_pad_held : 0;
    const uint16_t changed = held ^ s_pad_fed;
    auto key = [&](uint16_t bit, ImGuiKey imgui_key) {
        if (changed & bit)
            io.AddKeyEvent(imgui_key, (held & bit) != 0);
    };
    key(F1_PAD_UP, ImGuiKey_UpArrow);
    key(F1_PAD_DOWN, ImGuiKey_DownArrow);
    key(F1_PAD_LEFT, ImGuiKey_LeftArrow);
    key(F1_PAD_RIGHT, ImGuiKey_RightArrow);
    key(F1_PAD_A, ImGuiKey_Space);   // activate / toggle
    key(F1_PAD_B, ImGuiKey_Escape);  // cancel
    s_pad_fed = held;
}

// A grey note that wraps to the pane (TextDisabled does not wrap).
void note(const char *text)
{
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", text);
    ImGui::PopStyleColor();
}

void hint(const char *button, ImVec4 color, const char *action)
{
    ImGui::TextColored(color, "%s", button);
    ImGui::SameLine(0, 4);
    ImGui::TextDisabled("%s", action);
    ImGui::SameLine(0, 22);
}

void draw_game()
{
    focus_first_option();
    bool on = f1_menu_ui_uncensored();
    if (ImGui::Checkbox("Uncensored  (U)", &on) && on != f1_menu_ui_uncensored())
        f1_menu_ui_toggle_uncensored();
    ImGui::TextWrapped("Full-colour kills at once; restored blood from the next level load.");
    if (!punisher_asset_overlay_installed())
        note("Blood tables not built (run scripts/setup_from_iso.py).");
    ImGui::Spacing();
    if (recomp_setting_available(RECOMP_SET_SURROUND)) {
        bool surround = recomp_setting_get(RECOMP_SET_SURROUND) != 0;
        if (ImGui::Checkbox("5.1 surround sound", &surround))
            recomp_setting_set(RECOMP_SET_SURROUND, surround ? 1 : 0, kWho);
        if (recomp_setting_needs_restart(RECOMP_SET_SURROUND))
            ImGui::TextColored(kBone, "Applies the next time the game starts.");
        note("The game's own Dolby Digital mix, sent to 5.1 or 7.1 speakers; on stereo it is mixed down.");
    }
}

void draw_display(uint32_t w, uint32_t h, const F1MenuPlatform &platform)
{
    focus_first_option();
    // The game's own anamorphic projection, widened for the chosen shape and
    // shown at it (16:9 is the game's own widescreen value).
    static const char *const aspects[] = {"4:3  (original)", "16:9  (the game's own widescreen)",
                                          "21:9  (ultrawide)", "32:9  (super ultrawide)"};
    ImGui::TextUnformatted("Aspect ratio  (W cycles)");
    const int aspect = punisher_widescreen_get();
    for (int i = 0; i < 4; ++i)
        if (ImGui::RadioButton(aspects[i], aspect == i) && aspect != i)
            recomp_setting_set(RECOMP_SET_WIDESCREEN, i, kWho);
    if (aspect >= 2)
        note("Ultrawide: a wider view, with the HUD and menus in their original shape in the middle. "
             "Render Scale 3x or 4x keeps the picture sharp.");
    if (platform.toggle_fullscreen && ImGui::Button("Toggle fullscreen  (F11)"))
        platform.toggle_fullscreen();
    ImGui::TextDisabled("Window %u x %u", w, h);
}

void draw_frame_rate()
{
    static const int caps[] = {60, 120, 0};
    static const char *const labels[] = {"60 fps  (locked, recommended)", "120 fps", "Uncapped"};
    ImGui::TextUnformatted("Frame rate");
    const int cap = recomp_settings_fps_cap();
    for (int i = 0; i < 3; ++i)
        if (ImGui::RadioButton(labels[i], cap == caps[i]) && cap != caps[i])
            recomp_settings_set_fps_cap(caps[i], kWho);
    if (cap != 0 && cap != 60 && cap != 120)
        ImGui::TextDisabled("Started with a %d fps limit.", cap);
    note("Changes now. The game's steps never go below 1/120 s, so above 120 fps it runs fast; "
         "a refresh rate that is a multiple of the limit (60/120/240 Hz) or G-Sync/FreeSync looks smoothest.");
}

void draw_graphics(const F1MenuPlatform &platform)
{
    focus_first_option();
    draw_frame_rate();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    if (!platform.render_scale) {
        ImGui::TextUnformatted("Internal resolution: 1x (640 x 480)");
        note("Higher internal resolution is not in this platform's renderer yet.");
        return;
    }
    const bool can_save = getenv("PUNISHER_SETTINGS") && *getenv("PUNISHER_SETTINGS");
    const int choice = recomp_setting_get(RECOMP_SET_RENDER_SCALE), now = recomp_settings_scale_now();
    ImGui::TextUnformatted("Internal resolution");
    if (!can_save)
        ImGui::BeginDisabled();
    for (int i = 0; i < 4; ++i) {
        // 32:9 is drawn twice as wide for each step.
        const int width = recomp_settings_width_next(i + 1);
        char label[64];
        snprintf(label, sizeof label, "%dx  (%d x %d%s)###scale%d", i + 1, width, 480 * (i + 1),
                 width == 640 ? ", original" : "", i);
        if (ImGui::RadioButton(label, choice == i) && choice != i)
            recomp_setting_set(RECOMP_SET_RENDER_SCALE, i, kWho);
    }
    if (!can_save)
        ImGui::EndDisabled();
    ImGui::Spacing();
    ImGui::TextWrapped("Running at %dx now: %d x %d, scaled to the window.", now, recomp_settings_width_now(), 480 * now);
    if (recomp_setting_needs_restart(RECOMP_SET_RENDER_SCALE))
        ImGui::TextColored(kBone, "%dx (%d x %d) applies the next time the game starts.", choice + 1,
                           recomp_settings_width_next(choice + 1), 480 * (choice + 1));
    if (!can_save)
        note("Start with scripts/play_native.py to change it here (or use --render-scale).");
    note("Higher scales sharpen edges and render-to-texture effects; the HUD and game logic are unchanged.");
}

void draw_cheats()
{
    focus_first_option();
    // The game's own developer cheats (debug-console switches).
    static const char *const labels[PUNISHER_CHEAT_COUNT] = {
        "Invulnerable", "Infinite Slaughter Mode", "Unlimited environment kills", "Unlimited ammo"};
    for (int i = 0; i < PUNISHER_CHEAT_COUNT; ++i) {
        bool cheat = recomp_setting_get(RECOMP_SET_CHEAT_INVULNERABLE + i) != 0;
        if (ImGui::Checkbox(labels[i], &cheat))
            recomp_setting_set(RECOMP_SET_CHEAT_INVULNERABLE + i, cheat ? 1 : 0, kWho);
    }
    note("The developers' own switches; off at every start.");
    ImGui::Spacing();
    // One-shot: the game's own unlock_all developer command, run on the game thread.
    const int unlock = recomp_settings_unlock_all_state();
    if (unlock == 0 && ImGui::Button("Unlock all missions"))
        recomp_settings_unlock_all(kWho);
    if (unlock == 1) note("Unlocking... (needs a loaded profile)");
    if (unlock == 2) ImGui::TextWrapped("All missions unlocked: reopen War Zone.");
    note("Unlocking changes the loaded profile; if the game saves it, the unlocks are saved too.");
}

void draw_performance()
{
    ImGui::Text("Window refresh: %.0f Hz", s_fps);
    note("The presenter's refresh, not the game's frame rate.");
    ImGui::PlotLines("##ft", s_frame_ms, IM_ARRAYSIZE(s_frame_ms), s_frame_pos, "refresh interval (ms)",
                     0.0f, 66.0f, ImVec2(-1.0f, ImGui::GetTextLineHeight() * 4.0f));
    if (s_focus_to == Focus::Content)
        s_focus_to = Focus::None;
}

void draw_controls(const F1MenuPlatform &platform)
{
    if (platform.controllers)
        platform.controllers();
    ImGui::Spacing();
    ImGui::TextUnformatted("Menu");
    ImGui::BulletText("Back + Start (or Guide), F1: open and close");
    ImGui::BulletText("D-pad / left stick: move    A: select    B: back");
    ImGui::BulletText("LB / RB: previous / next section");
    ImGui::TextUnformatted("Keyboard (when enabled by the launcher)");
    ImGui::BulletText("Enter: Start    Backspace: Back");
    ImGui::BulletText("F11 or Alt+Enter: fullscreen");
    note("While the menu is open the game does not see the controller.");
    if (s_focus_to == Focus::Content)
        s_focus_to = Focus::None;
}

void draw_about(const F1MenuPlatform &platform)
{
    ImGui::TextWrapped("The Punisher (2005, Xbox) as a native static recompilation.");
    ImGui::TextDisabled("%s", platform.name);
    note("Game data comes from your own disc image.");
    if (s_focus_to == Focus::Content)
        s_focus_to = Focus::None;
}

void draw_menu(uint32_t w, uint32_t h, const F1MenuPlatform &platform)
{
    // LB/RB switch sections (the highlight follows); B (Backspace) returns to the list.
    if (s_pad_pressed & (F1_PAD_LB | F1_PAD_RB)) {
        s_section = (s_section + ((s_pad_pressed & F1_PAD_LB) ? kSectionCount - 1 : 1)) % kSectionCount;
        s_focus_to = Focus::Sections;
    }
    const bool back = (s_pad_pressed & F1_PAD_B) || ImGui::IsKeyPressed(ImGuiKey_Backspace, false);
    if (back && !s_quit_popup && !ImGui::IsAnyItemActive())
        s_focus_to = Focus::Sections;

    const ImVec2 size(w * 0.72f, h * 0.80f);
    ImGui::SetNextWindowPos(ImVec2(w * 0.5f, h * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    if (!ImGui::Begin("##punisher_menu", nullptr,
                      ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::End();
        return;
    }
    // Header: title over a red/steel stripe.
    ImDrawList *draw = ImGui::GetWindowDrawList();
    const ImVec2 origin = ImGui::GetWindowPos();
    const float stripe = ImGui::GetFontSize() / 3.0f;
    draw->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + stripe), ImGui::GetColorU32(kRed), 10,
                        ImDrawFlags_RoundCornersTop);
    draw->AddRectFilled(ImVec2(origin.x, origin.y + stripe), ImVec2(origin.x + size.x, origin.y + stripe * 1.6f),
                        ImGui::GetColorU32(kSteel));
    ImGui::Dummy(ImVec2(0, stripe));
    ImGui::PushFont(s_font_title);
    ImGui::TextColored(ImVec4(1, 1, 1, 1), "THE PUNISHER");
    ImGui::PopFont();
    ImGui::SameLine();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + ImGui::GetTextLineHeight() * 0.35f);
    ImGui::TextDisabled("SETTINGS  -  %s", f1_menu_ui_uncensored() ? "uncensored" : "retail");
    ImGui::Spacing();

    // Footer: one row, or two when the hints and buttons do not fit side by side.
    // Same widths as hint() (4 px, then 22 px gaps) and the two buttons below.
    const char *const hint_text[] = {"A", "select", "B", "back", "LB / RB", "section", "F1 / Back+Start", "close"};
    const ImGuiStyle &st = ImGui::GetStyle();
    float hints_w = 0;
    for (int i = 0; i < 8; ++i)
        hints_w += ImGui::CalcTextSize(hint_text[i]).x + (i & 1 ? 22.0f : 4.0f);
    hints_w += ImGui::CalcTextSize("Resume").x + ImGui::CalcTextSize("Quit game").x + st.FramePadding.x * 4 +
               st.ItemSpacing.x;
    const bool footer_wraps = hints_w > ImGui::GetContentRegionAvail().x;
    const float footer = ImGui::GetFrameHeightWithSpacing() * (footer_wraps ? 2.6f : 1.6f);
    // Both panes take part in the window's navigation, so the pad also reaches
    // the Resume and Quit buttons below them.
    ImGui::BeginChild("##sections", ImVec2(size.x * 0.22f, -footer), ImGuiChildFlags_NavFlattened);
    ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0.1f, 0.5f));
    for (int i = 0; i < kSectionCount; ++i) {
        const bool selected = s_section == i;
        if (selected)
            ImGui::PushStyleColor(ImGuiCol_Header, kRed);
        if (selected && s_focus_to == Focus::Sections) {
            ImGui::SetKeyboardFocusHere();
            s_focus_to = Focus::None;
        }
        if (ImGui::Selectable(kSectionNames[i], selected, 0, ImVec2(0, ImGui::GetTextLineHeight() * 1.45f))) {
            s_section = i;
            s_focus_to = Focus::Content;
        }
        if (selected)
            ImGui::PopStyleColor();
    }
    ImGui::PopStyleVar();
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("##content", ImVec2(0, -footer),
                      ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_NavFlattened);
    ImGui::PushFont(s_font_title);
    ImGui::TextColored(kBone, "%s", kSectionNames[s_section]);
    ImGui::PopFont();
    ImGui::Separator();
    switch (s_section) {
    case kGame: draw_game(); break;
    case kDisplay: draw_display(w, h, platform); break;
    case kGraphics: draw_graphics(platform); break;
    case kCheats: draw_cheats(); break;
    case kPerformance: draw_performance(); break;
    case kControls: draw_controls(platform); break;
    case kAbout: draw_about(platform); break;
    }
    if (s_focus_to == Focus::Content)
        s_focus_to = Focus::None;
    ImGui::EndChild();

    // Footer: controller hints, Resume and Quit game.
    ImGui::Spacing();
    hint("A", ImVec4(0.3f, 0.85f, 0.4f, 1), "select");
    hint("B", kRed, "back");
    hint("LB / RB", kSteel, "section");
    hint("F1 / Back+Start", kBone, "close");
    const ImGuiStyle &style = ImGui::GetStyle();
    auto width = [&](const char *text) { return ImGui::CalcTextSize(text).x + style.FramePadding.x * 2; };
    const float buttons_x = ImGui::GetWindowContentRegionMax().x - width("Resume") - width("Quit game") -
                            style.ItemSpacing.x;
    if (ImGui::GetCursorPosX() > buttons_x)
        ImGui::NewLine();                       // small windows: the buttons go under the hints
    ImGui::SetCursorPosX(buttons_x);
    if (ImGui::Button("Resume"))
        set_open(false);
    ImGui::SameLine();
    if (platform.quit && ImGui::Button("Quit game"))
        ImGui::OpenPopup("Quit?");
    if (ImGui::BeginPopupModal("Quit?", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove)) {
        ImGui::Text("Quit The Punisher?");
        ImGui::TextDisabled("Progress since your last save is lost.");
        ImGui::Spacing();
        if (ImGui::Button("Quit", ImVec2(width("Cancel") * 1.6f, 0)) && platform.quit)
            platform.quit();
        ImGui::SameLine();
        ImGui::SetItemDefaultFocus();
        if (ImGui::Button("Cancel", ImVec2(width("Cancel") * 1.6f, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    s_quit_popup = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    ImGui::End();
}

} // namespace

void f1_menu_ui_setup(void)
{
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;               // nothing written next to the game
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    load_fonts();
    apply_style();
    // The toggle starts from what the game is actually doing.
    recomp_setting_get(RECOMP_SET_UNCENSORED);
}

void f1_menu_ui_tick(uint64_t now)
{
    if (!s_start_ms)
        s_start_ms = now;
    if (s_last_ms) {
        s_frame_ms[s_frame_pos] = (float)(now - s_last_ms);
        s_frame_pos = (s_frame_pos + 1) % IM_ARRAYSIZE(s_frame_ms);
    }
    s_last_ms = now;
    ++s_fps_frames;
    if (!s_fps_t0)
        s_fps_t0 = now;
    if (now - s_fps_t0 >= 1000) {
        s_fps = s_fps_frames * 1000.0f / (float)(now - s_fps_t0);
        s_fps_frames = 0;
        s_fps_t0 = now;
    }
}

void f1_menu_ui_pad(uint16_t held, uint64_t now)
{
    held |= scripted_buttons(now);
    const uint16_t pressed = held & ~s_pad_held;
    s_pad_held = held;
    const bool combo = (held & (F1_PAD_BACK | F1_PAD_START)) == (F1_PAD_BACK | F1_PAD_START);
    if (s_combo_latched && !combo && !(held & F1_PAD_GUIDE))
        s_combo_latched = false;
    if (!s_combo_latched && ((combo && (pressed & (F1_PAD_BACK | F1_PAD_START))) || (pressed & F1_PAD_GUIDE))) {
        s_combo_latched = true;
        set_open(!s_open);
        s_pad_pressed = 0;
        return;
    }
    s_pad_pressed = s_open ? pressed : 0;
    if (ImGui::GetCurrentContext()) {
        // Any controller button shows the navigation cursor: A only activates where it
        // is visible, and moving focus from code does not show it.
        if (s_pad_pressed)
            ImGui::GetCurrentContext()->NavDisableHighlight = false;
        feed_navigation();
    }
}

bool f1_menu_ui_wants_frame(uint64_t now)
{
    return s_open || (s_start_ms && now - s_start_ms < 12000);
}

bool f1_menu_ui_is_open(void) { return s_open != 0; }
void f1_menu_ui_toggle_open(void) { set_open(!s_open); }
void f1_menu_ui_close(void) { set_open(false); }
bool f1_menu_ui_uncensored(void) { return recomp_setting_get(RECOMP_SET_UNCENSORED) != 0; }

void f1_menu_ui_service(const F1MenuPlatform &platform)
{
    if (recomp_settings_take_fullscreen_request() && platform.toggle_fullscreen)
        platform.toggle_fullscreen();
    recomp_settings_note_fullscreen(platform.is_fullscreen && platform.is_fullscreen(),
                                    platform.toggle_fullscreen != nullptr && platform.is_fullscreen != nullptr);
}

void f1_menu_ui_toggle_widescreen(void)
{
    recomp_setting_step(RECOMP_SET_WIDESCREEN, +1, kWho);
}

void f1_menu_ui_toggle_uncensored(void)
{
    recomp_setting_set(RECOMP_SET_UNCENSORED, !f1_menu_ui_uncensored(), kWho);
}

void f1_menu_ui_draw(uint32_t w, uint32_t h, const F1MenuPlatform &platform)
{
    // The fonts are rasterized at kFontPx: scale them to about 18 px per 540 lines of window.
    ImGuiIO &io = ImGui::GetIO();
    float px = 18.0f * h / 540.0f;
    px = px < 15.0f ? 15.0f : px > 72.0f ? 72.0f : px;
    io.FontGlobalScale = px / (s_font_body && s_font_body->FontSize > 20 ? kFontPx : 13.0f);
    if (!s_open) {
        ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f));
        ImGui::SetNextWindowBgAlpha(0.55f);
        ImGui::Begin("##hint", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                     ImGuiWindowFlags_NoNav | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings);
        ImGui::Text("F1 or Back+Start: menu   (Uncensored %s)", f1_menu_ui_uncensored() ? "on" : "off");
        ImGui::End();
        return;
    }
    draw_menu(w, h, platform);
    s_pad_pressed = 0;
}
