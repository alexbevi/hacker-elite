// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_controls.h"
#include "ui/login_roster.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <cstring>
#include <iostream>

namespace {
using namespace HackerElite;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
template<class F> void rejects(F action, std::string_view needle) {
    try { action(); } catch (const std::exception &error) { if (std::string_view(error.what()).find(needle) != std::string_view::npos) return; throw; }
    throw std::runtime_error("Expected roster failure");
}
ProfileListing listing(std::initializer_list<std::string> names) {
    ProfileListing result;
    for (const auto &name : names) {
        const std::string filename = name + (result.entries.size() == 3 ? ".usr.bak" : ".usr");
        result.entries.push_back({std::filesystem::path(std::u8string(filename.begin(), filename.end())), name});
    }
    return result;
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
void release(LoginInput &input, SDL_Renderer &renderer, const SDL_Rect &bounds) {
    SDL_Event event{}; event.type = SDL_EVENT_MOUSE_BUTTON_UP; event.button.button = SDL_BUTTON_LEFT;
    event.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    check(SDL_RenderCoordinatesToWindow(&renderer, bounds.x + bounds.w / 2.0f, bounds.y + bounds.h / 2.0f, &event.button.x, &event.button.y));
    check(SDL_PushEvent(&event)); bool delivered = false;
    while (SDL_PollEvent(&event)) if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) { input.event(event); delivered = true; }
    require(delivered, "Queued roster release was not delivered");
}
void finish(LoginInput &input) { input.updateCaptions(static_cast<std::uint32_t>(SDL_GetTicks()) + 10000); }
void run(const std::filesystem::path &root, const IcuData &data, const std::filesystem::path &base,
         const std::filesystem::path &fallback) {
    Resources resources; resources.load(root, ResourceVariant::MacOS);
    LoginAssets assets(resources, {Detail::readFile(fallback, Detail::maxResourceBytes),
        Detail::readFile(fallback.parent_path() / "fallback.ttf", Detail::maxResourceBytes)});
    const auto content = ContentSet::load({base}, &data);
    std::string observedName, observedCode; std::int64_t pace = -1;
    auto policy = content.activate("org.hackerelite.base:login.select-agent", {{"animate_fields", {ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
        [&](std::span<const ScriptValue> args) -> ScriptValue { observedName = std::get<std::string>(args[0]); observedCode = std::get<std::string>(args[1]); pace = std::get<std::int64_t>(args[2]); return {}; }}});
    const std::array<ScriptValue, 1> arguments{std::string("Agent")}; policy->invoke("select", arguments);
    require(observedName == "Agent" && observedCode == "PASSWORD" && pace == 50, "Base rule lost its recovered Name/PASSWORD/pace policy");
    const CatalogLogin scene(data, content.catalogs(), "en", assets.fonts);
    LoginControls controls(data, assets.fonts, content.catalogs(), "en", scene); auto &buttons = controls.buttons;
    const SdlLifetime sdl; check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite roster", 1024, 768, 0), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    LoginInput input(*window, *renderer, data, assets.fonts, buttons, controls.messages, content.catalogs(), assets.theme, "en", true);
    CatalogLoginPreview view(*renderer, assets, scene); LoginRosterView rows(*renderer, assets.fonts, assets.theme); MessageBoxView messages(*renderer, assets.fonts, assets.theme);
    view.draw(&buttons); input.draw(100); auto empty = frame(*renderer);
    auto make = [&](const ContentSet &selected, ProfileListing entries, ScriptCancellation cancellation = {}) {
        return std::make_unique<LoginRoster>(data, assets.fonts, selected, "en", buttons, controls.messages, input, std::move(entries), true, std::move(cancellation));
    };
    auto roster = make(content, listing({"Z", "", "Dup", "Dup", "A\u0301V"}));
    require(roster->provider() == "org.hackerelite.base:login.select-agent" && !roster->takeError(), "Base selection bypassed ContentSet");
    for (int i = 0; i < 5; ++i) {
        const auto button = buttons.get("username " + std::to_string(i));
        require(button && button->bounds.x == 56 && button->bounds.y == 480 + i * 18 && button->bounds.w == 272 && button->bounds.h == 15, "Roster geometry/order changed");
        require(button->tooltip == "Log in as this Agent" && !buttons.editable(button->id()), "Row tooltip/editability changed");
    }
    require(buttons.get("username 1")->caption.empty() && buttons.get("username 2")->caption == "Dup" && buttons.get("username 3")->caption == "Dup", "Empty/duplicate rows were filtered");
    auto draw = [&] { view.draw(&buttons); rows.draw(*roster); input.draw(100); messages.draw(controls.messages); return frame(*renderer); };
    auto normal = draw(); const auto first = buttons.get("username 0")->bounds;
    require(!same(*empty, *normal, first), "Roster text did not reach the window");
    buttons.pointer(PointerAction::Move, first.x + 1, first.y + 1); auto hover = draw();
    require(!same(*normal, *hover, first), "TextBorder hover feedback was not drawn");
    const SDL_Rect partial{first.x, first.y, 10, first.h}; check(SDL_SetRenderClipRect(renderer.get(), &partial)); rows.draw(*roster);
    SDL_Rect restored{}; check(SDL_GetRenderClipRect(renderer.get(), &restored));
    require(SDL_RenderClipEnabled(renderer.get()) && restored.x == partial.x && restored.y == partial.y && restored.w == partial.w && restored.h == partial.h, "Roster drawing leaked clipping state");
    check(SDL_SetRenderClipRect(renderer.get(), nullptr));
    require(input.replace("userid_name", "old") && input.replace("userid_code", "old"), "Field setup failed");
    const auto focus = buttons.highlighted(); release(input, *renderer, first);
    require(roster->animating() && buttons.get("userid_name")->caption == "old" && buttons.highlighted() == focus, "Row click assigned Name immediately or forced focus");
    finish(input); require(buttons.get("userid_name")->caption == "Z" && buttons.get("userid_code")->caption == "PASSWORD" && !roster->animating(), "Default row did not animate recovered fields");
    controls.messages.show(content.catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"), content.catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), static_cast<std::uint32_t>(SDL_GetTicks()));
    input.replace("userid_name", "blocked"); release(input, *renderer, buttons.get("username 4")->bounds); finish(input);
    require(buttons.get("userid_name")->caption == "blocked", "Message-box mouse blocking was bypassed"); controls.messages.close();
    release(input, *renderer, buttons.get("username 1")->bounds); finish(input);
    require(buttons.get("userid_name")->caption == "blocked", "Empty row target erased the current Name");
    ProfileListing longListing;
    for (int i = 0; i < 20; ++i) longListing.entries.push_back({"Agent" + std::to_string(i) + ".usr", "Agent" + std::to_string(i)});
    roster->refresh(std::move(longListing));
    check(SDL_SetWindowSize(window.get(), 1024, 1024));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto visible = buttons.get("username 0"), invisible = buttons.get("username 19");
    buttons.pointer(PointerAction::Down, visible->bounds.x + 1, visible->bounds.y + 1);
    release(input, *renderer, invisible->bounds);
    require(!roster->animating() && buttons.get("userid_name")->caption == "blocked"
        && buttons.state(visible) != ButtonState::Pressed, "Letterbox release selected an invisible row or retained pressed state");
    buttons.pointer(PointerAction::Move, visible->bounds.x + 1, visible->bounds.y + 1);
    SDL_Event motion{}; motion.type = SDL_EVENT_MOUSE_MOTION; motion.motion.windowID = SDL_GetWindowID(window.get());
    check(SDL_RenderCoordinatesToWindow(renderer.get(), invisible->bounds.x + 1.0f, invisible->bounds.y + 1.0f, &motion.motion.x, &motion.motion.y));
    require(!buttons.event(*renderer, motion) && !buttons.highlighted() && buttons.tooltip().empty(), "Letterbox motion retained hover or tooltip state");
    release(input, *renderer, visible->bounds); finish(input);
    require(buttons.get("userid_name")->caption == "Agent0", "Canvas boundary rejected a visible row");
    check(SDL_SetWindowSize(window.get(), 1024, 768));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED));
    roster->refresh(listing({"Z", "", "Dup", "Dup", "A\u0301V"}));
    auto original = buttons.get("username 0");
    for (const auto directory : {"module", "missing-feature"}) {
        const auto selected = ContentSet::load({base, root / directory}, &data);
        rejects([&] { make(selected, listing({"new"})); }, directory == std::string_view("module") ? "exported invocation" : "login-roster-v1");
        require(buttons.get("username 0") == original, "Failed provider construction replaced live rows");
    }
    require(!roster->refresh({{}, std::make_error_code(std::errc::permission_denied)}) && !buttons.get("username 0") && controls.messages.visible() && roster->takeError(), "Scan error was presented as an empty successful roster");
    controls.messages.close();
    auto invalid = listing({"valid", "bad"}); invalid.entries[1].name = "\xff";
    require(!roster->refresh(std::move(invalid)) && !buttons.get("username 0") && controls.messages.visible(), "Invalid UTF-8 was silently renamed/omitted or left partial rows"); controls.messages.close(); roster->takeError();
    require(!roster->refresh(listing({"valid", "\U0010ffff"})) && !buttons.get("username 0") && controls.messages.visible(), "Missing glyph was silently replaced/omitted or left partial rows"); controls.messages.close(); roster->takeError();
    require(roster->refresh(listing({"fresh"})) && buttons.get("username 0")->caption == "fresh" && !buttons.get("username 1"), "Refresh kept historical registrations");
    auto cancellation = std::make_shared<std::atomic_bool>(true);
    rejects([&] { make(content, listing({"cancelled"}), cancellation); }, "cancelled");
    require(buttons.get("username 0")->caption == "fresh", "Pre-cancelled context replaced rows");

    const auto silent = ContentSet::load({base, root / "silent"}, &data);
    auto quiet = make(silent, listing({"Agent"})); roster.reset();
    input.replace("userid_name", "unchanged"); buttons.activate("username 0"); finish(input);
    require(buttons.get("userid_name")->caption == "unchanged" && !quiet->animating(), "Custom suppression fell back to base");
    const auto custom = ContentSet::load({base, root / "custom"}, &data); std::filesystem::remove_all(root / "custom/scripts");
    roster = make(custom, listing({"Agent"})); quiet.reset();
    buttons.activate("username 0"); controls.messages.update(static_cast<std::uint32_t>(SDL_GetTicks()) + 10000);
    require(controls.messages.text() == "A\u0301V" && !roster->animating(), "Custom selection message bypassed its scoped catalog"); draw(); controls.messages.close();
    roster->refresh(listing({"Next"})); buttons.activate("username 0"); finish(input);
    require(buttons.get("userid_name")->caption == "Next-custom" && buttons.get("userid_code")->caption == "CUSTOM", "Refresh lost selected Lua state/custom policy");
    for (const auto &[directory, diagnostic] : std::vector<std::pair<std::string, std::string>>{
        {"after-fields", "after fields"}, {"after-message", "after message"}, {"duplicate", "at most one"}, {"wrong-result", "result"},
        {"bad-field", "control"}, {"bad-pace", "pace"}, {"foreign", "undeclared catalog namespace"}, {"loop", "instruction"}}) {
        const auto selected = ContentSet::load({base, root / directory}, &data); auto next = make(selected, listing({"Agent"})); roster.reset(); roster = std::move(next);
        input.replace("userid_name", "before"); input.replace("userid_code", "before"); buttons.activate("username 0"); auto error = roster->takeError(); finish(input);
        require(error && error->find(diagnostic) != std::string::npos && !roster->animating() && buttons.get("userid_name")->caption == "before" && buttons.get("userid_code")->caption == "before", "Failed selection published fields/lost its diagnostic");
        require(controls.messages.visible() && buttons.get("msgbox_title")->caption == "Action failed", "Script failure used selected text/diagnostic as engine feedback");
        controls.messages.close(); buttons.activate("username 0");
        require(!roster->takeError() && !controls.messages.visible(), "Failed provider reactivated or fell back");
    }
    const auto retained = ContentSet::load({base, root / "retained"}, &data);
    auto next = make(retained, listing({"Agent", "Second"})); roster.reset(); roster = std::move(next);
    buttons.activate("username 0"); buttons.activate("username 1");
    require(roster->animating() && !roster->takeError(), "Suppression erased an earlier committed animation");
    buttons.activate("username 1"); const auto laterError = roster->takeError(); finish(input);
    require(laterError && laterError->find("later call") != std::string::npos
            && buttons.get("userid_name")->caption == "Agent" && buttons.get("userid_code")->caption == "CUSTOM", "Failed call erased/replaced an earlier committed animation");
    controls.messages.close();
    next = make(content, listing({"Agent"})); roster.reset(); roster = std::move(next);
    buttons.activate("username 0"); require(roster->animating(), "Default guard was not retained");
    const auto saved = buttons.get("userid_name")->caption; roster.reset(); finish(input);
    require(buttons.get("userid_name")->caption == saved && !buttons.get("username 0"), "Owner teardown left animation/rows active");
    cancellation->store(false); roster = make(content, listing({"Agent"}), cancellation); cancellation->store(true);
    buttons.activate("username 0"); require(!roster->takeError() && !roster->animating() && !controls.messages.visible(), "Runtime cancellation published UI/error work"); roster.reset();

    const CatalogLogin pseudo(data, content.catalogs(), "en-xa", assets.fonts);
    LoginControls localized(data, assets.fonts, content.catalogs(), "en-xa", pseudo);
    LoginInput localInput(*window, *renderer, data, assets.fonts, localized.buttons, localized.messages, content.catalogs(), assets.theme, "en-xa", false);
    CatalogLoginPreview localView(*renderer, assets, pseudo); localView.draw(&localized.buttons); auto before = frame(*renderer);
    LoginRoster localRoster(data, assets.fonts, content, "en-xa", localized.buttons, localized.messages, localInput, listing({"A\u0301V", "\u0628\u0628\u0628"}), false);
    if (auto error = localRoster.takeError()) throw std::runtime_error("Localized roster preparation: " + *error);
    localView.draw(&localized.buttons); rows.draw(localRoster); auto after = frame(*renderer);
    require(!same(*before, *after, {296, 498, 32, 15}), "RTL row was not placed at its start edge");
    release(localInput, *renderer, localized.buttons.get("username 1")->bounds); finish(localInput);
    require(localized.buttons.get("userid_name")->caption == "\u0628\u0628\u0628", "Localized row name was normalized/transliterated");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "Ordered roster, selected Lua/strings, guarded fields, refresh and failure contracts passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5) return 2;
        const auto path = [](const char *v) { const std::string_view s(v); return std::filesystem::path(std::u8string(s.begin(), s.end())); };
        const IcuData data(path(argv[2])); run(path(argv[1]), data, path(argv[3]), path(argv[4])); return 0;
    } catch (const std::exception &error) { std::cerr << "Roster: " << error.what() << '\n'; return 1; }
}
