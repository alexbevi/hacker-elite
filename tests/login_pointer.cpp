// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_controls.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <iostream>
#include <limits>

namespace {
using namespace HackerElite;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };

void dispatch() {
    ButtonManager buttons;
    auto back = buttons.add("back", {0, 0, 20, 20}), front = buttons.add("front", {10, 10, 10, 10});
    front->tooltip = "Front"; int calls = 0;
    back->on(PointerAction::Up, [&](Button &) { calls += 100; });
    front->on(PointerAction::Up, [&](Button &b) { require(b.id() == "front", "Wrong retained control"); ++calls; });
    require(buttons.add("front", {500, 500, 1, 1}) == front, "Duplicate replaced bounds/callbacks");
    buttons.pointer(PointerAction::Move, 20, 20); buttons.pointer(PointerAction::Down, 1, 1);
    require(buttons.state(back) == ButtonState::Pressed && buttons.state(front) == ButtonState::Highlighted, "Press changed hover");
    buttons.pointer(PointerAction::Up, 20, 20);
    require(calls == 1 && buttons.state(back) == ButtonState::Normal, "Release edge/capture/pressed clearing changed");
    buttons.pointer(PointerAction::Up, 20, 20); require(calls == 2, "Release required a previous press");
    auto passive = buttons.add("passive", {10, 10, 10, 10});
    passive->on(PointerAction::Move, {}); passive->on(PointerAction::Down, {});
    buttons.pointer(PointerAction::Move, 15, 15); buttons.pointer(PointerAction::Up, 15, 15);
    require(calls == 2 && buttons.tooltip() == "Front" && buttons.state(front) == ButtonState::Highlighted, "Null callback leaked/cleared hover");
    buttons.remove(passive); buttons.pointer(PointerAction::Move, 21, 20);
    require(buttons.tooltip().empty() && buttons.state(front) == ButtonState::Normal, "Outside move retained highlight");
    auto point = buttons.add("point", {25, 25, 0, 0});
    point->on(PointerAction::Up, [&](Button &) { ++calls; }); buttons.pointer(PointerAction::Up, 25, 25);
    require(calls == 3, "Zero-size inclusive hit changed");
    auto negative = buttons.add("negative", {-1, 2, 3, 3});
    require(buttons.drawing().size() == 3 && buttons.drawing()[0].button == back && buttons.drawing()[1].button == front, "Drawing order/negative-origin omission changed");
    negative->on(PointerAction::Up, [&](Button &) { ++calls; }); buttons.pointer(PointerAction::Up, 0, 2);
    require(calls == 4, "Draw omission also suppressed hits");
    front->on(PointerAction::Up, [&, count = 0](Button &) mutable { calls = ++count; });
    buttons.activate("front"); buttons.activate("front"); require(calls == 2, "Callback retention copied mutable state");
    buttons.pointer(PointerAction::Down, 15, 15); buttons.activate("front");
    require(buttons.state(front) == ButtonState::Pressed, "Activation cleared press");
    front->on(PointerAction::Up, [&](Button &selected) { buttons.clear(); require(selected.id() == "front", "Clear destroyed active control"); buttons.add("next", {0, 0, 1, 1}); });
    buttons.activate("front"); require(buttons.drawing().size() == 1, "Callback-time replacement lost");
    auto stale = buttons.get("next"); buttons.remove(stale); auto replacement = buttons.add("next", {0, 0, 2, 2}); buttons.remove(stale);
    require(buttons.get("next") == replacement, "Stale removal removed new registration");
    auto owner = std::make_unique<ButtonManager>(); auto held = owner->add("destroy", {0, 0, 2, 2});
    auto sentinel = std::make_shared<int>(42); std::weak_ptr<int> weak = sentinel;
    held->on(PointerAction::Up, [&, sentinel](Button &b) { owner.reset(); b.on(PointerAction::Up, {}); require(*sentinel == 42, "Destroyed active callable"); });
    sentinel.reset(); held.reset(); owner->pointer(PointerAction::Up, 1, 1);
    require(!owner && weak.expired(), "Destroyed manager retained callback");
    auto wide = buttons.add("wide", {std::numeric_limits<int>::max() - 1, 0, 10, 0});
    require(buttons.pointer(PointerAction::Up, std::numeric_limits<int>::max(), 0), "Hit arithmetic overflowed");
}

