// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <nlohmann/json.hpp>
#include <set>

using namespace HackerElite;
namespace {
void check(bool value) {
    if (!value) throw std::runtime_error(SDL_GetError());
}
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
std::string utf8(const std::filesystem::path &path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}
using Files = std::map<std::filesystem::path, std::pair<std::vector<std::uint8_t>, std::filesystem::file_time_type>>;
Files diskSnapshot(const std::filesystem::path &root) {
    Files result;
    for (const auto &entry : std::filesystem::recursive_directory_iterator(root))
        if (entry.is_regular_file())
            result[entry.path().lexically_relative(root)] = {Detail::readFile(entry.path(), 4 * 1024 * 1024),
                                                             entry.last_write_time()};
    return result;
}
void run(const std::filesystem::path &root, const std::filesystem::path &data, const std::filesystem::path &base,
         const std::filesystem::path &font, const std::filesystem::path &ledgerPath, std::string variant,
         const std::filesystem::path &retail) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Internal Services Help", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));

    using Json = nlohmann::json;
    const auto bytes = Detail::readFile(ledgerPath, 1024 * 1024);
    const auto ledger = Json::parse(bytes);
    std::map<int, Json> nodes;
    for (const auto &page : ledger.at("pages"))
        nodes.emplace(page.at("page").get<int>(), page);
    for (const auto scenario : {"default", "pseudo", "translated", "bad-entry", "bad-document", "overflow", "denied",
                                "stale", "mail-preflight"}) {
        const std::string test = scenario;
        std::cout << "Checking " << test << '\n';
        const auto home = root / (test + "-profiles");
        std::filesystem::create_directory(home);
        std::vector<std::string> arguments{"test",       "--login",  variant,      utf8(retail.empty() ? root : retail),
                                           utf8(data),   utf8(base), "--profiles", utf8(home),
                                           "--fallback", utf8(font), "--locale",   test == "pseudo" ? "en-xa" : "en"};
        if (test != "default" && test != "pseudo" && test != "stale")
            arguments.insert(arguments.end(), {"--pack", utf8(root / test)});
        std::vector<char *> argv;
        for (auto &value : arguments)
            argv.push_back(value.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        OnboardingProfile profile{{"Agent", "help-page-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot create Help profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(*shared->content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                          SessionRandom(12345));
        state.bootComplete = true;
        state.draft = {"preserved@fixture", "Retained draft", "Résumé in the retained draft", {}};
        state.draft.attachment = FileData{"Retained evidence", 1, 1, 0, 0, 1, 0};
        state.draft.claims = {
            {state.missions.front().id, formatSessionText(*shared->content, "en", state.missions.front().description)}};
        shared->sessions->save(state, *shared->content);
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
        const auto disk = diskSnapshot(home);
        auto desktopOwner =
            std::make_unique<Desktop>(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        auto &desktop = *desktopOwner;
        desktop.start(0);
        std::uint32_t now = 1000;
        const auto button = [&](std::string_view id) {
            auto b = desktop.buttons().get(id);
            if (!b)
                throw std::runtime_error(test + ": missing " + std::string(id) + ": " +
                                         desktop.takeError().value_or("no controller error"));
            return b;
        };
        const auto click = [&](std::string_view id) {
            const auto b = button(id);
            float x, y;
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &x, &y));
            SDL_Event e{};
            e.type = SDL_EVENT_MOUSE_MOTION;
            e.motion.windowID = SDL_GetWindowID(window.get());
            e.motion.x = x;
            e.motion.y = y;
            desktop.event(e, ++now);
            e = {};
            e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
            e.button.windowID = SDL_GetWindowID(window.get());
            e.button.button = SDL_BUTTON_LEFT;
            e.button.x = x;
            e.button.y = y;
            desktop.event(e, ++now);
            e.type = SDL_EVENT_MOUSE_BUTTON_UP;
            desktop.event(e, ++now);
        };
        const auto advance = [&](std::uint32_t elapsed) {
            desktop.update(now += elapsed);
            desktop.draw();
            check(SDL_RenderPresent(renderer.get()));
        };
        const auto snapshot = [&] { return encodeSessionRecord(*session.state(), *shared->content); };

        const auto key = [&](SDL_Keycode value, SDL_WindowID id) {
            SDL_Event e{};
            e.type = SDL_EVENT_KEY_DOWN;
            e.key.windowID = id;
            e.key.key = value;
            desktop.event(e, ++now);
        };
        const auto frame = [&] {
            desktop.draw();
            auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
            check(bool(pixels));
            return pixels;
        };
        click("okbutton 0 0 127.0.0.1");
        advance(1000);
        const auto link = std::ranges::find(session.state()->links, "128.185.0.8");
        require(link != session.state()->links.end(), "Missing Internal Services link");
        click("linksscreen_link " + std::to_string(link - session.state()->links.begin()));
        for (unsigned i = 0; i < 15 && desktop.buttons().get("dialler.number"); ++i)
            advance(110);
        click("useridscreen_code 0");
        advance(5000);
        click("useridscreen_proceed");
        advance(1500);
        require(session.remotePrincipal() && (test == "denied" || session.permitsRemote(RemoteOperation::ReadHelp)),
                "Login did not grant Help permission");
        const auto menu = button("menuscreentext 6 20 128.185.0.8");
        auto before = snapshot();
        click(menu->id());
        if (test == "denied") {
            require(desktop.buttons().contains(menu) && !desktop.messages().visible(),
                    "Denied Help row retained an action");
            bool rejected = false;
            try {
                HelpPage forbidden(*renderer, *shared, desktop.buttons(), desktop.messages(), session, now);
            } catch (const std::exception &why) {
                rejected = std::string_view(why.what()).find("requires current Internal Services access") !=
                           std::string_view::npos;
            }
            require(rejected && snapshot() == before && diskSnapshot(home) == disk,
                    "Direct Help preparation bypassed selected permission");
            continue;
        }
        if (test == "bad-entry") {
            require(desktop.buttons().contains(menu) && desktop.messages().visible() &&
                        !desktop.buttons().get("menuscreeninterface"),
                    "Failed Help entry replaced the prior menu or leaked controls");
            require(snapshot() == before && diskSnapshot(home) == disk, "Failed Help entry changed world or storage");
            continue;
        }
        if (desktop.buttons().contains(menu))
            throw std::runtime_error("Help entry failed: " + desktop.takeError().value_or("none"));
        const auto settle = [&] { advance(1000); };
        const auto optionId = [](const char *prefix, int i, int page) {
            return std::string(prefix) + " " + std::to_string(i) + " " + std::to_string(page) + " 128.185.0.8";
        };
        const auto expected = [&](const Json &node, const char *field) {
            return shared->content->catalogs()
                .lookup(shared->locale,
                        "org.hackerelite.base:remote.help." + node.at("id").get<std::string>() + "." + field)
                .message.text;
        };
        if (test == "mail-preflight") {
            advance(1000);
            click(optionId("menuscreentext", 0, 40));
            advance(1000);
            click(optionId("menuscreentext", 1, 42));
            advance(500);
            const auto document = button("messagescreen_message");
            const auto caption = document->caption;
            (void)desktop.takeSoundCommands();
            click("messagescreen_mailme");
            require(desktop.messages().visible() && desktop.buttons().contains(document) &&
                        document->caption == caption && snapshot() == before && diskSnapshot(home) == disk &&
                        !desktop.buttons().get("hud_message 1"),
                    "Late notification failure published a document or replaced/restarted its page");
            const auto failure = desktop.takeError().value_or("none");
            require(failure != "none", "Late document failure was not reported");
            for (const auto &sound : desktop.takeSoundCommands())
                if (const auto *play = std::get_if<PlaySound>(&sound))
                    require(play->resource != "sounds/newmail.wav", "Failed receipt published its arrival cue");
            click("msgbox_close");
            click("messagescreen_click 40 128.185.0.8");
            advance(1000);
            click(optionId("menuscreentext", 2, 43));
            click("messagescreen_mailme");
            require(!desktop.messages().visible() && session.state()->messages.size() == 2 &&
                        session.state()->messages.back().id == 2 &&
                        session.state()->messages.back().body.key ==
                            "org.hackerelite.base:remote.help.getting-started.connection.body" &&
                        session.state()->draft.subject == "Retained draft" && diskSnapshot(home) == disk,
                    "Document retry did not recover with its original next identity/draft/storage");
            continue;
        }
        if (test == "bad-document" || test == "overflow" || test == "stale") {
            settle();
            click(optionId("menuscreentext", 0, 40));
            settle();
            const auto previous = button("menuscreen_subtitle");
            const int target = test == "overflow" ? 42 : 41;
            if (test == "stale") {
                click(optionId("menuscreenimage", 1, 42));
                advance(1000);
                const auto old = button("messagescreen_mailme");
                auto disconnect = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
                session.commitConnection(disconnect);
                const auto after = snapshot();
                desktop.buttons().activate(old->id());
                desktop.buttons().activate("messagescreen_click 40 128.185.0.8");
                require(snapshot() == after && !desktop.messages().visible(), "Stale Help control retained actions");
                session.reset();
                desktop.buttons().activate(old->id());
                continue;
            }
            click(optionId("menuscreentext", target == 41 ? 0 : 1, target));
            require(desktop.buttons().contains(previous) && desktop.messages().visible() &&
                        !desktop.buttons().get("messagescreen_message"),
                    "Failed document preparation lost the category or leaked controls");
            const auto why = desktop.takeError().value_or("none");
            if (test == "overflow" && why.find("does not fit") == std::string::npos)
                throw std::runtime_error("Overflow failed for an unrelated reason: " + why);
            click("msgbox_close");
            const int good = target == 41 ? 42 : 41;
            click(optionId("menuscreenimage", good == 41 ? 0 : 1, good));
            advance(2000);
            require(button("messagescreen_message")->caption == expected(nodes.at(good), "body"),
                    "Help could not navigate after rollback");
            require(snapshot() == before && diskSnapshot(home) == disk,
                    "Failed/retired Help page changed world/draft/storage");
            continue;
        }
        std::set<int> visited;
        const auto bodyInk = [&](Desktop &view, SDL_Rect bounds) {
            const auto color = shared->assets->theme.color("DefaultText").rgb();
            view.draw();
            auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
            check(bool(pixels));
            unsigned count = 0;
            for (int y = bounds.y; y < bounds.y + bounds.h; ++y)
                for (int x = bounds.x; x < bounds.x + bounds.w; ++x) {
                    Uint8 r, g, b, a;
                    check(SDL_ReadSurfacePixel(pixels.get(), x, y, &r, &g, &b, &a));
                    if (std::abs(int(r) - color.r) <= 3 && std::abs(int(g) - color.g) <= 3 &&
                        std::abs(int(b) - color.b) <= 3)
                        ++count;
                }
            return count;
        };
        std::function<void(int)> visit;
        visit = [&](int page) {
            require(visited.emplace(page).second, "Help graph revisited a forward page");
            const auto &node = nodes.at(page);
            if (node.at("kind") == "menu") {
                require(button("menuscreen_subtitle")->caption == expected(node, "subtitle") &&
                            !desktop.buttons().get("messagescreen_message"),
                        "Help opened the wrong category");
                const auto entered = now;
                const auto &options = node.at("options");
                const auto stride = 1000 / options.size();
                desktop.update(now = entered + std::uint32_t(stride * 300 / 440));
                require(button(optionId("menuscreentext", 0, options[0].at("page").get<int>()))->bounds.x < 0,
                        "Negative-origin probe missed its motion boundary");
                const auto background = shared->assets->theme.color("Background").rgb();
                auto pixels = frame();
                for (int y = 120; y < 150; ++y)
                    for (int x = 8; x < 85; ++x) {
                        Uint8 r, g, b, a;
                        check(SDL_ReadSurfacePixel(pixels.get(), x, y, &r, &g, &b, &a));
                        require(r == background.r && g == background.g && b == background.b,
                                "Help menu drew a row with a negative origin");
                    }
                for (std::size_t i = 0; i < options.size(); ++i) {
                    const auto id = optionId("menuscreenimage", int(i), options[i].at("page").get<int>());
                    desktop.update(now = entered + std::uint32_t((i + 1) * stride - 1));
                    require(button(id)->bounds.x < 100, "Help menu row arrived before its native boundary");
                    desktop.update(now = entered + std::uint32_t((i + 1) * stride));
                    require(button(id)->bounds.x == 100 && button(id)->bounds.y == 130 + 30 * int(i),
                            "Help menu row missed its native boundary");
                }
                key(SDLK_RETURN, SDL_GetWindowID(window.get()));
                key(SDLK_ESCAPE, SDL_GetWindowID(window.get()));
                require(button("menuscreen_subtitle")->caption == expected(node, "subtitle"),
                        "Help menu acquired a Return/Escape action");
                for (std::size_t i = 0; i < options.size(); ++i) {
                    const auto target = options[i].at("page").get<int>();
                    if (target == 1 || visited.contains(target)) continue;
                    click(optionId(i % 2 ? "menuscreentext" : "menuscreenimage", int(i), target));
                    visit(target);
                    settle();
                    require(button("menuscreen_subtitle")->caption == expected(node, "subtitle"),
                            "Help child returned to a different category");
                }
                const auto last = options.size() - 1;
                click(optionId("menuscreentext", int(last), options[last].at("page").get<int>()));
            } else {
                const auto parent = node.at("next").get<int>();
                const auto back = "messagescreen_click " + std::to_string(parent) + " 128.185.0.8";
                auto entered = now;
                const auto id = node.at("id").get<std::string>();
                const auto deliver = [&] {
                    const auto original = *session.state();
                    const auto visible = button("messagescreen_message");
                    const auto caption = visible->caption;
                    (void)desktop.takeSoundCommands();
                    click("messagescreen_mailme");
                    const auto &receipt = session.state()->messages.back();
                    require(!desktop.messages().visible() && desktop.buttons().contains(visible) &&
                                visible->caption == caption && receipt.to == "PLAYER" &&
                                receipt.id == original.mail->nextMessageId && receipt.date == original.date &&
                                receipt.sender == "Uplink Internal Services System" &&
                                receipt.subject.key == "org.hackerelite.base:remote.help." + id + ".subtitle" &&
                                receipt.body.key == "org.hackerelite.base:remote.help." + id + ".body" &&
                                formatSessionText(*shared->content, shared->locale, receipt.body) ==
                                    expected(node, "body"),
                            "Help did not deliver the complete localizable document while retaining its page/reveal");
                    auto after = original;
                    after.messages.push_back(receipt);
                    ++after.mail->nextMessageId;
                    require(snapshot() == encodeSessionRecord(after, *shared->content) && diskSnapshot(home) == disk,
                            "Help receipt changed more than inbox state or wrote storage");
                    require(desktop.buttons().get("hud_message " + std::to_string(after.messages.size() - 1)) !=
                                nullptr,
                            "Help receipt did not publish its notification");
                    unsigned arrivals = 0;
                    for (const auto &sound : desktop.takeSoundCommands())
                        if (const auto *play = std::get_if<PlaySound>(&sound)) {
                            if (play->resource == "sounds/newmail.wav") ++arrivals;
                            require(play->resource != "sounds/success.wav", "Help receipt added a success cue");
                        }
                    require(arrivals == 1, "Help receipt did not publish exactly one normal arrival cue");
                    before = snapshot();
                };
                require(button("messagescreen_subtitle")->caption == expected(node, "subtitle") &&
                            button("messagescreen_message")->caption.empty() &&
                            !desktop.buttons().get("menuscreeninterface"),
                        "Help document skipped reveal or retained category controls");
                if (page == 41) {
                    key(SDLK_KP_ENTER, SDL_GetWindowID(window.get()));
                    require(!desktop.buttons().get("messagescreen_message"), "Early Return waited for reveal");
                    settle();
                    click(optionId("menuscreentext", 0, 41));
                    entered = now;
                }
                key(SDLK_ESCAPE, SDL_GetWindowID(window.get()));
                key(SDLK_RETURN, SDL_GetWindowID(window.get()) + 1);
                session.state()->speed = 0;
                key(SDLK_RETURN, SDL_GetWindowID(window.get()));
                session.state()->speed = 1;
                require(desktop.buttons().get("messagescreen_message") && !desktop.messages().visible(),
                        "Document Escape, foreign or paused Return changed pages");
                if (page == 42) deliver();
                desktop.update(now = entered + 1999);
                require(button("messagescreen_message")->caption != expected(node, "body"),
                        "Help body completed before 2000ms");
                (void)TextBuffer(shared->data, button("messagescreen_message")->caption);
                advance(1);
                const auto shown = button("messagescreen_message");
                require(shown->caption == expected(node, "body") && bodyInk(desktop, shown->bounds) > 8,
                        "Help body text is incomplete or absent from final frame");
                const bool localized = test == "pseudo" || (test == "translated" && page == 41);
                if (!localized) {
                    const SDL_Rect native{50, 120, 400, 245};
                    require(SDL_RectsEqual(&shown->bounds, &native) && button(back)->bounds.y == 370 &&
                                button(back)->bounds.w == 80,
                            "Reference Help geometry differs");
                    require(shown->caption == node.at("body").get<std::string>(),
                            "Native Help bytes differ from recovered source");
                } else
                    require(shown->bounds.w == 640 && shown->bounds.h >= 245 &&
                                button(back)->bounds.y == shown->bounds.y + shown->bounds.h + 5 &&
                                button(back)->bounds.y + 20 < 690,
                            "Localized Help layout is not measured/bounded");
                const bool mail = node.at("mail").get<bool>();
                require(bool(desktop.buttons().get("messagescreen_mailme")) == mail,
                        "Help mail control differs from native flag");
                if (mail) {
                    deliver();
                    if (page == 42) deliver();
                    const auto &catalogs = shared->content->catalogs();
                    require(desktop.messages().show(
                                catalogs.lookup(shared->locale, "org.hackerelite.base:ui.action.failed.title"),
                                catalogs.lookup(shared->locale, "org.hackerelite.base:ui.action.failed.body"), now),
                            "Cannot open modal Help fixture");
                    const auto original = snapshot();
                    key(SDLK_RETURN, SDL_GetWindowID(window.get()));
                    require(desktop.buttons().contains(shown) && snapshot() == original,
                            "Modal Help Return navigated or changed the world");
                    click("msgbox_close");
                }
                if (page == 42) {
                    auto pixels = frame();
                    check(SDL_SaveBMP(pixels.get(), utf8(root / (test + "-help.bmp")).c_str()));
                }
                if (page % 2)
                    key(SDLK_RETURN, SDL_GetWindowID(window.get()));
                else
                    click(back);
            }
            require(snapshot() == before && diskSnapshot(home) == disk,
                    "Help navigation changed world/draft or stored profiles");
        };
        visit(20);
        require(visited.size() == 29, "Help did not visit every native page");
        require(desktop.buttons().get(menu->id()) && !desktop.buttons().get("menuscreeninterface") &&
                    !desktop.buttons().get("messagescreen_message"),
                "Help did not return to authenticated main menu");
        require(!desktop.takeError(), "Help reported an unexpected failure");
        if (test == "default") {
            session.save(*shared->sessions, *shared->content);
            const auto saved = diskSnapshot(home);
            desktopOwner.reset();
            shared->locale = "en-xa";
            shared->localized = true;
            GameSession restored;
            auto reopening = prepareSession(*shared->sessions, *shared->content, profile, {});
            restored.publish(reopening, *shared->content);
            Desktop reader(*renderer, *shared, restored, *restored.state(), 0, Desktop::Entry::Restored);
            reader.start(0);
            reader.update(1000);
            reader.buttons().activate("hud_message 1");
            reader.update(1100);
            reader.update(4000);
            const auto &receipt = restored.state()->messages[1];
            const auto body = reader.buttons().get("email_body box");
            require(body && bodyInk(reader, body->bounds) > 8 &&
                        body->caption.find(formatSessionText(*shared->content, "en-xa", receipt.body)) !=
                            std::string::npos &&
                        receipt.sender == "Uplink Internal Services System" &&
                        restored.state()->draft == session.state()->draft && diskSnapshot(home) == saved,
                    "Saved Help receipt did not reopen through localized MailReader without draft/storage changes");
            auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
            check(bool(pixels));
            check(SDL_SaveBMP(pixels.get(), utf8(root / "default-receipt-reloaded-help.bmp").c_str()));
        }
    }
}
} // namespace
int main(int argc, char **argv) {
    try {
        require(argc == 6 || argc == 8, "Expected root, ICU, base, font, ledger and optional retail variant/root");
        run(argv[1], argv[2], argv[3], argv[4], argv[5], argc == 8 ? argv[6] : "macos", argc == 8 ? argv[7] : "");
        std::cout << "Help pages, checked receipts, localized reload, native input and rollback passed\n";
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
