// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "debug/log.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
std::int64_t pixel(SDL_Renderer &renderer, SDL_Point point) {
    const SDL_Rect rect{point.x, point.y, 1, 1};
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
        SDL_RenderReadPixels(&renderer, &rect), SDL_DestroySurface);
    check(bool(pixels));
    Uint8 r, g, b, alpha;
    check(SDL_ReadSurfacePixel(pixels.get(), 0, 0, &r, &g, &b, &alpha));
    return (r << 16) | (g << 8) | b;
}
std::string utf8(const fs::path &path) { const auto bytes = path.u8string(); return {bytes.begin(), bytes.end()}; }
std::unique_ptr<CatalogLoginData> shared(const fs::path &root, const fs::path &data, const fs::path &base,
                                       const fs::path &fallback) {
    std::vector<std::string> args{"test", "--login", "macos", utf8(root), utf8(data), utf8(base),
        "--profiles", utf8(root / "active"), "--retired-profiles", utf8(root / "retired"), "--fallback", utf8(fallback)};
    std::vector<char *> argv; for (auto &arg : args) argv.push_back(arg.data());
    return loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
}
void journey(const fs::path &root, SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &startup,
             bool replaced) {
    LoginScreen screen(window, renderer, startup, 0);
    auto &buttons = screen.controls.buttons;
    SDL_Event focus{};
    focus.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
    focus.window.windowID = SDL_GetWindowID(&window);
    screen.event(focus);
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    const auto point = [](Args args) {
        return SDL_Point{static_cast<int>(std::get<std::int64_t>(args[0])), static_cast<int>(std::get<std::int64_t>(args[1]))};
    };
    const auto key = [&](SDL_Keycode code) {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = SDL_GetWindowID(&window);
        event.key.key = code;
        screen.event(event);
    };
    std::uint32_t clickTime = 0;
    std::string submitted;
    const auto bytes = Detail::readFile(root / "login.lua", 65536);
    ScriptProgram suite(std::string(bytes.begin(), bytes.end()), "login.lua", {
        {"tab", {}, String, [&](Args) {
            key(SDLK_TAB);
            return buttons.highlighted() ? buttons.highlighted()->id() : "";
        }},
        {"help", {Integer}, String, [&](Args a) {
            screen.update(static_cast<std::uint32_t>(std::get<std::int64_t>(a[0])));
            return screen.help.text();
        }},
        {"hit", {Integer, Integer}, String, [&](Args a) {
            const auto button = buttons.findAt(point(a));
            return button ? button->id() : "";
        }},
        {"click", {Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
            const auto p = point(a);
            buttons.pointer(PointerAction::Up, p.x, p.y);
            clickTime = static_cast<std::uint32_t>(SDL_GetTicks());
            return {};
        }},
        {"rows", {String, String, String}, Boolean, [&](Args a) {
            ProfileListing listing;
            for (const auto &name : a) listing.entries.push_back({{}, std::get<std::string>(name)});
            return screen.roster.refresh(std::move(listing));
        }},
        {"name", {String}, Boolean, [&](Args a) {
            return screen.input.replace("userid_name", std::get<std::string>(a[0]));
        }},
        {"read_profile", {String}, String, [&](Args a) {
            screen.loading.load(std::get<std::string>(a[0]), clickTime);
            require(!screen.loading.takeRestoreRequest(), "An invalid profile produced a restore request");
            const auto result = screen.loading.takeResult();
            return result ? onboardingErrorCode(result->error) : "unavailable";
        }},
        {"diagnostic", {}, Boolean, [&](Args) { return !screen.controls.messages.errorReference().empty(); }},
        {"dialog", {}, String, [&](Args) {
            screen.controls.messages.update(clickTime + 100000);
            return std::string(screen.controls.messages.text());
        }},
        {"press", {String}, Nil, [&](Args a) -> ScriptValue {
            const auto &id = std::get<std::string>(a[0]);
            require(bool(buttons.get(id)), "No such control");
            buttons.activate(id);
            return {};
        }},
        {"caption", {String}, String, [&](Args a) {
            const auto button = buttons.get(std::get<std::string>(a[0]));
            require(bool(button), "No such caption");
            return button->caption;
        }},
        {"advance_fields", {Integer}, Boolean, [&](Args a) {
            screen.input.updateCaptions(clickTime + static_cast<std::uint32_t>(std::get<std::int64_t>(a[0])));
            return screen.roster.animating();
        }},
        {"type_text", {String}, Nil, [&](Args a) -> ScriptValue {
            SDL_Event event{};
            event.type = SDL_EVENT_TEXT_INPUT;
            event.text.windowID = SDL_GetWindowID(&window);
            event.text.text = std::get<std::string>(a[0]).c_str();
            screen.event(event);
            return {};
        }},
        {"submitted", {}, String, [&](Args) { return submitted; }},
        {"enter", {}, Nil, [&](Args) -> ScriptValue {
            key(SDLK_RETURN);
            return {};
        }},
        {"take", {}, String, [&](Args) -> std::string {
            const auto action = screen.actions.takeRequest();
            submitted = action ? action->username : "";
            if (!action) return "";
            if (action->destination == LoginDestination::NewUser) return "new-user";
            if (action->destination == LoginDestination::Load) return "restore";
            if (action->destination == LoginDestination::Exit) return "exit";
            return "options";
        }},
        {"set_tooltip", {String}, Nil, [&](Args a) -> ScriptValue {
            buttons.requestTooltip(std::get<std::string>(a[0]), 0);
            return {};
        }},
        {"tooltip", {}, String, [&](Args) { return buttons.tooltip(); }},
        {"failed", {}, Boolean, [&](Args) {
            const bool failed = screen.actions.takeError() || screen.roster.takeError() || screen.loading.takeError();
            require(failed == screen.controls.messages.visible(), "Login error and dialog disagree");
            if (failed) {
                require(!buttons.get("msgbox_yes") && buttons.get("msgbox_title")->caption == "Action failed",
                        "Rejected action published a dialog instead of fixed error feedback");
                screen.controls.messages.close();
            }
            return failed;
        }},
        {"loading", {String}, Nil, [&](Args a) -> ScriptValue {
            const auto list = root / "graphics/loading/filenames.txt";
            const auto &names = std::get<std::string>(a[0]);
            if (names.empty()) {
                fs::remove(list);
            } else {
                std::ofstream out(list, std::ios::binary);
                out << names << '\n';
                out.close();
                require(bool(out), "Could not write fixture image list");
            }
            screen.drawLoading();
            return {};
        }},
        {"draw", {}, Nil, [&](Args) -> ScriptValue {
            screen.draw(0);
            return {};
        }},
        {"pixel", {Integer, Integer}, Integer, [&](Args a) { return pixel(renderer, point(a)); }},
    });
    const std::array<ScriptValue, 2> args{replaced, startup.retirement.has_value()};
    std::get<std::monostate>(suite.invoke("run", args));
}

