// SPDX-License-Identifier: GPL-3.0-or-later
#include "file_bank_fixture.h"
#include "inspection_scenario.h"
#include "desktop_arrival_sounds.h"
#include "app/desktop.h"
#include "app/view_arguments.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
using namespace HackerElite;
namespace fs = std::filesystem;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
std::string utf8(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files result;
    for (const auto &e : fs::recursive_directory_iterator(root))
        if (e.is_regular_file())
            result[e.path().lexically_relative(root)] = {Detail::readFile(e.path(), 4 * 1024 * 1024),
                                                         e.last_write_time()};
    return result;
}
void run(const fs::path &root, const fs::path &icu, const fs::path &base, const fs::path &font) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Memory", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto sharedData = [&](std::string_view variant = {}, std::string locale = "en") {
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(icu),    utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font)};
        if (variant == "reload")
            args.insert(args.end(), {"--pack", utf8(root / "alternate-memory"), "--dev-pack", utf8(base)});
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        shared->locale = std::move(locale);
        if (!variant.empty() && variant != "reload")
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("memory-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Memory" + std::to_string(++serial), "memory-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create memory checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared.content);
        auto &model = *session.state();
        model.bootComplete = true;
        model.speed = 1;
        model.route = {"127.0.0.1"};
        model.connected = false;
        model.links = {model.account.bank, "234.773.0.666"};
        model.validate(*shared.content);
        // Settle the initial world sweep before checking UI-only state changes.
        auto sweep = session.prepareSecurity(SecurityEvent::Update);
        session.commitSecurity(sweep);
    };
    const auto click = [&](Desktop &desktop, std::string_view id, std::uint32_t now) {
        auto b = desktop.buttons().get(id);
        if (!b)
            throw std::runtime_error("Missing memory control: " + std::string(id));
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.windowID = SDL_GetWindowID(window.get());
        e.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x,
                                            &e.button.y));
        desktop.event(e, now);
    };
    const auto open = [&](Desktop &desktop) {
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_memory", 1001);
    };
    const auto capture = [&] {
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> p(SDL_RenderReadPixels(renderer.get(), nullptr),
                                                                      SDL_DestroySurface);
        check(bool(p));
        check(SDL_RenderPresent(renderer.get()));
        return p;
    };
    const auto frame = [&](Desktop &desktop) {
        desktop.draw();
        return capture();
    };
    const auto color = [&](SDL_Surface *p, int x, int y) {
        Uint8 r, g, b, a;
        check(SDL_ReadSurfacePixel(p, x, y, &r, &g, &b, &a));
        return std::array{r, g, b};
    };
    const Test::InspectionScenario scenario(*renderer, *window, root, "memory.lua");
    const auto pageDown = [&](Desktop &desktop, std::uint32_t now) {
        Test::Scenario::DesktopInput input{renderer.get(), window.get(), &desktop, now, {}};
        input.point(1003, 690, true);
    };
    const auto pixel = [&](SDL_Surface *p, int x, int y) { return color(p, x * p->w / 1024, y * p->h / 768); };
    {
        ImageTexture image(*renderer, Image{1, 1, {255, 255, 255, 255}});
        check(SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 255));
        check(SDL_RenderClear(renderer.get()));
        image.draw(0, 0, 10, 10, ImageDrawMode::Blend, {255, 255, 255}, 217);
        image.draw(10, 0, 10, 10, ImageDrawMode::Blend);
        auto pixels = capture();
        require(pixel(pixels.get(), 5, 5) == std::array<Uint8, 3>{217, 217, 217} &&
                    pixel(pixels.get(), 15, 5) == std::array<Uint8, 3>{255, 255, 255},
                "Image opacity leaked into the next cached draw");
    }
    const auto inventory = [](GameSession &session, unsigned capacity = 128) {
        auto &m = *session.state();
        m.gateway.memory = capacity;
        Test::resizeBank(m.gateway.files, m.gateway.memory);
        m.gateway.files = Test::placedFiles(m.gateway.memory, {{{"Grouped",2,3,0,0,1.25f,1},0}, {{"Continuation",2,30,0,0,1.35f,1},40}});
    };
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.files = Test::placedFiles(model.gateway.memory,
            {{{"Data",1,2,4,1,1,0},0}, {{"Other",0,1,0,0,1,0},3}});
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        scenario("palettes", desktop, *shared, 1001);
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        inventory(session);
        auto &model = *session.state();
        model.validate(*shared->content);
        const auto record = encodeSessionRecord(model, *shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        using enum ScriptKind;
        using Test::Scenario::Args;
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> remembered(nullptr, SDL_DestroySurface);
        scenario("inspect", desktop, *shared, 1001, {
            {"unchanged", {}, Boolean, [&](Args) {
                return encodeSessionRecord(model, *shared->content) == record && snapshot(root / "active") == files;
            }},
            {"set_speed", {Integer}, Nil, [&](Args a) -> ScriptValue {
                model.speed = Test::Scenario::number(a[0]);
                return {};
            }},
            {"remember_rows", {}, Nil, [&](Args) -> ScriptValue {
                remembered = frame(desktop);
                return {};
            }},
            {"same_rows", {}, Boolean, [&](Args) {
                require(bool(remembered), "No saved rows");
                auto current = frame(desktop);
                for (int y = 237; y < 717; ++y)
                    for (int x = 733; x < 997; ++x)
                        if (pixel(current.get(), x, y) != pixel(remembered.get(), x, y)) return false;
                return true;
            }},
            {"shrink", {}, Nil, [&](Args) -> ScriptValue {
                model.gateway.memory = 50;
                model.gateway.files = Test::placedFiles(50, {{{"Tail",2,10,0,0,2.f,1},40}});
                return {};
            }},
        });
    }
    for (const auto variant : {"", "alternate"}) {
        auto shared = sharedData(variant);
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        scenario(*variant ? "replacement" : "siblings", desktop, *shared, 1001);
    }
    {
        auto shared = sharedData("reload");
        GameSession session;
        prepare(*shared, session);
        inventory(session);
        auto &model = *session.state();
        require(model.gateway.files.insert({"File_Deleter", 2, 1, 0, 0, 1.0f, 1}, 15).has_value(),
                "Cannot install File Deleter for Memory reload");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        using enum ScriptKind;
        using Test::Scenario::Args;
        std::optional<FileDeleterState> pending;
        const auto target = [&]() {
            return session.fileDeleter(session.tasks()->first("File_Deleter"));
        };
        scenario("reload", desktop, *shared, 1001, {
            {"remember_target", {}, Boolean, [&](Args) {
                const auto *state = target();
                if (!state || state->phase != FileDeleterPhase::Target || state->required <= 0) return false;
                pending = *state;
                return true;
            }},
            {"same_target", {}, Boolean, [&](Args) {
                const auto *state = target();
                return state && pending && *state == *pending;
            }},
            {"file_at", {Integer}, String, [&](Args args) {
                const auto *at = model.gateway.files.atMemory(ViewArguments::number(args[0], 0, FileBank::maxCapacity));
                return at ? at->data.title : std::string{};
            }},
            {"target_ready", {}, Boolean, [&](Args) {
                const auto *state = target();
                return state && state->phase == FileDeleterPhase::Target && state->required == 0;
            }},
        });
    }
    // Compare captions with direct shared-font drawing, retaining only copied pixels between ICU owners.
    {
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> expected(nullptr, SDL_DestroySurface),
            continuation(nullptr, SDL_DestroySurface);
        {
            auto shared = sharedData("no-label");
            GameSession session;
            prepare(*shared, session);
            inventory(session);
            Desktop plain(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
            open(plain);
            plain.draw();
            TextRenderer text(*renderer, shared->assets->fonts.get(FontRole::Small));
            text.drawLegacy("Grouped", 763, 245, {255, 255, 255}, 217);
            text.drawLegacy("v1.2", 974, 245, {255, 255, 255}, 217);
            expected = capture();
            pageDown(plain, 1100);
            continuation = frame(plain);
        }
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        inventory(session);
        Desktop actual(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(actual);
        auto pixels = frame(actual);
        for (int y = 229; y < 247; ++y)
            for (int x = 763; x < 1024; ++x)
                require(pixel(pixels.get(), x, y) == pixel(expected.get(), x, y),
                        "First software caption alpha, version rounding or baseline changed");
        pageDown(actual, 1100);
        auto a = frame(actual);
        for (int y = 229; y < 247; ++y)
            for (int x = 763; x < 997; ++x)
                require(pixel(a.get(), x, y) == pixel(continuation.get(), x, y),
                        "Scrolled continuation repeated its caption");
    }
    for (const auto name : {"bad-title", "bad-tooltip", "bad-capacity", "bad-slot"}) {
        auto shared = sharedData(name);
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_finance", 1001);
        const auto old = desktop.buttons().get("finance_title");
        click(desktop, "hud_memory", 1002);
        require(old && desktop.buttons().get("finance_title") == old && !desktop.buttons().get("memory_title") &&
                    desktop.messages().visible() && desktop.takeError() && desktop.takeSoundCommands().empty(),
                "Memory text preparation published a partial pane or retired the previous one");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        session.state()->gateway.memory = 128;
        session.state()->gateway.files = Test::placedFiles(session.state()->gateway.memory, {{{"Grouped",2,3,0,0,1.25f,1},0}, {{"\U0010ffff",2,1,0,0,1.f,1},48}});
        session.state()->validate(*shared->content);
        const auto record = encodeSessionRecord(*session.state(), *shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        const auto capacity = desktop.buttons().get("memory_capacity")->caption;
        auto before = frame(desktop);
        click(desktop, "scrolldown memory_scroll", 1002);
        require(desktop.messages().visible() && desktop.takeError(), "Unrenderable new row did not fail refresh");
        desktop.messages().close();
        click(desktop, "scrolldown memory_scroll", 1003);
        auto after = frame(desktop);
        for (int y = 237; y < 717; ++y)
            for (int x = 733; x < 997; ++x)
                require(pixel(before.get(), x, y) == pixel(after.get(), x, y),
                        "Failed scroll published rows or offset");
        for (int y = 252; y < 702; ++y)
            for (int x = 1002; x < 1017; ++x)
                require(pixel(before.get(), x, y) == pixel(after.get(), x, y),
                        "Failed memory pane left its scrollbar moving");
        require(!desktop.takeError() && desktop.buttons().get("memory_capacity")->caption == capacity &&
                    encodeSessionRecord(*session.state(), *shared->content) == record,
                "Failed memory refresh retried or changed accepted capacity/session state");
    }
    {
        auto shared = sharedData("translation");
        auto baseContent = ContentSet::load({base}, &shared->data);
        require(baseContent.sha256() == shared->content->sha256(), "Memory translation changed gameplay identity");
        const auto catalog = root / "memory-translation/locales/en.json";
        const auto original = Detail::readFile(catalog, 65536);
        {
            std::ofstream changed(catalog);
            changed << "changed after content load";
        }
        GameSession session;
        prepare(*shared, session);
        inventory(session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        require(desktop.buttons().get("memory_title")->caption == "Mémoire e\u0301" &&
                    desktop.buttons().get("memory_capacity")->caption == "Capacité 128",
                "Translated memory text missing from frozen catalogs");
        frame(desktop);
        std::ofstream restored(catalog, std::ios::binary);
        restored.write(reinterpret_cast<const char *>(original.data()), static_cast<std::streamsize>(original.size()));
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.memory = 65536;
        Test::resizeBank(model.gateway.files, model.gateway.memory);
        model.gateway.files.format();
        for (unsigned i = 0; i < 255; ++i)
            model.gateway.files.insert({"Tool",2,1,0,0,1.f,1},i * 2);
        model.gateway.files.insert({"Tail",2,5536,0,0,1000.f,1},60000);
        model.validate(*shared->content);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        auto token = std::make_shared<std::atomic_bool>(false);
        const auto foreign = buttons.add("foreign", {0, 0, 1, 1});
        {
            LocalFormPane pane(*renderer, *shared, *shared->content, buttons, messages,
                LocalFormPane::Files{session, {999999, 256}}, [&] { return !token->load(); }, 0,
                "hacker-elite:memory-pane");
            pane.draw();
            buttons.remove("memory_title");
            const auto replacement = buttons.add("memory_title", {0, 0, 1, 1});
            token->store(true);
            pane.cancel();
            require(buttons.contains(replacement) && buttons.contains(foreign),
                    "Stale memory owner removed replacement controls");
            buttons.remove(replacement);
        }
        require(buttons.drawing().size() == 1 && buttons.contains(foreign), "Memory teardown retained controls");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        session.state()->gateway.memory = 1;
        session.state()->gateway.files = FileBank(1);
        session.state()->validate(*shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        scenario("ruined", desktop, *shared, 1001);
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_finance", 1001);
        const auto old = desktop.buttons().get("finance_title");
        const auto path = root / "graphics/up.tif", backup = root / "up.tif";
        fs::rename(path, backup);
        click(desktop, "hud_memory", 1002);
        fs::rename(backup, path);
        require(desktop.buttons().get("finance_title") == old && !desktop.buttons().get("memory_title") &&
                    desktop.messages().visible() && desktop.takeError(),
                "Missing scrollbar image changed the previous pane");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        inventory(session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        Test::editFile(session.state()->gateway.files, 0, [](FileData &file) { file.title = "\U0010ffff"; });
        session.state()->validate(*shared->content);
        const auto caption = desktop.buttons().get("memory_capacity")->caption;
        desktop.update(9000);
        require(desktop.messages().visible() && desktop.takeError() && desktop.messages().animating() &&
                    desktop.messages().text().empty(),
                "Poll failure started its dialog on stale input time");
        desktop.update(9051);
        require(!desktop.messages().text().empty() && !desktop.takeError(),
                "Poll failure did not reveal on UI time or retried");
        require(desktop.buttons().get("memory_capacity")->caption == caption,
                "Failed inventory preparation published capacity");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        LocalFormPane pane(*renderer, *shared, *shared->content, buttons, messages,
            LocalFormPane::Files{session, {}}, [&] { return session.state() != nullptr; }, 0,
            "hacker-elite:memory-pane");
        buttons.activate("memory_title");
        buttons.activate("memory_title");
        require(pane.takeCommand() && !pane.takeCommand(), "Memory Close was not one-shot");
        require(messages.show(shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.title"),
                              shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.body"), 0),
                "Cannot show memory modal");
        buttons.activate("memory_title");
        require(!pane.takeCommand(), "Shared modal leaked a memory intent");
        messages.close();
        buttons.remove("memory_block 0");
        const auto foreign = buttons.add("memory_block 0", {0, 0, 1, 1});
        buttons.activate("memory_title");
        require(pane.takeError() && messages.visible() && !pane.takeCommand(),
                "Memory ownership loss did not stop its action");
        messages.close();
        buttons.activate("memory_title");
        require(!pane.takeError() && !messages.visible() && !pane.takeCommand(),
                "Failed memory action retried");
        pane.cancel();
        require(buttons.contains(foreign), "Memory cancellation removed a foreign replacement");
    }
    for (const auto name : {"feature", "target"}) {
        try {
            auto shared = sharedData(std::string("retired-") + name);
            throw std::logic_error("Retired memory API accepted");
        } catch (const std::runtime_error &why) {
            const auto expected = name == std::string_view("feature") ? "desktop-memory-v1" : "desktop.memory";
            require(std::string_view(why.what()).find(expected) != std::string_view::npos,
                    "Unexpected retired memory API rejection");
        }
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "\nRenderer: " << SDL_GetRendererName(renderer.get())
              << "\nMemory contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("memory-contract ROOT ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string s = argv[i];
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(1), path(2), path(3), path(4));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Memory: " << why.what() << '\n';
        return 1;
    }
}
