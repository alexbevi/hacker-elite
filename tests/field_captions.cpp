// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_set.h"
#include "ui/login_controls.h"
#include "ui/login_input.h"
#include "ui/login_actions.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <cstring>
#include <iostream>

namespace {
using namespace HackerElite;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
template<class F> void rejects(F action) {
    try { action(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected caption request rejection");
}
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
Surface frame(SDL_Renderer &renderer) {
    Surface raw(SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface); check(bool(raw));
    Surface rgba(SDL_ConvertSurface(raw.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface); check(bool(rgba));
    check(SDL_RenderPresent(&renderer)); return rgba;
}
bool same(SDL_Surface &a, SDL_Surface &b, SDL_Rect region) {
    for (int y = region.y; y < region.y + region.h; ++y)
        if (std::memcmp(static_cast<const char *>(a.pixels) + y * a.pitch + region.x * 4,
                        static_cast<const char *>(b.pixels) + y * b.pitch + region.x * 4, static_cast<std::size_t>(region.w) * 4)) return false;
    return true;
}
void key(LoginInput &input, SDL_WindowID window, SDL_Keycode code) {
    SDL_Event event{}; event.type = SDL_EVENT_KEY_DOWN; event.key.windowID = window; event.key.key = code;
    input.event(event);
}
void text(LoginInput &input, SDL_WindowID window, const char *value) {
    SDL_Event event{}; event.type = SDL_EVENT_TEXT_INPUT; event.text.windowID = window; event.text.text = value;
    check(SDL_PushEvent(&event));
    while (SDL_PollEvent(&event)) if (event.type == SDL_EVENT_TEXT_INPUT) input.event(event);
}
void run(const std::filesystem::path &root, const IcuData &data, const std::filesystem::path &base,
         const std::filesystem::path &fallback) {
    Resources resources; resources.load(root, ResourceVariant::MacOS);
    LoginAssets assets(resources, {Detail::readFile(fallback, Detail::maxResourceBytes)});
    const auto content = ContentSet::load({base}, &data);
    const CatalogLogin scene(data, content.catalogs(), "en", assets.fonts);
    LoginControls controls(data, assets.fonts, content.catalogs(), "en", scene); auto &buttons = controls.buttons;
    const SdlLifetime sdl;
    check(SDL_SetHintWithPriority(SDL_HINT_IME_IMPLEMENTED_UI, "composition", SDL_HINT_OVERRIDE));
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite field captions", 1024, 768, 0), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    const auto id = SDL_GetWindowID(window.get());
    const auto makeInput = [&](bool referenceEnglish = true) { return std::make_unique<LoginInput>(*window, *renderer, data, assets.fonts, buttons, controls.messages,
        content.catalogs(), assets.theme, "en", referenceEnglish); };
    auto input = makeInput(); LoginActions actions(data, content.catalogs(), "en", buttons, controls.messages);
    auto name = buttons.get("userid_name"), code = buttons.get("userid_code");
    require(input->replace("userid_name", "old") && input->replace("userid_code", "old"), "Initial values failed");
    auto captions = input->animateFields("Agent", "PASSWORD", 50, 100);
    require(name->caption == "old" && code->caption == "old" && !buttons.highlighted() && input->animating(), "Scheduling changed visible values/focus or failed to wake");
    input->updateCaptions(99); require(name->caption == "old", "Future request rewrote input before its start");
    input->updateCaptions(100); require(name->caption.empty() && code->caption.empty(), "First update did not reveal empty prefixes");
    input->updateCaptions(150); require(name->caption.empty() && code->caption.empty(), "Native float boundary rounded a byte upward");
    input->updateCaptions(151); require(name->caption == "A" && code->caption == "P", "First native prefix failed");
    input->updateCaptions(201); require(name->caption == "Ag" && code->caption == "PA", "Independent targets lost their pace");
    key(*input, id, SDLK_TAB); const auto focused = buttons.highlighted();
    text(*input, id, "x"); require(name->caption == "Agx" && captions->active(), "Typing cancelled pending reveal or used a stale field value");
    key(*input, id, SDLK_RETURN); const auto request = actions.takeRequest();
    require(request && request->username == "Agx", "Proceed did not snapshot the live edited prefix");
    input->updateCaptions(202); require(name->caption == "Ag" && request->username == "Agx", "Reveal failed to overwrite the edit or mutated an owned request");
    input->updateCaptions(350); require(name->caption == "Agent" && captions->active() && buttons.highlighted() == focused, "Name completion changed focus/cancelled Code");
    input->updateCaptions(500); require(code->caption == "PASSWORD" && !captions->active(), "Code did not complete independently");
    require(input->replace("userid_code", "manual"), "Manual Code failed");
    input->updateCaptions(600); require(code->caption == "manual", "Finished animation overwrote later input");

    auto empty = input->animateFields("", "", 0, 800);
    require(input->replace("userid_name", "manual"), "Manual Name failed");
    input->updateCaptions(801); require(name->caption == "manual" && code->caption == "manual" && !empty->active(), "Empty targets rewrote live captions");
    auto instant = input->animateFields("A", "", 0, 900);
    input->updateCaptions(900); require(name->caption.empty(), "Zero duration skipped its first prefix");
    input->updateCaptions(901); require(name->caption == "A" && code->caption == "manual" && !instant->active(), "Zero duration did not clamp to one millisecond");
    auto disabled = input->animateFields("Agent", "PASSWORD", 50, 1000);
    input->updateCaptions(1000, false); require(name->caption == "Agent" && code->caption == "PASSWORD" && !disabled->active(), "Disabled reveal did not finish both targets");
    auto old = input->animateFields("First", "old", 50, 1100);
    auto replacement = input->animateFields("Second", "PASSWORD", 50, 1100);
    require(!old->active(), "Replaced request remained active"); old.reset();
    input->updateCaptions(1201); require(name->caption == "Se" && replacement->active(), "Stale guard destruction cancelled new reveal");
    const auto beforeName = name->caption, beforeCode = code->caption;
    rejects([&] { input->animateFields("valid", "bad\n", 50, 1201); });
    rejects([&] { input->animateFields("AB", "", 2147483647, 1201); });
    rejects([&] { input->animateFields("A", "B", -1, 1201); });
    rejects([&] { input->animateFields("\xff", "B", 50, 1201); });
    require(replacement->active() && name->caption == beforeName && code->caption == beforeCode, "Rejected pair changed fields/pending work");
    replacement->cancel(); input->updateCaptions(2000); require(name->caption == beforeName, "Cancelled guard rewrote the visible prefix");

    CatalogLoginPreview view(*renderer, assets, scene);
    const auto draw = [&] { view.draw(&buttons); input->draw(100); return frame(*renderer); };
    auto unicode = input->animateFields("A\u0301V", "A\u0301V", 50, 3000);
    input->updateCaptions(3051); require(name->caption == "A\u0301" && code->caption == "A\u0301", "Reveal split a combining grapheme");
    auto masked = draw(); require(input->replace("userid_code", "A"), "ASCII mask setup failed");
    auto ascii = draw(); require(same(*masked, *ascii, code->bounds), "Animated Code mask counted bytes instead of graphemes");
    input->updateCaptions(3100); require(name->caption == "A\u0301V" && code->caption == "A\u0301V" && !unicode->active(), "Unicode target completion failed");
    auto complete = draw(); require(!same(*masked, *complete, name->bounds), "Animated Name prefix did not reach the window");
    input.reset(); input = makeInput(false);
    auto invalidLayout = input->animateFields("A\u0301V", "PASSWORD", 50, 3200);
    const auto validName = name->caption, validCode = code->caption;
    const auto height = code->bounds.h; code->bounds.h = 1;
    input->updateCaptions(3251);
    require(!invalidLayout->active() && name->caption == validName && code->caption == validCode
            && !input->lastError().empty() && controls.messages.visible(), "Late layout rejection partially published a caption pair");
    code->bounds.h = height; controls.messages.close();
    SDL_Event edit{}; edit.type = SDL_EVENT_TEXT_EDITING; edit.edit.windowID = id; edit.edit.text = "X"; edit.edit.start = 0; edit.edit.length = 1;
    input->event(edit);
    auto ime = input->animateFields("New", "", 50, 4000);
    key(*input, id, SDLK_ESCAPE); require(name->caption.empty(), "New animation left stale composition active");
    input->updateCaptions(4051); require(name->caption == "N" && ime->active(), "Escape cancelled pending caption work");
    auto removed = input->animateFields("New", "PASSWORD", 50, 5000);
    const auto bounds = name->bounds; buttons.remove(name);
    auto newName = buttons.add("userid_name", bounds); newName->caption = "keep"; buttons.makeEditable("userid_name");
    input->updateCaptions(5051); require(newName->caption == "keep" && removed->active(), "Animation followed a stale name into a replacement control");
    input.reset(); require(!removed->active(), "Input destruction left a live animation guard");
    input = makeInput(); auto fresh = input->animateFields("Fresh", "PASSWORD", 50, 6000);
    removed.reset(); input->updateCaptions(6051);
    require(newName->caption == "F" && fresh->active(), "Old screen guard cancelled new owner work");
    fresh.reset(); require(!input->animating() || buttons.highlighted() == newName, "Destroyed guard left an animation wake active");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "Field prefix timing, live edits/Proceed, grapheme masks and guarded lifetime passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5) return 2;
        const auto path = [](const char *v) { const std::string_view s(v); return std::filesystem::path(std::u8string(s.begin(), s.end())); };
        const IcuData data(path(argv[2])); run(path(argv[1]), data, path(argv[3]), path(argv[4])); return 0;
    } catch (const std::exception &error) { std::cerr << "Field captions: " << error.what() << '\n'; return 1; }
}