void hoverIdentity() {
    ButtonManager buttons;
    auto first = buttons.add("first", {0, 0, 20, 20});
    auto passive = buttons.add("passive", {10, 10, 10, 10});
    first->tooltip = "First";
    passive->on(PointerAction::Move, {});
    require(!buttons.getCurrentButton(), "A registration created hover identity");
    buttons.pointer(PointerAction::Move, 1, 1);
    require(buttons.getCurrentButton() == first && buttons.tooltip() == "First", "Default hover lost name or tooltip");
    require(buttons.findAt({20, 20}) == passive && !buttons.findAt({21, 20}) &&
                buttons.getCurrentButton() == first && buttons.state(first) == ButtonState::Highlighted &&
                buttons.pointerPosition() && buttons.pointerPosition()->x == 1 && buttons.pointerPosition()->y == 1,
            "Hit query changed interaction or skipped a passive frontmost edge");
    buttons.pointer(PointerAction::Move, 15, 15);
    buttons.pointer(PointerAction::Down, 15, 15);
    buttons.pointer(PointerAction::Up, 15, 15);
    buttons.activate("passive");
    require(buttons.getCurrentButton() == first && buttons.tooltip() == "First",
            "Passive motion, press, release or activation changed the current name");
    buttons.pointer(PointerAction::Move, 50, 50);
    require(buttons.getCurrentButton() == first && !buttons.highlighted() && buttons.tooltip().empty() &&
                buttons.pointerPosition() && buttons.pointerPosition()->x == 50 && buttons.pointerPosition()->y == 50,
            "Blank motion did not separate current identity from visible hover");
    buttons.highlight(passive);
    buttons.press(passive);
    buttons.makeEditable("passive");
    buttons.highlightNextEditable();
    require(buttons.getCurrentButton() == first && buttons.highlighted() == passive,
            "Programmatic/keyboard feedback changed current identity");
    buttons.remove(first);
    require(!buttons.getCurrentButton(), "Removal retained a stale current pointer");
    auto replacement = buttons.add("first", {30, 30, 0, 0});
    require(buttons.getCurrentButton() == replacement && buttons.findAt({30, 30}) == replacement,
            "Current-name lookup did not resolve the new registration or zero-size hit");
    buttons.hover(first, 0);
    require(buttons.getCurrentButton() == replacement && buttons.highlighted() == passive,
            "Stale hover changed replacement identity or highlight");
    {
        const std::array removed{replacement};
        ButtonManager::Replacement transaction(buttons, removed);
        require(!buttons.getCurrentButton(), "Detached name resolved a removed control");
        buttons.add("first", {40, 40, 1, 1});
    }
    require(buttons.getCurrentButton() == replacement, "Rollback did not restore name resolution");
    {
        const std::array removed{replacement};
        ButtonManager::Replacement transaction(buttons, removed);
        auto accepted = buttons.add("first", {40, 40, 1, 1});
        transaction.commit(ButtonManager::Replacement::Interaction::Retain);
        require(buttons.getCurrentButton() == accepted, "Retained replacement discarded current name");
    }
    buttons.resetInteraction();
    require(!buttons.getCurrentButton(), "Screen interaction reset retained current name");
    buttons.hover(passive, 1);
    buttons.clear();
    buttons.add("passive", {0, 0, 1, 1});
    require(!buttons.getCurrentButton(), "Clear leaked hover identity into a new screen");
}

