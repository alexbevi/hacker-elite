// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_controls.h"
#include "ui/login_input.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <cstring>
#include <iostream>

namespace {
using namespace HackerElite;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
Surface frame(SDL_Renderer &renderer) {
    Surface raw(SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface); check(bool(raw));
    Surface rgba(SDL_ConvertSurface(raw.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface); check(bool(rgba));
    check(SDL_RenderPresent(&renderer)); return rgba;
}
bool same(SDL_Surface &a, SDL_Surface &b) {
    if (a.w != b.w || a.h != b.h) return false;
    for (int y = 0; y < a.h; ++y)
        if (std::memcmp(static_cast<const std::uint8_t *>(a.pixels) + y * a.pitch,
                        static_cast<const std::uint8_t *>(b.pixels) + y * b.pitch, static_cast<std::size_t>(a.w) * 4)) return false;
    return true;
}
bool key(LoginInput &input, SDL_WindowID window, SDL_Keycode code, SDL_Keymod modifiers = 0, bool repeat = false) {
    SDL_Event event{}; event.type = SDL_EVENT_KEY_DOWN; event.key.windowID = window;
    event.key.key = code; event.key.mod = modifiers; event.key.repeat = repeat;
    return input.event(event);
}
bool text(LoginInput &input, SDL_WindowID window, const char *text) {
    SDL_Event event{}; event.type = SDL_EVENT_TEXT_INPUT; event.text.windowID = window; event.text.text = text;
    // SDL copies the text payload when queueing it, as it does for platform text input.
    check(SDL_PushEvent(&event)); bool handled = false;
    while (SDL_PollEvent(&event)) if (event.type == SDL_EVENT_TEXT_INPUT) handled = input.event(event);
    return handled;
}
void hover(LoginInput &input, SDL_Renderer &renderer, SDL_WindowID window, float x, float y) {
    SDL_Event event{}; event.type = SDL_EVENT_MOUSE_MOTION; event.motion.windowID = window;
    check(SDL_RenderCoordinatesToWindow(&renderer, x, y, &event.motion.x, &event.motion.y)); input.event(event);
}
void registration() {
    ButtonManager buttons;
    auto name = buttons.add("name", {0, 0, 10, 10}), code = buttons.add("code", {11, 0, 10, 10});
    buttons.makeEditable("name"); buttons.makeEditable("code");
    require(!buttons.highlighted(), "Editable registration assigned initial focus");
    buttons.highlightNextEditable(); require(buttons.highlighted() == name, "First Tab skipped Name");
    buttons.highlightNextEditable(); require(buttons.highlighted() == code, "Second Tab skipped Code");
    buttons.highlightNextEditable(); require(buttons.highlighted() == name, "Tab did not wrap");
    buttons.remove(name); require(!buttons.editable("name") && !buttons.highlighted(), "Removal retained editability/focus");
    auto replacement = buttons.add("name", {0, 0, 10, 10}); buttons.makeEditable("name"); buttons.remove(name);
    require(buttons.editable("name"), "Stale teardown removed replacement's editable registration");
    buttons.highlightNextEditable(); require(buttons.highlighted() == code, "Removal changed surviving registration order");
    buttons.clear(); require(!buttons.editable("code") && !buttons.highlighted(), "Clear retained editable registrations");
    (void)replacement;
}

void run(const std::filesystem::path &root, const IcuData &data, const CatalogSet &catalogs, const std::filesystem::path &fallback) {
    Resources resources; resources.load(root, ResourceVariant::MacOS);
    LoginAssets assets(resources, {Detail::readFile(fallback, Detail::maxResourceBytes)});
    const CatalogLogin scene(data, catalogs, "en", assets.fonts);
    LoginControls controls(data, assets.fonts, catalogs, "en", scene); auto &buttons = controls.buttons;
    const SdlLifetime sdl; check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite text-input contract", 1024, 768, SDL_WINDOW_RESIZABLE), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto id = SDL_GetWindowID(window.get()); CatalogLoginPreview view(*renderer, assets, scene);
    auto input = std::make_unique<LoginInput>(*window, *renderer, data, assets.fonts, buttons, assets.theme, "en", true);
    auto draw = [&] { view.draw(&buttons); input->draw(); return frame(*renderer); };
    view.draw(&buttons); auto reference = frame(*renderer); auto empty = draw();
    require(same(*reference, *empty), "Empty editor changed reference pixels");
    require(!SDL_TextInputActive(window.get()) && !text(*input, id, "A"), "Unfocused input changed a field/enabled text input");
    key(*input, id, SDLK_TAB);
    require(SDL_TextInputActive(window.get()) && buttons.highlighted()->id() == "userid_name", "Tab failed to enable Name input");
    SDL_Rect area{}; int cursor; check(SDL_GetTextInputArea(window.get(), &area, &cursor));
    require(area.x == 461 && area.y == 479 && area.w == 147 && area.h == 15, "Input area did not use window coordinates");
    require(!key(*input, id, SDLK_A) && buttons.get("userid_name")->caption.empty(), "Keydown duplicated committed text");
    text(*input, id, "A"); text(*input, id, "\u0301");
    require(buttons.get("userid_name")->caption == "A\u0301" && input->lastError().empty(), "Combining commit was rejected/split");
    auto composed = draw(); require(!same(*composed, *empty), "Committed Unicode did not render");
    key(*input, id, SDLK_BACKSPACE); require(buttons.get("userid_name")->caption.empty(), "Backspace split the final grapheme");
    text(*input, id, "AV"); key(*input, id, SDLK_BACKSPACE, 0, true);
    require(buttons.get("userid_name")->caption == "A", "Repeated Backspace did not edit");
    key(*input, id, SDLK_ESCAPE); require(buttons.get("userid_name")->caption.empty(), "Escape did not clear");
    require(!key(*input, id, SDLK_LEFT) && !key(*input, id, SDLK_DELETE), "Navigation introduced a native-absent editing command");
    key(*input, id, SDLK_TAB, SDL_KMOD_SHIFT);
    require(buttons.highlighted()->id() == "userid_code", "Shift-Tab incorrectly moved backwards");
    text(*input, id, "A\u0301"); require(buttons.get("userid_code")->caption == "A\u0301", "Code lost original UTF-8");
    auto mask = draw(); require(input->replace("userid_code", "A"), "ASCII Code replacement failed");
    auto asciiMask = draw(); require(same(*mask, *asciiMask), "Code mask counted bytes instead of graphemes");
    require(input->replace("userid_name", std::string(1000, 'i')), "Field width truncated/rejected a long value");
    require(buttons.get("userid_name")->caption.size() == 1000, "Stored Name was clipped to its draw region");
    auto longName = draw(); require(input->replace("userid_name", std::string(24, 'i')), "Native prefix replacement failed");
    auto prefix = draw(); require(same(*longName, *prefix), "Name stopped using native average-width wrapping/clipping");
    const auto saved = buttons.get("userid_name")->caption;
    require(!input->replace("userid_name", "\xf0\x9f\x91\xa9") && !input->lastError().empty(), "Missing Name glyph was accepted");
    require(!input->replace("userid_name", std::string("\xc0\xaf", 2)), "Invalid UTF-8 was accepted");
    require(!input->replace("userid_name", std::string(65537, 'A')), "Rendering limit was ignored");
    require(buttons.get("userid_name")->caption == saved, "Rejected edit changed the live value"); auto retained = draw();
    require(same(*prefix, *retained), "Rejected edit changed the live frame");
    require(input->replace("userid_code", std::string(65536, 'A')), "Exact rendering byte ceiling was rejected");
    require(buttons.get("userid_code")->caption.size() == 65536, "Exact-ceiling Code was shortened");
    auto fullMask = draw(); require(input->replace("userid_code", std::string(1000, 'A')), "Long mask replacement failed");
    auto clippedMask = draw(); require(same(*fullMask, *clippedMask), "Long mask changed clipped output");
    require(input->replace("userid_code", "A"), "Code restoration failed");
    text(*input, id, "`\n"); require(buttons.get("userid_code")->caption == "A", "Reserved/control text changed Code");
    hover(*input, *renderer, id, 470, 480);
    SDL_Event down{}; down.type = SDL_EVENT_MOUSE_BUTTON_DOWN; down.button.windowID = id; down.button.button = SDL_BUTTON_LEFT;
    down.button.x = 470; down.button.y = 510; input->event(down);
    text(*input, id, "V"); require(buttons.get("userid_name")->caption == saved + "V" && buttons.get("userid_code")->caption == "A", "Press changed hover-based focus");
    const auto title = catalogs.lookup("en", "org.hackerelite.base:ui.messagebox.close"); controls.messages.show(title, title, 0);
    hover(*input, *renderer, id, 10, 10); key(*input, id, SDLK_ESCAPE);
    require(controls.messages.visible() && buttons.get("userid_name")->caption.empty(), "Message box filtered Escape or dismissed");
    int proceeds = 0; buttons.get("userid_proceed")->on(PointerAction::Up, [&](Button &) { ++proceeds; });
    key(*input, id, SDLK_RETURN); key(*input, id, SDLK_KP_ENTER);
    require(proceeds == 2 && buttons.get("userid_name")->caption.empty(), "Return was blocked by modal/inserted a newline");
    controls.messages.close(); hover(*input, *renderer, id, 975, 450);
    require(!SDL_TextInputActive(window.get()) && !text(*input, id, "A"), "Noneditable hover retained input focus");
    key(*input, id, SDLK_TAB); require(buttons.highlighted()->id() == "userid_name", "Tab from noneditable skipped first field");
    SDL_Event focus{}; focus.type = SDL_EVENT_WINDOW_FOCUS_LOST; focus.window.windowID = id; input->event(focus);
    require(!SDL_TextInputActive(window.get()) && !text(*input, id, "A"), "Unfocused window accepted text");
    focus.type = SDL_EVENT_WINDOW_FOCUS_GAINED; input->event(focus); require(SDL_TextInputActive(window.get()), "Focus gain did not resume input");
    require(!text(*input, id + 100, "A"), "Foreign-window text was accepted");
    buttons.get("userid_proceed")->on(PointerAction::Up, [&](Button &) { input.reset(); });
    key(*input, id, SDLK_RETURN); require(!input && !SDL_TextInputActive(window.get()), "Return callback failed to tear down input safely");
    auto replacement = std::make_unique<LoginInput>(*window, *renderer, data, assets.fonts, buttons, assets.theme, "en", true);
    buttons.get("userid_proceed")->on(PointerAction::Up, [&](Button &) { replacement.reset(); });
    SDL_Event up{}; up.type = SDL_EVENT_MOUSE_BUTTON_UP; up.button.windowID = id; up.button.button = SDL_BUTTON_LEFT; up.button.x = 550; up.button.y = 553;
    replacement->event(up); require(!replacement, "Pointer callback failed to destroy input session");
    const CatalogLogin pseudo(data, catalogs, "en-xa", assets.fonts);
    LoginControls localized(data, assets.fonts, catalogs, "en-xa", pseudo);
    CatalogLoginPreview localizedView(*renderer, assets, pseudo);
    LoginInput localizedInput(*window, *renderer, data, assets.fonts, localized.buttons, assets.theme, "en-xa", false);
    require(localizedInput.replace("userid_name", "A\u0301V"), "Localized unwrapped Name preparation failed");
    require(localizedInput.replace("userid_code", "\xf0\x9f\x91\xa9\xe2\x80\x8d\xf0\x9f\x92\xbb"), "Masked Code required coverage of the secret glyphs");
    localizedView.draw(&localized.buttons); localizedInput.draw(); frame(*renderer);
    key(localizedInput, id, SDLK_TAB);
    SDL_Rect beforeResize{}; check(SDL_GetTextInputArea(window.get(), &beforeResize, &cursor));
    check(SDL_SetWindowSize(window.get(), 1600, 900)); SDL_PumpEvents();
    focus.type = SDL_EVENT_WINDOW_RESIZED; localizedInput.event(focus);
    SDL_Rect afterResize{}; check(SDL_GetTextInputArea(window.get(), &afterResize, &cursor));
    require(afterResize.w > beforeResize.w && afterResize.x > beforeResize.x, "Resized input area stayed in logical coordinates");
    localized.buttons.clear(); localizedInput.draw();
    require(!SDL_TextInputActive(window.get()) && !text(localizedInput, id, "A"), "Removed fields retained platform input");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "Hover/Tab focus, Unicode commits, grapheme edits, masks, clipped frames and input teardown passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5) return 2;
        const auto path = [](const char *v) { const std::string_view s(v); return std::filesystem::path(std::u8string(s.begin(), s.end())); };
        registration(); const IcuData data(path(argv[2])); const auto catalogs = CatalogSet::load({path(argv[3])}, &data);
        run(path(argv[1]), data, catalogs, path(argv[4])); return 0;
    } catch (const std::exception &error) { std::cerr << "Login input: " << error.what() << '\n'; return 1; }
}