void frontendJourney(const fs::path &root, SDL_Window &window, SDL_Renderer &renderer, CatalogLoginData &startup,
                     const char *entry) {
    const auto &pack = startup.developmentPacks.back();
    const auto source = pack / "src/ui/screens/login.lua";
    const auto frontendScripts = pack / "src/app/frontend";
    const auto policy = frontendScripts / "input.lua";
    Frontend frontend(window, renderer, startup, 0);
    const auto windowId = SDL_GetWindowID(&window);
    std::uint32_t now = 0;
    std::shared_ptr<Button> remembered;
    const auto button = [&](std::string_view id) {
        const auto &buttons = frontend.menu() ? frontend.menu()->buttons : frontend.login()->controls.buttons;
        auto control = buttons.get(id);
        require(bool(control), "Login journey control missing");
        return control;
    };
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    const auto text = [](Args a) -> const std::string & { return std::get<std::string>(a[0]); };
    const auto bytes = Detail::readFile(root / "login.lua", 65536);
    ScriptProgram suite(std::string(bytes.begin(), bytes.end()), "login.lua", {
        {"key", {String}, Nil, [&](Args a) -> ScriptValue {
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.windowID = windowId;
            event.key.key = SDL_GetKeyFromName(text(a).c_str());
            frontend.event(event, ++now);
            return {};
        }},
        {"type_text", {String}, Nil, [&](Args a) -> ScriptValue {
            SDL_Event event{};
            event.type = SDL_EVENT_TEXT_INPUT;
            event.text.windowID = windowId;
            event.text.text = text(a).c_str();
            frontend.event(event, ++now);
            return {};
        }},
        {"mouse", {String, Boolean}, Nil, [&](Args a) -> ScriptValue {
            const auto control = button(text(a));
            SDL_Event event{};
            event.type = std::get<bool>(a[1]) ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
            event.button.windowID = windowId;
            event.button.button = SDL_BUTTON_LEFT;
            check(SDL_RenderCoordinatesToWindow(&renderer, control->bounds.x + 1.f, control->bounds.y + 1.f,
                                                &event.button.x, &event.button.y));
            frontend.event(event, ++now);
            return {};
        }},
        {"window_focus", {Boolean}, Nil, [&](Args a) -> ScriptValue {
            SDL_Event event{};
            event.type = std::get<bool>(a[0]) ? SDL_EVENT_WINDOW_FOCUS_GAINED : SDL_EVENT_WINDOW_FOCUS_LOST;
            event.window.windowID = windowId;
            frontend.event(event, now);
            return {};
        }},
        {"compose", {String}, Nil, [&](Args a) -> ScriptValue {
            SDL_Event event{};
            event.type = SDL_EVENT_TEXT_EDITING;
            event.edit.windowID = windowId;
            event.edit.text = text(a).c_str();
            frontend.event(event, now);
            return {};
        }},
        {"remember", {String}, Nil, [&](Args a) -> ScriptValue { remembered = button(text(a)); return {}; }},
        {"same", {String}, Boolean, [&](Args a) { return button(text(a)) == remembered; }},
        {"caption", {String}, String, [&](Args a) { return button(text(a))->caption; }},
        {"tooltip", {String}, String, [&](Args a) { return button(text(a))->tooltip; }},
        {"x", {String}, Integer, [&](Args a) -> std::int64_t { return button(text(a))->bounds.x; }},
        {"highlight", {String}, Nil, [&](Args a) -> ScriptValue {
            frontend.login()->controls.buttons.highlight(button(text(a)));
            return {};
        }},
        {"focus", {}, String, [&](Args) -> std::string {
            const auto focused = frontend.login()->controls.buttons.highlighted();
            return focused ? focused->id() : "";
        }},
        {"text_active", {}, Boolean, [&](Args) { return SDL_TextInputActive(&window); }},
        {"dialog", {}, Boolean, [&](Args) { return frontend.login()->controls.messages.visible(); }},
        {"closed", {}, Boolean, [&](Args) { return frontend.closeRequested(); }},
        {"screen", {}, String, [&](Args) -> std::string {
            if (frontend.menu()) return std::string(frontend.menu()->form.operation());
            return frontend.login() ? "login" : "";
        }},
        {"wait_timeout", {}, Integer, [&](Args) -> ScriptValue {
            return std::int64_t(frontend.waitTimeout(now).value_or(-1));
        }},
        {"redraw", {}, Boolean, [&](Args) { return frontend.redrawOnTimeout(); }},
        {"caret_visible", {}, Boolean, [&](Args) {
            return frontend.login()->controls.buttons.caretPhase().value();
        }},
        {"take_redraw", {}, Boolean, [&](Args) { return frontend.takeRedrawRequest(); }},
        {"advance", {Integer}, Nil, [&](Args a) -> ScriptValue {
            now += static_cast<std::uint32_t>(std::get<std::int64_t>(a[0]));
            frontend.update(now);
            return {};
        }},
        {"edit_update", {String}, Nil, [&](Args a) -> ScriptValue {
            std::ofstream script(frontendScripts / "update.lua");
            require(bool(script << text(a)), "Could not write the frontend update fixture");
            return {};
        }},
        {"quit", {}, Nil, [&](Args) -> ScriptValue {
            SDL_Event event{};
            event.type = SDL_EVENT_QUIT;
            frontend.event(event, now);
            return {};
        }},
        {"edit_wake", {String}, Nil, [&](Args a) -> ScriptValue {
            std::ofstream script(frontendScripts / "wake.lua");
            require(bool(script << text(a)), "Could not write the frontend wake fixture");
            return {};
        }},
        {"edit_caret_phase", {String}, Nil, [&](Args a) -> ScriptValue {
            std::ofstream script(frontendScripts / "caret_phase.lua");
            require(bool(script << text(a)), "Could not write the caret phase fixture");
            return {};
        }},
        {"has_caret_phase", {}, Boolean, [&](Args) {
            return frontend.login()->controls.buttons.caretPhase().has_value();
        }},
        {"edit_caret", {String}, Nil, [&](Args a) -> ScriptValue {
            std::ofstream script(frontendScripts / "caret.lua");
            require(bool(script << text(a)), "Could not write the caret fixture");
            return {};
        }},
        {"tick", {}, Nil, [&](Args) -> ScriptValue {
            std::cerr << "Login fixture tick begin\n";
            frontend.update(++now);
            std::cerr << "Login fixture tick end\n";
            return {};
        }},
        {"edit", {}, Nil, [&](Args) -> ScriptValue {
            fs::copy_file(root / "reload-layout.lua", source, fs::copy_options::overwrite_existing);
            fs::copy_file(root / "reload-catalog.json", pack / "locales/en.json", fs::copy_options::overwrite_existing);
            fs::copy_file(root / "reload-input.lua", policy, fs::copy_options::overwrite_existing);
            for (const std::string name : {"update.lua", "wake.lua", "redraw.lua"})
                fs::copy_file(root / ("reload-" + name), frontendScripts / name, fs::copy_options::overwrite_existing);
            return {};
        }},
        {"add_profile", {}, Nil, [&](Args) -> ScriptValue {
            std::ofstream(root / "active/Aaron.usr") << "another fixture profile";
            return {};
        }},
        {"row_pixel", {String, Integer, Integer}, Integer, [&](Args a) {
            const auto bounds = button(text(a))->bounds;
            frontend.draw(0);
            return pixel(renderer, {bounds.x + static_cast<int>(std::get<std::int64_t>(a[1])),
                                    bounds.y + static_cast<int>(std::get<std::int64_t>(a[2]))});
        }},
        {"break_layout", {}, Nil, [&](Args) -> ScriptValue {
            fs::copy_file(root / "reject-style.lua", source, fs::copy_options::overwrite_existing);
            return {};
        }},
        {"edit_login_layout", {String, String}, Nil, [&](Args a) -> ScriptValue {
            const auto bytes = Detail::readFile(root / "original-login.lua", Detail::maxResourceBytes);
            std::string layout(bytes.begin(), bytes.end());
            const auto &before = std::get<std::string>(a[0]);
            const auto &after = std::get<std::string>(a[1]);
            const auto start = layout.find(before);
            require(!before.empty() && start != std::string::npos &&
                        layout.find(before, start + before.size()) == std::string::npos,
                    "Expected one match in the original Login layout");
            layout.replace(start, before.size(), after);
            std::ofstream script(source);
            require(bool(script << layout), "Could not write the Login layout");
            return {};
        }},
        {"break_input", {}, Nil, [&](Args) -> ScriptValue {
            fs::copy_file(root / "reload-layout.lua", source, fs::copy_options::overwrite_existing);
            fs::copy_file(root / "reject-input.lua", policy, fs::copy_options::overwrite_existing);
            return {};
        }},
        {"edit_foreground", {String}, Nil, [&](Args a) -> ScriptValue {
            std::ofstream script(frontendScripts / "foreground.lua");
            require(bool(script << text(a)), "Could not write the foreground fixture");
            return {};
        }},
        {"break_timing", {}, Nil, [&](Args) -> ScriptValue {
            fs::copy_file(root / "alternate-input.lua", policy, fs::copy_options::overwrite_existing);
            fs::copy_file(root / "alternate-wake.lua", frontendScripts / "wake.lua", fs::copy_options::overwrite_existing);
            fs::copy_file(root / "reject-redraw.lua", frontendScripts / "redraw.lua", fs::copy_options::overwrite_existing);
            return {};
        }},
    });
    std::get<std::monostate>(suite.invoke(entry));
}

