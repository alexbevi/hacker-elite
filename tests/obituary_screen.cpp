// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "content/sha256.h"
#include "game/session_creation.h"
#include "game/terminal_session.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *reason) {
    if (!value)
        throw std::runtime_error(reason);
}
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
std::string path(const fs::path &value) {
    const auto u = value.u8string();
    return {u.begin(), u.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files result;
    for (const auto &entry : fs::directory_iterator(root))
        result[entry.path().filename()] = {Detail::readFile(entry.path(), 4 * 1024 * 1024), entry.last_write_time()};
    return result;
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &fallback) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Sdl {
        ~Sdl() { SDL_Quit(); }
    } sdl;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Frozen obituary", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    const auto sharedData = [&] {
        std::vector<std::string> args{"test",       "--login",     "macos",      path(root),
                                      path(data),   path(base),    "--profiles", path(root / "active"),
                                      "--fallback", path(fallback)};
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(int(argv.size()), argv.data(), 1);
        return shared;
    };
    auto shared = sharedData();
    OnboardingProfile profile{{"Frozen", "terminal-private-key"},
                              {3, true},
                              OnboardingProfile::Stage::GatewaySelected,
                              captureOnboardingIdentity(*shared->content)};
    require(shared->onboarding->create(profile).succeeded(), "Checkpoint creation failed");
    require(shared->onboarding->complete(profile).succeeded(), "Checkpoint completion failed");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;
    require(!prepareTerminalSession(*shared->sessions, *shared->content, profile), "Absent slot became a report");
    auto state =
        createSession(*shared->content, profile, loadSessionMask(*shared->content, *shared->resources, true), SessionRandom(12345));
    shared->sessions->save(state, *shared->content);
    require(!prepareTerminalSession(*shared->sessions, *shared->content, profile), "Live slot became a report");
    const SessionObituary frozen{
        "Zoë O'Connor",
        state.date,
        {"hacker-elite:session.initialize", "hacker-elite:session.mail.welcome.subject", {}},
        -2147483647,
        16,
        10,
        -1,
        -2,
        31,
        7,
        -123456,
        false,
        false};
    state.obituary = frozen;
    state.account.balance = 123;
    state.uplinkRating = 1;
    state.neuromancerRating = 5;
    shared->sessions->save(state, *shared->content);
    const auto saved = snapshot(root / "active");
    auto opening = prepareTerminalSession(*shared->sessions, *shared->content, profile);
    require(opening && opening->obituary() == frozen, "Report did not capture frozen statistics");
    opening->verifyCurrent(*shared->content);
    auto originalContent = std::move(shared->content);
    shared->content =
        std::make_unique<const ContentSet>(ContentSet::load({base, root / "failed-rules"}, &shared->data));
    auto *changed = shared.get();
    require(changed->content->sha256() != originalContent->sha256(), "Replacement did not change gameplay");
    auto replaced = prepareTerminalSession(*changed->sessions, *changed->content, profile);
    require(replaced && replaced->obituary() == frozen, "Replacement evaluated or changed frozen report");
    replaced->verifyCurrent(*changed->content);
    bool failed = false;
    try {
        opening->verifyCurrent(*changed->content);
    } catch (const std::logic_error &) {
        failed = true;
    }
    require(failed, "Publication accepted different preparation content");
    // Live gameplay publication remains forbidden for terminal profiles.
    failed = false;
    try {
        auto live = prepareSession(*shared->sessions, *originalContent, profile, {});
    } catch (const std::runtime_error &) {
        failed = true;
    }
    require(failed, "Terminal report created a gameplay opening");
    const auto proceed = [&](Frontend &frontend) {
        require(frontend.login(), "Login not retained");
        require(frontend.login()->input.replace("userid_name", "Frozen") &&
                    frontend.login()->input.replace("userid_code", "irrelevant"),
                "Could not fill login");
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.key = SDLK_RETURN;
        event.key.windowID = SDL_GetWindowID(window.get());
        frontend.event(event, 100);
    };
    const auto send = [&](Frontend &frontend, const SDL_Rect &bounds, SDL_EventType type, std::uint32_t now) {
        SDL_Event event{};
        event.type = type;
        float x, y;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), float(bounds.x + 1), float(bounds.y + 1), &x, &y));
        if (type == SDL_EVENT_MOUSE_MOTION) {
            event.motion.windowID = SDL_GetWindowID(window.get());
            event.motion.x = x;
            event.motion.y = y;
        } else {
            event.button.windowID = SDL_GetWindowID(window.get());
            event.button.button = SDL_BUTTON_LEFT;
            event.button.x = x;
            event.button.y = y;
        }
        frontend.event(event, now);
    };
    const auto pixels = [&](Frontend &frontend, SDL_Rect bounds) {
        frontend.draw(0);
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(), &bounds),
                                                                          SDL_DestroySurface);
        check(bool(image));
        const auto *bytes = static_cast<const std::uint8_t *>(image->pixels);
        return std::vector<std::uint8_t>(bytes, bytes + image->pitch * image->h);
    };
    const auto reload = [&](Frontend &frontend, std::uint32_t now) {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = SDL_GetWindowID(window.get());
        event.key.key = SDLK_F5;
        frontend.event(event, now);
    };
    const auto scenario = [&](Frontend &frontend, const char *file, bool custom) {
        const auto script = Detail::readFile(root / file, 65536);
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        const auto number = [](const ScriptValue &value) { return static_cast<int>(std::get<std::int64_t>(value)); };
        const auto button = [&](Args a) {
            const auto &id = std::get<std::string>(a[0]);
            if (frontend.menu()) return frontend.menu()->buttons.get(id);
            if (frontend.obituary()) return frontend.obituary()->buttons.get(id);
            throw std::runtime_error("No terminal controls");
        };
        ScriptProgram suite(std::string(script.begin(), script.end()), file, {
            {"screen", {}, String, [&](Args) -> ScriptValue {
                if (frontend.login() && !frontend.menu() && !frontend.obituary()) return std::string("login");
                if (frontend.menu() && !frontend.login() && !frontend.obituary())
                    return std::string(frontend.menu()->form.operation());
                if (frontend.obituary() && !frontend.login() && !frontend.menu())
                    return std::string(frontend.obituary()->form.operation());
                return std::string{};
            }},
            {"live", {}, Boolean, [&](Args) { return bool(frontend.session()); }},
            {"animating", {}, Boolean, [&](Args) { return frontend.animating(); }},
            {"exists", {String}, Boolean, [&](Args a) { return bool(button(a)); }},
            {"caption", {String}, String, [&](Args a) {
                const auto control = button(a);
                require(bool(control), "Missing terminal caption");
                return control->caption;
            }},
            {"tip", {String}, String, [&](Args a) {
                const auto control = button(a);
                require(bool(control), "Missing terminal tooltip");
                return control->tooltip;
            }},
            {"at", {String, Integer, Integer}, Boolean, [&](Args a) {
                const auto control = button(a);
                return control && control->bounds.x == number(a[1]) && control->bounds.y == number(a[2]);
            }},
            {"pixels", {Integer, Integer, Integer, Integer}, String, [&](Args a) {
                const auto bytes = pixels(frontend, {number(a[0]), number(a[1]), number(a[2]), number(a[3])});
                return ContentDetail::sha256({reinterpret_cast<const char *>(bytes.data()), bytes.size()});
            }},
            {"move", {Integer, Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
                send(frontend, {number(a[0]) - 1, number(a[1]) - 1, 1, 1}, SDL_EVENT_MOUSE_MOTION, number(a[2]));
                return {};
            }},
            {"click", {String, Integer}, Nil, [&](Args a) -> ScriptValue {
                const auto control = button(a);
                require(bool(control), "Missing terminal control");
                send(frontend, control->bounds, SDL_EVENT_MOUSE_BUTTON_DOWN, number(a[1]) - 1);
                send(frontend, control->bounds, SDL_EVENT_MOUSE_BUTTON_UP, number(a[1]));
                return {};
            }},
            {"update", {Integer}, Nil, [&](Args a) -> ScriptValue {
                frontend.update(number(a[0]));
                return {};
            }},
            {"reload", {Integer}, Nil, [&](Args a) -> ScriptValue {
                reload(frontend, number(a[0]));
                return {};
            }},
        });
        const std::array<ScriptValue, 1> args{custom};
        std::get<std::monostate>(suite.invoke("run", args));
    };
    // Missing world resources and erroring gameplay modules must be irrelevant.
    const auto mask = root / "graphics/worldmaplarge_mask_defcon.tif", parked = root / "mask.parked";
    fs::rename(mask, parked);
    {
        Frontend frontend(*window, *renderer, *changed, 0);
        proceed(frontend);
        require(frontend.obituary() && !frontend.login() && !frontend.session() && !frontend.desktop() &&
                    !frontend.boot() && !frontend.failed(),
                "Terminal route initialized a live session or failed rules");
        auto &report = *frontend.obituary();
        scenario(frontend, "report.lua", false);
        frontend.draw(0);
        if (const auto capture = std::getenv("HE_OBITUARY_CAPTURE")) {
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(
                SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
            check(bool(image));
            check(SDL_SaveBMP(image.get(), capture));
        }
        const auto label = report.buttons.get("obituary_financestext");
        const auto plainLabel = pixels(frontend, label->bounds);
        send(frontend, label->bounds, SDL_EVENT_MOUSE_MOTION, 100);
        require(pixels(frontend, label->bounds) != plainLabel, "Native label hover border missing");
        auto button = report.buttons.get("obituary_mainmenu");
        const auto normal = pixels(frontend, button->bounds);
        send(frontend, button->bounds, SDL_EVENT_MOUSE_MOTION, 101);
        require(report.buttons.state(button) == ButtonState::Highlighted, "Return hover missing");
        const auto hover = pixels(frontend, button->bounds);
        send(frontend, button->bounds, SDL_EVENT_MOUSE_BUTTON_DOWN, 102);
        require(report.buttons.state(button) == ButtonState::Pressed, "Return press missing");
        const auto pressed = pixels(frontend, button->bounds);
        require(normal != hover && normal != pressed && hover != pressed, "Return did not draw distinct native images");
        frontend.update(1000000);
        frontend.draw(0);
        require(!frontend.session() && snapshot(root / "active") == saved, "Terminal update ran clock or autosave");
        send(frontend, button->bounds, SDL_EVENT_MOUSE_BUTTON_UP, 1000001);
        require(frontend.login() && !frontend.obituary() && !frontend.onboardingProfile() &&
                    !frontend.login()->controls.buttons.get(button->id()),
                "Return did not reach clean login");
        proceed(frontend);
        require(frontend.obituary(), "Report could not reopen");
        frontend.requestClose(2000000);
        require(frontend.closeRequested() && snapshot(root / "active") == saved, "Terminal exit saved a live session");
    }
    fs::rename(parked, mask);
    {
        shared->content = std::make_unique<const ContentSet>(ContentSet::load({base, root / "deferred-report"}, &shared->data));
        state.obituary->demo = true;
        shared->sessions->save(state, *shared->content);
        const auto before = snapshot(root / "active");
        Frontend frontend(*window, *renderer, *shared, 0);
        proceed(frontend);
        require(frontend.login() && !frontend.obituary() && !frontend.session() &&
                    !frontend.login()->controls.messages.errorReference().empty() && snapshot(root / "active") == before,
                "A replacement enabled recovery for an ineligible terminal report");
        state.obituary = frozen;
        shared->sessions->save(state, *shared->content);
    }
    for (const auto variant : {"missing-image", "bad-text", "bad-rating"}) {
        std::vector<fs::path> packs{base};
        if (std::string_view(variant) == "bad-text")
            packs.push_back(root / "bad-text");
        shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        auto *selected = shared.get();
        const auto image = root / "graphics/awards/award15.tif", missing = root / "award.parked";
        if (std::string_view(variant) == "missing-image")
            fs::rename(image, missing);
        if (std::string_view(variant) == "bad-rating") {
            state.obituary->uplink = 17;
            selected->sessions->save(state, *selected->content);
        }
        const auto before = snapshot(root / "active");
        Frontend frontend(*window, *renderer, *selected, 0);
        proceed(frontend);
        require(frontend.login() && !frontend.obituary() && !frontend.session() &&
                    frontend.login()->controls.messages.visible(),
                "Invalid report replaced login");
        frontend.update(2000000);
        require(!frontend.obituary() && snapshot(root / "active") == before, "Failed report retried or wrote files");
        if (std::string_view(variant) == "missing-image")
            fs::rename(missing, image);
    }
    state.obituary = frozen;
    shared->sessions->save(state, *shared->content);
    shared->content = std::make_unique<const ContentSet>(ContentSet::load({base, root / "report-text"}, &shared->data));
    auto *translated = shared.get();
    const auto beforeMakers = snapshot(root / "active");
    for (bool custom : {false, true}) {
        if (custom) translated->developmentPacks = {base, root / "report-text", root / "afterword"};
        Frontend frontend(*window, *renderer, *translated, 0);
        proceed(frontend);
        require(frontend.obituary() &&
                    frontend.obituary()->buttons.get("obituary_mainmenu")->tooltip == "Return from frozen report",
                "Report bypassed selected catalog");
        scenario(frontend, "makers.lua", custom);
        proceed(frontend);
        require(frontend.obituary() && frontend.obituary()->buttons.get("obituary_name")->caption == "Agent Zoë O'Connor",
                "The same retired profile did not reopen after viewing Makers");
        require(snapshot(root / "active") == beforeMakers, "Viewing Makers or reopening the report wrote save files");
    }
    {
        translated->developmentPacks = {base, root / "bad-text"};
        Frontend frontend(*window, *renderer, *translated, 0);
        proceed(frontend);
        reload(frontend, 200);
        require(frontend.obituary() && frontend.obituary()->messages.visible(), "Invalid report reload was accepted");
        const auto close = frontend.obituary()->buttons.get("msgbox_close");
        require(bool(close), "Reload error cannot be dismissed");
        send(frontend, close->bounds, SDL_EVENT_MOUSE_BUTTON_UP, 201);
        translated->developmentPacks = {base, root / "report-text", root / "short-report"};
        scenario(frontend, "report.lua", true);
        require(frontend.login() && !frontend.onboardingProfile() && snapshot(root / "active") == beforeMakers,
                "Replacement report retained the profile or wrote a save");
    }
    {
        auto selected = std::move(shared->content);
        shared->content = std::make_unique<const ContentSet>(
            ContentSet::load({base, root / "standalone-forms"}, &shared->data));
        {
            Frontend frontend(*window, *renderer, *shared, 0);
            proceed(frontend);
            scenario(frontend, "standalone_forms.lua", false);
        }
        require(snapshot(root / "active") == beforeMakers, "Standalone form navigation wrote save files");
        shared->content = std::move(selected);
    }
    auto stale = prepareTerminalSession(*shared->sessions, *shared->content, profile);
    state.age++;
    shared->sessions->save(state, *shared->content);
    require(stale->obituary() == frozen, "Owned report changed after another save");
    failed = false;
    try {
        stale->verifyCurrent(*shared->content);
    } catch (const SessionStorageError &error) {
        failed = error.code() == SessionStorageCode::Stale;
    }
    require(failed, "Report publication accepted stale saved bytes");
    const auto write = [](const fs::path &file, const std::vector<std::uint8_t> &bytes) {
        std::ofstream stream(file, std::ios::binary | std::ios::trunc);
        stream.write(reinterpret_cast<const char *>(bytes.data()), std::streamsize(bytes.size()));
        require(bool(stream), "Could not write test record");
    };
    auto current = shared->sessions->load(profile, *shared->content);
    const auto file = root / "active" / ("Frozen.state" + std::to_string(current->slot));
    auto sameGeneration = prepareTerminalSession(*shared->sessions, *shared->content, profile);
    current->state.age++;
    write(file, encodeSessionRecord(current->state, *shared->content));
    failed = false;
    try {
        sameGeneration->verifyCurrent(*shared->content);
    } catch (const SessionStorageError &error) {
        failed = error.code() == SessionStorageCode::Stale;
    }
    require(failed, "Freshness used only the generation instead of exact selected bytes");
    auto corrupt = encodeSessionRecord(current->state, *shared->content);
    corrupt.back() ^= 1;
    write(file, corrupt);
    const auto damaged = snapshot(root / "active");
    auto recovered = prepareTerminalSession(*shared->sessions, *shared->content, profile);
    require(recovered && recovered->recovered() && recovered->obituary() == frozen,
            "Terminal route did not retain valid older-slot recovery");
    recovered->verifyCurrent(*shared->content);
    require(snapshot(root / "active") == damaged, "Recovery repaired or rewrote slots during report loading");
    auto highBits = frozen;
    highBits.specialMissions = (1 << 30) | 2;
    {
        TerminalScreen report(*renderer, *shared, TerminalScreen::Kind::SavedReport,
                              TerminalScreen::report(*shared, highBits, 0));
        require(report.buttons.get("obituary_award 1") && !report.buttons.get("obituary_award 0") &&
                    !report.buttons.get("obituary_award 30") &&
                    report.buttons.get("obituary_numberoutof")->caption == "(1 out of 12)",
                "High award bits contributed to visible icons or count");
    }
    std::cout << "Frozen report ownership, no-rule opening, native fields/awards, failure retention, return and "
                 "no-write checks passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        require(argc == 5, "Expected ROOT DATA BASE FONT");
        const auto decode = [](const char *value) {
            const std::string_view text(value);
            return fs::path(std::u8string(text.begin(), text.end()));
        };
        run(decode(argv[1]), decode(argv[2]), decode(argv[3]), decode(argv[4]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