using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
Surface frame(SDL_Renderer &renderer) {
    Surface raw(SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface); check(bool(raw));
    Surface rgba(SDL_ConvertSurface(raw.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface); check(bool(rgba));
    check(SDL_RenderPresent(&renderer)); return rgba;
}
void pixel(SDL_Surface &surface, int x, int y, Rgb expected) {
    Uint8 r, g, b, a; check(SDL_ReadSurfacePixel(&surface, x, y, &r, &g, &b, &a));
    // Window framebuffer formats differ in readback alpha; opaque drawing preserves RGB.
    if (r != expected.r || g != expected.g || b != expected.b)
        throw std::runtime_error("Pixel " + std::to_string(x) + "," + std::to_string(y) + " in "
            + std::to_string(surface.w) + "x" + std::to_string(surface.h) + ": expected "
            + std::to_string(expected.r) + "," + std::to_string(expected.g) + "," + std::to_string(expected.b)
            + "; got " + std::to_string(r) + "," + std::to_string(g) + "," + std::to_string(b) + "," + std::to_string(a));
}
void pointer(SDL_Renderer &renderer, ButtonManager &buttons, PointerAction action, float x, float y, bool drag = false) {
    constexpr SDL_MouseID testMouse = 0x7ffffffe;
    float wx, wy; check(SDL_RenderCoordinatesToWindow(&renderer, x, y, &wx, &wy));
    SDL_Event event{}; const auto id = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    if (action == PointerAction::Move) {
        event.type = SDL_EVENT_MOUSE_MOTION; event.motion.windowID = id; event.motion.which = testMouse;
        event.motion.x = wx; event.motion.y = wy; event.motion.state = drag ? SDL_BUTTON_LMASK : 0;
    } else {
        event.type = action == PointerAction::Down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.windowID = id; event.button.which = testMouse; event.button.button = SDL_BUTTON_LEFT;
        event.button.x = wx; event.button.y = wy;
    }
    check(SDL_PushEvent(&event)); bool delivered = false;
    while (SDL_PollEvent(&event)) {
        if ((event.type == SDL_EVENT_MOUSE_MOTION && event.motion.which == testMouse)
            || ((event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) && event.button.which == testMouse)) {
            buttons.event(renderer, event); delivered = true;
            require((action == PointerAction::Move ? event.motion.x : event.button.x) == wx, "Adapter mutated caller event");
        }
    }
    require(delivered, "Queued pointer event not dispatched");
}
void run(const std::filesystem::path &root, const IcuData &data, const CatalogSet &catalogs, const std::filesystem::path &fallback) {
    Resources resources; resources.load(root, ResourceVariant::MacOS);
    LoginAssets assets(resources, {Detail::readFile(fallback, Detail::maxResourceBytes)}); assets.loadPointerImages(resources);
    const CatalogLogin scene(data, catalogs, "en", assets.fonts);
    LoginControls controls(data, assets.fonts, catalogs, "en", scene); auto &buttons = controls.buttons;
    require(buttons.drawing().size() == 17, "Base control inventory differs");
    const SdlLifetime sdl; check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite pointer contract", 1024, 768, SDL_WINDOW_RESIZABLE), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    CatalogLoginPreview view(*renderer, assets, scene); MessageBoxView messages(*renderer, assets.fonts, assets.theme);
    view.draw(&buttons); auto normal = frame(*renderer); pixel(*normal, 975, 450, {50, 50, 65});
    pointer(*renderer, buttons, PointerAction::Move, 975, 450); view.draw(&buttons); auto hover = frame(*renderer); pixel(*hover, 975, 450, {210, 30, 40});
    pointer(*renderer, buttons, PointerAction::Down, 975, 450); view.draw(&buttons); auto pressed = frame(*renderer); pixel(*pressed, 975, 450, {20, 220, 50});
    pointer(*renderer, buttons, PointerAction::Move, 975, 560, true);
    require(buttons.state(buttons.get("newgame")) == ButtonState::Pressed && buttons.state(buttons.get("exitgame")) == ButtonState::Highlighted, "Drag stopped hover");
    int activations = 0;
    buttons.get("exitgame")->on(PointerAction::Up, [&](Button &) { ++activations; });
    pointer(*renderer, buttons, PointerAction::Up, 975, 560);
    require(activations == 1 && buttons.state(buttons.get("newgame")) == ButtonState::Normal, "SDL release captured pressed control");
    pointer(*renderer, buttons, PointerAction::Move, 962, 445);
    require(buttons.state(buttons.get("newgame_text")) == ButtonState::Highlighted && buttons.state(buttons.get("newgame")) == ButtonState::Normal, "Label lost overlapping icon hit");
    pointer(*renderer, buttons, PointerAction::Move, 470, 480); view.draw(&buttons); auto field = frame(*renderer); pixel(*field, 461, 479, {0, 255, 128});
    const auto tooltip = buttons.tooltip(); const auto title = catalogs.lookup("en", "org.hackerelite.base:ui.messagebox.close");
    controls.messages.show(title, title, 0);
    pointer(*renderer, buttons, PointerAction::Move, 10, 10); pointer(*renderer, buttons, PointerAction::Up, 975, 560);
    require(buttons.tooltip() == tooltip && buttons.state(buttons.get("userid_name")) == ButtonState::Highlighted && activations == 1, "Modal passive hit changed underlying state");
    view.draw(&buttons); messages.draw(controls.messages); frame(*renderer);
    pointer(*renderer, buttons, PointerAction::Up, 420, 260); require(!controls.messages.visible(), "Shared title dismissal failed");
    controls.messages.show(title, title, 0); buttons.clear();
    require(!controls.messages.visible() && !controls.messages.animating(), "Clear left a live reveal");
    MessageBox replacement(data, buttons, assets.fonts, catalogs, "en", 1024, 768);
    replacement.show(title, title, 0); controls.messages.close(); require(replacement.visible(), "Stale box removed replacement controls");
    buttons.remove("msgbox_text"); replacement.update(51); require(!replacement.animating() && replacement.visible(), "Removed body kept animating"); replacement.close();
    auto hit = buttons.add("logical", {400, 300, 20, 20}); int count = 0;
    hit->on(PointerAction::Up, [&](Button &) { ++count; });
    check(SDL_SetWindowSize(window.get(), 1600, 900)); SDL_PumpEvents();
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    pointer(*renderer, buttons, PointerAction::Up, 405, 305); require(count == 1, "Resized letterbox hit missed");
    SDL_Event other{}; other.type = SDL_EVENT_MOUSE_BUTTON_UP; other.button.windowID = SDL_GetWindowID(window.get()) + 100;
    other.button.button = SDL_BUTTON_LEFT; require(!buttons.event(*renderer, other) && count == 1, "Foreign window dispatched");
    other.button.windowID = SDL_GetWindowID(window.get()); other.button.button = SDL_BUTTON_RIGHT;
    require(!buttons.event(*renderer, other), "Right button dispatched left response");
    auto edge = buttons.add("edge", {0, 0, 1, 768});
    pointer(*renderer, buttons, PointerAction::Move, .5f, 100); pointer(*renderer, buttons, PointerAction::Move, -.25f, 100);
    require(buttons.state(edge) == ButtonState::Normal, "Negative letterbox fraction hit zero");
    const CatalogLogin fallbackScene(data, catalogs, "fr", assets.fonts);
    LoginControls localized(data, assets.fonts, catalogs, "fr", fallbackScene); CatalogLoginPreview localizedView(*renderer, assets, fallbackScene);
    pointer(*renderer, localized.buttons, PointerAction::Move, 975, 450); localizedView.draw(&localized.buttons); frame(*renderer);
    require(localized.buttons.get("newgame_text")->caption == "New User" && localized.buttons.get("newgame_text")->bounds.x == fallbackScene.boxes()[0].bounds.x, "Localized hit region ignored measured layout");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "Control lifetime/order, queued SDL input, state images, shared boxes and localized hit regions passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5) return 2;
        const auto path = [](const char *v) { const std::string_view s(v); return std::filesystem::path(std::u8string(s.begin(), s.end())); };
        dispatch(); hoverIdentity(); const IcuData data(path(argv[2])); const auto catalogs = CatalogSet::load({path(argv[3])}, &data);
        run(path(argv[1]), data, catalogs, path(argv[4])); return 0;
    } catch (const std::exception &error) { std::cerr << "Login pointer: " << error.what() << '\n'; return 1; }
}