void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &fallback) {
    auto startup = shared(root, data, base, fallback);
    const auto bytes = Detail::readFile(root / "active/Agent.usr", 1024);
    const SdlLifetime sdl; check(SDL_SetHint(SDL_HINT_IME_IMPLEMENTED_UI, "composition")); check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite screen lifetime", 1024, 768, 0), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    SDL_Event focus{}; focus.type = SDL_EVENT_WINDOW_FOCUS_GAINED; focus.window.windowID = SDL_GetWindowID(window.get());
    const auto focusName = [&](LoginScreen &screen) {
        screen.input.event(focus);
        SDL_Event tab{}; tab.type = SDL_EVENT_KEY_DOWN; tab.key.windowID = SDL_GetWindowID(window.get()); tab.key.key = SDLK_TAB;
        screen.input.event(tab);
    };
    auto screen = std::make_unique<LoginScreen>(*window, *renderer, *startup, 100);
    focusName(*screen); require(SDL_TextInputActive(window.get()), "Input did not start for the active screen");
    require(screen->controls.buttons.get("username 0") && screen->help.active(), "Screen omitted roster or selected help");
    require(screen->input.replace("userid_name", "Agent"), "Could not set disposable agent");
    screen->controls.buttons.activate("retireagent");
    require(screen->controls.messages.visible() && screen->controls.buttons.get("msgbox_yes"), "Retirement confirmation did not open");
    auto oldName = screen->controls.buttons.get("userid_name"), oldRow = screen->controls.buttons.get("username 0");
    std::weak_ptr<Button> oldYes = screen->controls.buttons.get("msgbox_yes");
    auto fields = screen->input.animateFields("Scheduled", "Pending", 100, 1000);
    screen->controls.buttons.activate("newgame");
    require(screen->actions.takeRequest()->destination == LoginDestination::NewUser, "Selected New User request did not belong to the screen");
    screen->controls.buttons.activate("exitgame");
    screen->controls.buttons.requestTooltip("pending tooltip", 1000);
    require(fields->active() && screen->help.active() && screen->controls.buttons.tooltipAnimating(), "Teardown fixture had no pending animation");
    screen->update(1010); screen->draw(0); check(SDL_RenderPresent(renderer.get()));
    screen.reset();
    require(!SDL_TextInputActive(window.get()) && !fields->active() && oldYes.expired(), "Screen teardown retained input, animation or dialog controls");
    require(Detail::readFile(root / "active/Agent.usr", 1024) == bytes && fs::is_empty(root / "retired"), "Destroying a pending confirmation retired data");
    { std::ofstream added(root / "active/Second.usr", std::ios::binary); added << "second profile"; }
    screen = std::make_unique<LoginScreen>(*window, *renderer, *startup, 2000);
    auto newName = screen->controls.buttons.get("userid_name");
    require(newName != oldName && newName->caption.empty() && screen->controls.buttons.get("userid_code")->caption.empty(), "A replacement screen retained old fields");
    require(!screen->controls.messages.visible() && screen->controls.buttons.tooltip().empty() && screen->controls.buttons.get("username 1"), "Replacement reused old UI state or a stale roster");
    require(!screen->actions.takeRequest(), "Replacement reused an old pending request or VM");
    screen->controls.buttons.remove(oldRow); require(bool(screen->controls.buttons.get("username 0")), "Old row identity removed a new registration");
    fields->cancel(); fields.reset(); screen->update(10000);
    require(newName->caption.empty(), "Old animation changed the replacement screen");
    focusName(*screen); require(SDL_TextInputActive(window.get()), "Replacement did not acquire text input");
    Resources badResources; badResources.load(root, ResourceVariant::MacOS);
    auto badAssets = std::make_unique<LoginAssets>(badResources,
        std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback, Detail::maxResourceBytes)});
    CatalogLoginData bad{startup->data,
        std::make_unique<const ContentSet>(ContentSet::load({root / "bad"}, &startup->data)),
        std::move(badAssets), "en", false, {}, {}, {}, {}};
    bool rejected = false;
    try { LoginScreen incomplete(*window, *renderer, bad, 11000); }
    catch (const std::exception &error) { rejected = std::string_view(error.what()).find("ui.action.failed.title") != std::string_view::npos; }
    require(rejected && SDL_TextInputActive(window.get()) && !screen->controls.messages.visible(), "Failed construction damaged the current screen");
    bad.content = std::make_unique<ContentSet>(ContentSet::load({base, root / "broken-lobby"}, &startup->data));
    for (bool localized : {false, true}) {
        bad.localized = localized;
        const auto expected = localized ? "Invalid login action binding" : "Invalid or duplicate login area";
        rejected = false;
        try { LoginScreen invalid(*window, *renderer, bad, 11000); }
        catch (const std::exception &error) {
            rejected = std::string_view(error.what()).find(expected) != std::string_view::npos;
        }
        require(rejected && SDL_TextInputActive(window.get()) && !screen->controls.messages.visible(),
                "Reserved control accepted or previous login damaged");
    }
    screen->controls.buttons.activate("userid_proceed");
    require(screen->actions.takeRequest()->destination == LoginDestination::Load, "Current screen callbacks failed after rejected construction");
    screen->draw(0); check(SDL_RenderPresent(renderer.get())); screen.reset();
    require(!SDL_TextInputActive(window.get()), "Final screen retained text input");
    for (unsigned i = 0; i < 3; ++i) {
        LoginScreen repeated(*window, *renderer, *startup, 12000 + i); repeated.update(13000 + i);
        repeated.draw(0); check(SDL_RenderPresent(renderer.get()));
    }
    require(Detail::readFile(root / "active/Agent.usr", 1024) == bytes && fs::is_empty(root / "retired"), "Screen recreation changed disposable profiles");
    const auto storage = startup->retirement;
    startup->retirement.reset();
    journey(root, *window, *renderer, *startup, false);
    startup->retirement = storage;
    journey(root, *window, *renderer, *startup, false);
    const auto identity = startup->content->sha256();
    startup->content = std::make_unique<ContentSet>(ContentSet::load({base, root / "lobby"}, &startup->data));
    require(startup->content->sha256() == identity, "Replacing login affected gameplay identity");
    journey(root, *window, *renderer, *startup, true);
    startup->retirement.reset();
    journey(root, *window, *renderer, *startup, true);
    require(Detail::readFile(root / "active/Agent.usr", 1024) == bytes && fs::is_empty(root / "retired"),
            "A suppressed, invalid or dismissed prompt changed profile files");
    startup->content = std::make_unique<ContentSet>(ContentSet::load({base}, &startup->data));
    startup->developmentPacks = {base, root / "lobby"};
    frontendJourney(root, *window, *renderer, *startup, "standalone");
    startup->developmentPacks = {root / "foreground-dev"};
    frontendJourney(root, *window, *renderer, *startup, "foreground_reload");
    startup->developmentPacks = {root / "return-dev"};
    frontendJourney(root, *window, *renderer, *startup, "key_policy");
    startup->developmentPacks = {root / "caret-dev"};
    auto preferences = std::move(startup->preferences);
    const auto silentPreferences = root / "caret-preferences";
    fs::create_directory(silentPreferences);
    startup->preferences.emplace(silentPreferences);
    startup->preferences->setFirstTime(false);
    startup->preferences->setAudio(AudioPreferences{.musicEnabled = false});
    frontendJourney(root, *window, *renderer, *startup, "caret");
    startup->developmentPacks = {root / "caret-wake-dev"};
    frontendJourney(root, *window, *renderer, *startup, "caret_wake");
    startup->preferences = std::move(preferences);
    startup->developmentPacks = {root / "login-dev"};
    frontendJourney(root, *window, *renderer, *startup, "reload");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "Screen teardown, fresh recreation, cancelled work and failed-construction preservation passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5) return 2;
        Debug::configure({1, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Scripts)});
        const auto path = [](const char *v) { const std::string_view text(v); return fs::path(std::u8string(text.begin(), text.end())); };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4])); return 0;
    } catch (const std::exception &error) { std::cerr << "Login screen: " << error.what() << '\n'; return 1; }
}
