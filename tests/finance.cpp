// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop_arrival_sounds.h"
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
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
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Finance", 1024, 768, 0),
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
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        shared->locale = std::move(locale);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("finance-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Finance" + std::to_string(++serial), "finance-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create finance checkpoint");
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
    };
    const auto click = [&](Desktop &desktop, std::string_view id, std::uint32_t now) {
        auto b = desktop.buttons().get(id);
        if (!b)
            throw std::runtime_error("Missing finance control: " + std::string(id));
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
        click(desktop, "hud_finance", 1001);
    };
    const auto frame = [&](Desktop &desktop) {
        desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> p(SDL_RenderReadPixels(renderer.get(), nullptr),
                                                                      SDL_DestroySurface);
        check(bool(p));
        check(SDL_RenderPresent(renderer.get()));
        return p;
    };
    const auto color = [&](SDL_Surface *p, int x, int y) {
        Uint8 r, g, b, a;
        check(SDL_ReadSurfacePixel(p, x, y, &r, &g, &b, &a));
        return std::array{r, g, b};
    };
    const auto row = [&](Desktop &desktop) {
        auto b = desktop.buttons().get("finance_account 0");
        require(bool(b), "Finance row is absent");
        return b->caption;
    };
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        const auto encoded = encodeSessionRecord(model, *shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        auto before = frame(desktop);
        const auto remote = desktop.buttons().get("linksscreen_link 0");
        const auto hud = desktop.buttons().get("hud_date");
        click(desktop, "hud_finance", 1001);
        const auto title = desktop.buttons().get("finance_title");
        require(title && title->caption == "FINANCIAL" && title->bounds.x == 728 && title->bounds.y == 190 &&
                    title->bounds.w == 289 && title->bounds.h == 15 && row(desktop) == "Logging on..." &&
                    desktop.buttons().get("finance_balance")->caption.empty(),
                "Native financial pane geometry/initial status differs");
        auto after = frame(desktop);
        require(color(before.get(), 20, 20) == color(after.get(), 20, 20) && desktop.buttons().contains(remote) &&
                    desktop.buttons().contains(hud),
                "Local pane cleared/replaced remote or HUD");
        require(color(before.get(), 145, 730) != color(after.get(), 145, 730),
                "Opening did not select the finance icon");
        desktop.update(1002);
        const auto prefix = std::to_string(model.account.number) + "    " + model.account.bank + "    ";
        require(row(desktop) == prefix + "3000c" &&
                    desktop.buttons().get("finance_balance")->caption == "Balance : 3000 credits",
                "First finance poll did not populate typed account values");
        const auto control = desktop.buttons().get("finance_account 0");
        model.account.balance = 3500;
        desktop.update(6999);
        require(row(desktop) == prefix + "3000c", "Poll advanced at five integral seconds");
        desktop.update(7000);
        require(row(desktop) == prefix + "3500c     (+500c)" && desktop.buttons().get("finance_account 0") == control,
                "Six-second poll lost delta/control identity");
        desktop.update(13000);
        require(row(desktop) == prefix + "3500c", "Unchanged balance retained old delta");
        model.account.balance = -1;
        desktop.update(19000);
        model.account.balance = 4000;
        desktop.update(25000);
        require(row(desktop) == prefix + "4000c", "Native -1 previous-balance sentinel did not suppress delta");
        model.account.balance = std::numeric_limits<std::int32_t>::min();
        desktop.update(31000);
        model.account.balance = std::numeric_limits<std::int32_t>::max();
        desktop.update(37000);
        require(row(desktop).ends_with("(+-1c)"), "Native positive-branch 32-bit delta did not wrap");
        model.account.balance = std::numeric_limits<std::int32_t>::min();
        desktop.update(43000);
        require(row(desktop).ends_with("(1c)"), "Native negative-branch 32-bit delta did not wrap");
        const auto paused = row(desktop);
        model.speed = 0;
        model.account.balance = 50;
        desktop.update(99000);
        require(row(desktop) == paused, "Paused finance poll advanced");
        model.speed = 4;
        desktop.update(99001);
        require(row(desktop).starts_with(prefix + "50c"), "Resumed poll did not use UI time");
        desktop.update(0xffffffffU);
        model.account.balance = 75;
        desktop.update(0);
        require(row(desktop) == prefix + "75c     (+25c)", "UI tick wrap did not follow the source adapter");
        click(desktop, "finance_account 0", 1);
        require(!desktop.messages().visible() && !model.connected && model.route.size() == 1 &&
                    desktop.buttons().get("dialler.number"),
                "Account row did not start an owned pending dial");
        const auto preloads = desktop.takeSoundCommands();
        require(preloads.size() == 9 &&
                    std::ranges::all_of(preloads, [](const auto &c) { return std::holds_alternative<CacheSound>(c); }),
                "Account dial changed shared digit preloading");
        const auto keypad = desktop.buttons().get("dialler.number");
        click(desktop, "finance_title", 2);
        require(desktop.buttons().get("dialler.number") == keypad, "Finance close cancelled its sibling account dial");
        const auto commands = desktop.takeSoundCommands();
        require(!desktop.buttons().get("finance_title") && desktop.buttons().contains(remote) && commands.size() == 1 &&
                    std::holds_alternative<PlaySound>(commands[0]) &&
                    std::get<PlaySound>(commands[0]).resource == "sounds/close.wav" &&
                    std::get<PlaySound>(commands[0]).gain == .25f,
                "Title close did not preserve remote controls and publish one quarter-gain close cue");
        model.account.balance = 3000;
        model.speed = 1;
        require(encodeSessionRecord(model, *shared->content) == encoded && snapshot(root / "active") == files,
                "Finance UI changed session/storage beyond fixture edits");
    }
    for (const auto locale : {"en", "en-xa"}) {
        auto shared = sharedData({}, locale);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.speed = 0;
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        const auto loading = row(desktop);
        desktop.update(7000);
        require(row(desktop) == loading, "Paused first poll populated data");
        model.speed = 1;
        desktop.update(7001);
        require(row(desktop).find("3000c") != std::string::npos, "Locale poll lost protocol/numeric data");
        frame(desktop);
        click(desktop, "hud_finance", 7002);
        require(!desktop.buttons().get("finance_title") && desktop.takeSoundCommands().size() == 1,
                "Selected toolbar icon did not close finance");
        click(desktop, "hud_finance", 7003);
        click(desktop, "worldmap_smallmap", 7004);
        require(!desktop.buttons().get("finance_title") && desktop.buttons().get("worldmap_largemap") &&
                    desktop.takeSoundCommands().size() == 1,
                "Map expansion did not close finance with one existing cue");
        click(desktop, "hud_finance", 7005);
        require(desktop.buttons().get("finance_title") && desktop.buttons().get("worldmap_largemap"),
                "Finance selection collapsed expanded mode");
        click(desktop, "worldmap_close", 7006);
        (void)desktop.takeSoundCommands();
        const auto pane = desktop.buttons().get("finance_title");
        click(desktop, "linksscreen_link 1", 7007);
        (void)desktop.takeSoundCommands();
        for (unsigned i = 0; i <= 9; ++i) {
            desktop.update(7010 + i * 110);
            (void)desktop.takeSoundCommands();
        }
        require(model.connected && desktop.buttons().get("publicserver_message") &&
                    desktop.buttons().get("finance_title") == pane,
                "Remote/dial replacement retired the independent local pane");
        frame(desktop);
    }
    for (const auto name : {"bad-title", "bad-close-tip", "bad-account-tip", "bad-heading", "bad-loading"}) {
        auto shared = sharedData(name);
        GameSession session;
        prepare(*shared, session);
        const auto encoded = encodeSessionRecord(*session.state(), *shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_status", 1001);
        const auto accepted = desktop.buttons().get("status_title");
        click(desktop, "hud_finance", 1002);
        require(accepted && desktop.buttons().get("status_title") == accepted &&
                    !desktop.buttons().get("finance_title") && !desktop.buttons().get("finance_account 0") &&
                    desktop.messages().visible() && desktop.takeError() &&
                    encodeSessionRecord(*session.state(), *shared->content) == encoded,
                "Failed finance preparation replaced the accepted pane or published partial state");
    }
    for (const auto name : {"bad-total", "bad-number", "bad-bank", "bad-balance", "bad-positive", "bad-negative"}) {
        auto shared = sharedData(name);
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        const bool delta = name == std::string_view("bad-positive") || name == std::string_view("bad-negative");
        if (delta) {
            desktop.update(1002);
            session.state()->account.balance = name == std::string_view("bad-positive") ? 3500 : 2500;
        }
        const auto acceptedRow = row(desktop);
        const auto acceptedTotal = desktop.buttons().get("finance_balance")->caption;
        const auto encoded = encodeSessionRecord(*session.state(), *shared->content);
        desktop.update(delta ? 7000 : 1002);
        require(desktop.messages().visible() && desktop.takeError() && row(desktop) == acceptedRow &&
                    desktop.buttons().get("finance_balance")->caption == acceptedTotal &&
                    encodeSessionRecord(*session.state(), *shared->content) == encoded,
                "Failed finance poll published a partial total/row or changed the model");
        desktop.messages().close();
        desktop.update(100000);
        click(desktop, "finance_account 0", 100001);
        require(!desktop.messages().visible() && !desktop.takeError() && row(desktop) == acceptedRow &&
                    !desktop.buttons().get("dialler.number"),
                "Failed finance owner retried a poll or delivered a late account intent");
    }
    {
        auto shared = sharedData("translation");
        GameSession session;
        prepare(*shared, session);
        const auto catalog = root / "finance-translation/locales/en.json";
        const auto original = Detail::readFile(catalog, 65536);
        {
            std::ofstream changed(catalog);
            changed << "changed after content load";
        }
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        desktop.update(1002);
        frame(desktop);
        require(desktop.buttons().get("finance_title")->caption == "Compte e\u0301" &&
                    desktop.buttons().get("finance_balance")->caption == "Disponible 3000" &&
                    row(desktop).ends_with("3000c") &&
                    ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256(),
                "Frozen finance translation changed gameplay identity or account formatting");
        click(desktop, "finance_title", 1003);
        require(!desktop.buttons().get("finance_title"), "Translated finance close lost its action identity");
        std::ofstream restored(catalog, std::ios::binary);
        restored.write(reinterpret_cast<const char *>(original.data()), static_cast<std::streamsize>(original.size()));
    }
    for (const auto name : {"conflict", "local-silent", "local-after", "local-feature"}) {
        auto shared = sharedData(name == std::string_view("conflict") ? std::string_view{} : name);
        GameSession session;
        prepare(*shared, session);
        const auto encoded = encodeSessionRecord(*session.state(), *shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        const auto remote = desktop.buttons().get("linksscreen_link 0");
        std::shared_ptr<Button> foreign;
        if (name == std::string_view("conflict"))
            foreign = desktop.buttons().add("finance_balance", {1, 700, 5, 5});
        click(desktop, "hud_finance", 1001);
        require(!desktop.buttons().get("finance_title") && desktop.buttons().contains(remote),
                "Failed/suppressed finance navigation replaced shared controls");
        require(name == std::string_view("local-silent")
                    ? !desktop.messages().visible() && !desktop.takeError()
                    : desktop.messages().visible() && bool(desktop.takeError()),
                "Failed/suppressed local provider fell back");
        if (foreign)
            require(desktop.buttons().get("finance_balance") == foreign,
                    "Failed finance preparation removed a foreign control");
        require(encodeSessionRecord(*session.state(), *shared->content) == encoded && snapshot(root / "active") == files,
                "Finance navigation failure changed persistent state");
    }
    {
        auto shared = sharedData("close-after");
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        desktop.update(1002);
        const auto pane = desktop.buttons().get("finance_title");
        const auto accepted = row(desktop);
        click(desktop, "finance_title", 1003);
        require(desktop.buttons().get("finance_title") == pane && row(desktop) == accepted &&
                    desktop.messages().visible() && desktop.takeError() && desktop.takeSoundCommands().empty(),
                "Failed navigation close retired the accepted pane or published discarded audio");
    }
    for (const auto name : {"retired-feature", "retired-target", "local-requires"}) {
        bool rejected = false;
        try {
            auto shared = sharedData(name);
        } catch (const std::exception &why) {
            rejected = true;
            const auto expected = name == std::string_view("retired-feature") ? "desktop-finance-v1"
                                  : name == std::string_view("retired-target") ? "desktop.finance"
                                                                            : "desktop-local-v1 requires";
            require(std::string_view(why.what()).find(expected) != std::string_view::npos,
                    "Unexpected finance API/prerequisite rejection");
        }
        require(rejected, "Retired finance API or missing navigation prerequisite accepted");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en", 768, true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto foreign = buttons.add("sibling", {1, 1, 1, 1});
        {
            FinancePane pane(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, session);
            pane.update(1002);
            const auto accepted = buttons.get("finance_account 0")->caption;
            buttons.remove("finance_title");
            const auto replacement = buttons.add("finance_title", {0, 0, 1, 1});
            const auto encoded = encodeSessionRecord(*session.state(), *shared->content);
            buttons.activate("finance_account 0");
            require(messages.visible() && pane.takeError() && !pane.takeRequest() &&
                        buttons.get("finance_account 0")->caption == accepted &&
                        encodeSessionRecord(*session.state(), *shared->content) == encoded,
                    "Registration loss published an account intent or changed accepted state");
            const auto feedback = buttons.get("msgbox_title");
            pane.update(100000);
            require(messages.visible() && buttons.get("msgbox_title") == feedback && !pane.takeError() &&
                        buttons.get("finance_account 0")->caption == accepted && buttons.contains(replacement),
                    "Failed finance registration retried polling or feedback");
        }
        require(buttons.get("finance_title") && buttons.contains(foreign),
                "Finance teardown removed a replacement or unrelated control");
        buttons.remove("finance_title");
        require(!messages.visible() && buttons.contains(foreign) && buttons.drawing().size() == 1,
                "Finance retirement leaked owned UI or removed siblings");
        messages.show(shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"),
                      shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), 0);
        const auto modal = buttons.get("msgbox_title");
        {
            FinancePane pane(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, session);
            buttons.activate("finance_account 0");
            require(!pane.takeRequest(), "Finance action crossed a shared modal");
        }
        require(buttons.get("msgbox_title") == modal && buttons.contains(foreign),
                "Finance retirement closed a foreign dialog");
        messages.close();
        auto cancelled = std::make_shared<std::atomic_bool>(false);
        {
            FinancePane pane(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, session,
                             false, cancelled);
            const auto row = buttons.get("finance_account 0");
            cancelled->store(true);
            pane.update(100000);
            buttons.activate("finance_account 0");
            require(row->caption == "Logging on..." && !messages.visible() && !pane.takeRequest(),
                    "Cancelled finance owner delivered a late poll/action");
        }
        require(buttons.contains(foreign) && buttons.drawing().size() == 1,
                "Cancelled finance retirement retained controls");
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "\nRenderer: " << SDL_GetRendererName(renderer.get()) << "\nFinance pane contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("Usage: finance-contract FIXTURES ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string s = argv[i];
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(1), path(2), path(3), path(4));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
