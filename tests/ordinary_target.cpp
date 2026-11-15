// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/company_world.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr auto target = "192.2.1.1", relay = "192.1.1.1";
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
std::string utf8(const fs::path &path) {
    const auto value = path.u8string();
    return {value.begin(), value.end()};
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit { ~Quit() { SDL_Quit(); } } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Ordinary target", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    for (const std::string scenario : {"copy", "reader", "limited", "custom-denial", "private", "trusted",
                                       "offline", "bad-menu", "bad-files", "missing-bank"}) {
        std::cout << "Checking ordinary target " << scenario << std::endl;
        const auto home = root / (scenario + "-profiles");
        fs::create_directory(home);
        const auto population = scenario == "private" || scenario == "trusted" ? "companies-private" :
                                scenario == "offline" ? "companies-offline" : "companies";
        std::vector<std::string> args{"test", "--login", "macos", utf8(root), utf8(data), utf8(base),
            "--profiles", utf8(home), "--fallback", utf8(font), "--pack", utf8(root / population)};
        if (scenario == "custom-denial" || scenario == "bad-menu" || scenario == "bad-files" || scenario == "reader")
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        std::vector<char *> argv;
        for (auto &arg : args) argv.push_back(arg.data());
        auto shared = loadCatalogLogin(int(argv.size()), argv.data(), 1, true);
        OnboardingProfile profile{{"Agent", "ordinary-ui-agent-code"}, {3, true},
            OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot prepare ordinary target profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        CompanyWorldSource source{[] { return Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; },
            [](std::string_view) -> std::vector<std::uint8_t> { throw std::runtime_error("Lua table population read resources"); }};
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, [&](ScriptCancellation token) {
            auto state = createSession(*shared->content, profile, source.mask(), SessionRandom(12345), token);
            state.population.emplace();
            return state;
        }, {}, &source);
        session.publish(opening, *shared->content);
        session.state()->bootComplete = true;
        auto &host = *std::ranges::find(session.state()->hosts, std::string(target), &SessionHost::address);
        host.files.emplace(16);
        const FileData evidence{"Evidence file", 1, 2, 0, 0, 1.0f, 0};
        require(host.files && host.files->insert(evidence, 0), "Cannot prepare objective data in generated bank");
        require(bool(host.files->insert({"Uplink test data", 1, 1, 0, 0, 1.0f, 0}, 4)), "Cannot prepare raw-name collision");
        if (scenario == "missing-bank") host.files.reset();
        session.state()->links.push_back(target);
        if (scenario == "trusted") session.state()->links.push_back(relay);
        if (scenario == "copy") {
            auto connection = session.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, *shared->content);
            session.commitConnection(connection);
            auto auth = session.prepareAuthentication("Agent", profile.registration.password);
            require(bool(auth), "Cannot authenticate tool purchase");
            session.commitAuthentication(*auth);
            auto purchase = session.prepareSoftwarePurchase("password-breaker", 1, *shared->content);
            require(purchase.outcome() == SoftwarePurchaseOutcome::Purchased, "Cannot purchase Password Breaker");
            session.commitSoftwarePurchase(purchase, *shared->content);
            auto disconnect = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
            session.commitConnection(disconnect);
        }
        std::uint32_t now = 0;
        auto desktop = std::make_unique<Desktop>(*renderer, *shared, session, *session.state(), now, Desktop::Entry::Restored);
        desktop->start(now);
        const auto button = [&](std::string_view id) {
            const auto value = desktop->buttons().get(id);
            if (!value) throw std::runtime_error(scenario + ": missing " + std::string(id) + ": " +
                desktop->takeError().value_or("no controller error"));
            return value;
        };
        const auto advance = [&](std::uint32_t elapsed) {
            desktop->update(now += elapsed);
            desktop->draw();
            check(SDL_RenderPresent(renderer.get()));
        };
        const auto click = [&](std::string_view id) {
            const auto b = button(id);
            SDL_Event event{};
            event.type = SDL_EVENT_MOUSE_MOTION;
            event.motion.windowID = SDL_GetWindowID(window.get());
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f,
                                                  &event.motion.x, &event.motion.y));
            desktop->event(event, ++now);
            event = {};
            event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
            event.button.windowID = SDL_GetWindowID(window.get());
            event.button.button = SDL_BUTTON_LEFT;
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f,
                                                  &event.button.x, &event.button.y));
            desktop->event(event, ++now);
            event.type = SDL_EVENT_MOUSE_BUTTON_UP;
            desktop->event(event, ++now);
        };
        const auto type = [&](const std::string &value) {
            SDL_Event event{};
            event.type = SDL_EVENT_TEXT_INPUT;
            event.text.windowID = SDL_GetWindowID(window.get());
            event.text.text = value.c_str();
            desktop->event(event, ++now);
        };
        const auto capture = [&](std::string_view stage) {
            if (const auto directory = std::getenv("HE_ORDINARY_TARGET_CAPTURE"); directory && scenario == "copy") {
                desktop->draw();
                std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
                    SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
                check(bool(surface));
                const auto path = fs::path(directory) / (std::string(stage) + ".bmp");
                check(SDL_SaveBMP(surface.get(), utf8(path).c_str()));
            }
        };
        click("okbutton 0 0 127.0.0.1");
        advance(1000);
        if (scenario == "trusted") {
            click("worldmap_smallmap");
            advance(1000);
            click(std::string("worldmap ") + relay);
            click(std::string("worldmap ") + target);
            click("worldmap_connect");
        } else {
            const auto row = std::ranges::find(session.state()->links, std::string(target));
            click("linksscreen_link " + std::to_string(row - session.state()->links.begin()));
        }
        for (int i = 0; i < 15 && desktop->buttons().get("dialler.number"); ++i) advance(110);
        advance(1000);
        if (scenario == "private" || scenario == "offline") {
            require(!session.state()->connected && session.state()->route == std::vector<std::string>{"127.0.0.1"} &&
                button("messagescreen_maintitle")->caption == (scenario == "offline" ? "Error 404" : "Failed to establish connection"),
                "Ordinary rejected target did not reset to its native gateway error");
            continue;
        }
        require(session.state()->connected && session.state()->route.back() == target &&
                button("useridscreen_maintitle")->caption == "Example {Labs}" &&
                button("useridscreen_subtitle")->caption == "Log in" && !session.remotePrincipal(),
                "Generated ordinary address bypassed its company UserID gate");
        capture("userid");
        const auto launch = [&](int category, std::string_view title) {
            click("hud_software");
            advance(600);
            click("hud_swmenu " + std::to_string(category));
            advance(500);
            click("hud_software 0");
            const auto task = session.tasks()->first(title);
            require(bool(task), "Installed tool did not launch through the HUD");
            return task;
        };
        if (scenario == "copy") {
            const auto task = launch(4, "Password_Breaker");
            click("useridscreen_image");
            require(session.security()->progress.tracing, "Canonical monitor did not start a password-target trace");
            for (int i = 0; i < 5000 && button("useridscreen_code")->caption != "fixture-password"; ++i) advance(100);
            advance(1000);
            require(button("useridscreen_name")->caption == "admin" &&
                    button("useridscreen_code")->caption == "fixture-password" && !session.remotePrincipal(),
                    "Password tool did not discover canonical credentials without granting access");
            if (session.passwordBreaker(task)) click("passwordbreaker_close " + std::to_string(task.instance));
        } else {
            click("useridscreen_name");
            type(scenario == "reader" ? "reader" : scenario == "limited" ? "limited" : "admin");
            click("useridscreen_code");
            type(scenario == "reader" ? "read-code" : scenario == "limited" ? "limited-code" : "fixture-password");
        }
        click("useridscreen_proceed");
        if (scenario == "bad-menu") {
            require(!session.remotePrincipal() && desktop->messages().visible() && desktop->buttons().get("useridscreen_name"),
                    "Failed ordinary menu preparation published a grant or removed UserID");
            continue;
        }
        const std::array pages{2, 4, 6, 7};
        for (unsigned i = 0; i < pages.size(); ++i) {
            const auto id = "menuscreentext " + std::to_string(i) + " " + std::to_string(pages[i]) + " " + target;
            advance(249);
            require(button(id)->bounds.x < 140, "Ordinary menu row arrived before its native boundary");
            advance(1);
            require(button(id)->bounds.x == 140, "Ordinary menu row missed its native 250ms boundary");
        }
        require(session.remotePrincipal() && button("menuscreen_maintitle")->caption == "Example {Labs}" &&
                button("menuscreen_subtitle")->caption == "Internal Services Main Menu" &&
                !desktop->buttons().get("menuscreentext 4 8 " + std::string(target)),
                "Ordinary menu used Uplink's service capabilities");
        capture("menu");
        for (unsigned i = 0; i < pages.size(); ++i) {
            const auto row = button("menuscreentext " + std::to_string(i) + " " + std::to_string(pages[i]) + " " + target);
            require(row->bounds.x == 140 && row->bounds.y == 125 + int(i) * 30, "Ordinary menu motion or row identity differs");
        }
        const auto filesRow = "menuscreentext 0 2 " + std::string(target);
        if (scenario == "limited" || scenario == "custom-denial") {
            require(!session.permitsRemote(RemoteOperation::ListFiles), "Selected ordinary file denial was ignored");
            const auto row = button(filesRow);
            click(filesRow);
            require(desktop->buttons().get(filesRow) == row && !desktop->messages().visible() &&
                    !desktop->buttons().get("fileserverscreen_file 0"), "Denied ordinary row remained clickable");
            continue;
        }
        if (scenario == "reader") {
            click("menuscreentext 3 7 " + std::string(target));
            require(!desktop->messages().visible(), "Ordinary reader's disabled Admin row retained callbacks");
        }
        click("menuscreentext 1 4 " + std::string(target));
        require(desktop->messages().visible(), "Unsupported ordinary record page invented a successful screen");
        click("msgbox_close");
        click(filesRow);
        if (scenario == "bad-files" || scenario == "missing-bank") {
            require(desktop->messages().visible() && desktop->buttons().get(filesRow) &&
                !desktop->buttons().get("fileserverscreen_file 0"), "Failed ordinary file page replaced its menu");
            continue;
        }
        require(button("fileserverscreen_maintitle")->caption == "Example {Labs}" &&
                button("fileserverscreen_subtitle")->caption == "File server" &&
                button("fileserverscreen_file 0")->caption.find("Evidence file") != std::string::npos &&
                button("fileserverscreen_file 2")->caption.find("Uplink test data") != std::string::npos,
                "Ordinary file screen did not use its actual bank and company header");
        capture("files");
        if (scenario == "copy") {
            const auto before = *host.files;
            const auto task = launch(1, "File_Copier");
            click("fileserverscreen_file 0");
            for (int i = 0; i < 1000 && session.fileCopier(task)->phase != FileCopierPhase::Destination; ++i) advance(100);
            require(session.fileCopier(task)->phase == FileCopierPhase::Destination, "Ordinary file download did not complete");
            click("hud_memory");
            advance(1000);
            const auto slot = session.state()->gateway.files.findPlacement(evidence);
            require(slot && *slot < 48, "Copied file has no visible destination");
            click("memory_block " + std::to_string(*slot));
            const auto *copied = session.state()->gateway.files.atMemory(*slot);
            require(copied && copied->data == evidence && *host.files == before, "Ordinary copy changed its source or lost Data");
            click("hud_memory");
        }
        click("fileserverscreen_click 1 " + std::string(target));
        advance(1000);
        require(desktop->buttons().get(filesRow) && session.remotePrincipal(), "Ordinary file return lost the menu or authority");
        click("worldmap_connect");
        require(!session.state()->connected && !session.remotePrincipal() && !session.security(), "Ordinary disconnect retained access");
        require(!desktop->takeError(), "Ordinary target journey retained an unexpected controller error");
        if (scenario == "copy") {
            const auto inventory = session.state()->gateway.files;
            session.save(*shared->sessions, *shared->content);
            desktop.reset();
            auto restore = prepareSession(*shared->sessions, *shared->content, profile, {});
            session.publish(restore, *shared->content);
            require(session.state()->gateway.files == inventory && session.state()->findComputer(target) &&
                    !session.remotePrincipal() && session.tasks()->snapshot().empty(), "Restore lost ordinary copy or retained transient access");
        }
    }
}
}
int main(int argc, char **argv) {
    try {
        if (argc != 5) throw std::invalid_argument("Expected ROOT DATA BASE FONT");
        run(fs::path(argv[1]), fs::path(argv[2]), fs::path(argv[3]), fs::path(argv[4]));
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
