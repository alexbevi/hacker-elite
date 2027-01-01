// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "app/desktop.h"
#include "company_world_fixture.h"
#include "game/game_date.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <array>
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
void publishDeletionReport(GameSession &session, bool custom) {
    auto &state = *session.state();
    const auto due = GameDate::fromFields({2010, 4, 8, 1, 1, 1})->seconds();
    auto &events = state.worldSchedule->events;
    for (auto &event : events)
        event.date = isStatelessPackEvent(event, "hacker-elite", "recent-hack-check") ? due : due + 86400;
    std::ranges::sort(events, {}, [](const auto &event) { return std::pair{event.date, event.sequence}; });
    state.loanInterestNext = due + 86400;
    state.date = due + 1;
    state.worldNextUpdate = due - 1;
    auto &source = *std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address);
    source.recentHacks = {3, 0, 8};
    auto update = session.prepareWorldUpdate();
    session.commitSecurity(update);
    require(source.recentHacks.recent == (custom ? 3 : 1), "Recent-hack event did not run before the deletion report");
    source.files->format();
    auto deletion = session.prepareSecurityReset();
    session.commitSecurity(deletion);
    const auto &story = state.news->front();
    require(story.type == 3 && story.data1 == Test::companyInternal && story.details &&
                std::get<std::string>(std::get<SessionText>(*story.details).arguments.at("occurrence")) ==
                    (custom ? "again" : "first"),
            "Deletion report did not use the selected recent-hack result");
}
void run(const std::filesystem::path &root, const std::filesystem::path &data, const std::filesystem::path &base,
         const std::filesystem::path &font, const std::filesystem::path &ledgerPath, std::string variant,
         const std::filesystem::path &retail, bool newsMode) {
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
    const auto scenarios = newsMode ? std::vector{"default", "news-custom", "denied", "guide", "empty-news", "reload"} :
        std::vector{"default", "fallback", "translated", "bad-entry", "bad-document", "overflow", "denied",
                    "stale", "mail-preflight", "guide", "reload"};
    const bool benchmark = !newsMode && std::getenv("HE_BENCHMARK_EDITS");
    for (const auto scenario : scenarios) {
        if (benchmark && std::string_view(scenario) != "reload") continue;
        const std::string test = scenario;
        std::cout << "Checking " << test << '\n';
        const auto home = root / (test + "-profiles");
        std::filesystem::create_directory(home);
        std::vector<std::string> arguments{"test",       "--login",  variant,      utf8(retail.empty() ? root : retail),
                                           utf8(data),   utf8(base), "--profiles", utf8(home),
                                           "--fallback", utf8(font), "--locale",   test == "fallback" ? "fr" : "en"};
        if (test != "default" && test != "fallback" && test != "stale" && test != "empty-news")
            arguments.insert(arguments.end(), {"--pack", utf8(root / test)});
        const bool reloadReport = !newsMode && retail.empty() && test == "default";
        if (reloadReport) arguments.insert(arguments.end(), {"--pack", utf8(root / "briefing")});
        if (test == "reload" || reloadReport)
            arguments.insert(arguments.end(), {"--dev-pack", utf8(root / "editable")});
        std::vector<char *> argv;
        for (auto &value : arguments)
            argv.push_back(value.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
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
        if (newsMode) {
            Test::addCompanyWorld(state);
            state.news.emplace();
            for (unsigned i = 0; i < 11; ++i)
                state.news->push_back({state.date - i * 86400, 0, "", "", "Archive report " + std::to_string(i)});
            state.news->back().details = "Résumé du dernier rapport.";
            state.news->back().date = state.date - 40 * 86400;
        }
        if (!newsMode && (test == "default" || test == "denied")) {
            state.setCampaignProgramVersion("faith", 0.2f);
            state.setCampaignProgramVersion("revelation", 1.0f);
            state.campaignVersionReport = SessionState::legacyCampaignVersionReport();
            state.campaignState.set(baseCampaignOwner, campaignVersionReportEntriesKey, 2);
        }
        shared->sessions->save(state, *shared->content);
        GameSession session;
        const auto resources = newsMode ? shared->resources->reader() : Resources::Reader{};
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {}, {}, nullptr, resources);
        session.publish(opening, *shared->content);
        if (newsMode) {
            publishDeletionReport(session, test == "news-custom");
            session.save(*shared->sessions, *shared->content);
            auto reload = prepareSession(*shared->sessions, *shared->content, profile, {}, {}, nullptr, resources);
            session.publish(reload, *shared->content);
        }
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
        const auto press = [&](std::string_view id) {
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
            return e;
        };
        const auto click = [&](std::string_view id) {
            const auto release = press(id);
            desktop.event(release, ++now);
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
        if (test == "reload") {
            namespace fs = std::filesystem;
            const auto windowId = SDL_GetWindowID(window.get());
            const auto menu = newsMode ? "menuscreentext 0 11 128.185.0.8" : "menuscreentext 6 20 128.185.0.8";
            const auto source = root / "reload/live.lua";
            const auto catalog = root / "editable/locales/en.json";
            const auto manifest = root / "editable/manifest.json";
            const auto copy = [&](const char *file, const fs::path &destination) {
                fs::copy_file(root / file, destination, fs::copy_options::overwrite_existing);
            };
            session.state()->speed = 0;
            const auto before = snapshot();
            click(menu);
            const auto original = button(newsMode ? "bulletin_0" : "guide.read");
            if (benchmark) {
                for (unsigned trial = 0; trial < 6; ++trial) {
                    const bool moved = trial % 2 == 0;
                    const auto start = SDL_GetTicksNS();
                    copy(moved ? "moved.lua" : "original.lua", source);
                    key(SDLK_F5, windowId);
                    advance(0);
                    const auto elapsed = SDL_GetTicksNS() - start;
                    require(button("guide.read")->bounds.x == (moved ? 205 : 155) && !desktop.takeError(),
                            "Reload did not present the edited layout");
                    std::cout << "Help reload " << trial << " " << elapsed / 1e6 << " ms\n";
                }
                require(snapshot() == before && diskSnapshot(home) == disk, "Reload changed the session");
                continue;
            }
            copy("preview.lua", source);
            copy("edited.json", catalog);
            key(SDLK_F5, windowId + 1);
            require(desktop.buttons().contains(original), "Reload accepted input from another window");
            const auto release = press(original->id());
            desktop.takeSoundCommands();
            key(SDLK_F5, windowId);
            const auto accepted = button("preview.exit");
            desktop.event(release, ++now);
            require(desktop.buttons().contains(accepted), "Old mouse release closed the new view");
            require(!desktop.buttons().contains(original) && accepted->bounds.x == 40 &&
                        accepted->caption == "Live edit" && (!newsMode || button("preview_0")->caption == "Live edit") &&
                        desktop.takeSoundCommands().empty() && !desktop.messages().visible(),
                    "Reload lost edited geometry or text, replayed a cue or delivered the old release");
            const auto reject = [&](std::string_view expected) {
                key(SDLK_F5, windowId);
                const auto reason = desktop.takeError().value_or("no error");
                if (reason.find(expected) == reason.npos) throw std::runtime_error("Unexpected reload failure: " + reason);
                require(desktop.messages().visible() && desktop.buttons().contains(accepted) &&
                            !desktop.buttons().get("partial") && snapshot() == before && diskSnapshot(home) == disk,
                        "Rejected view leaked controls, world state or writes");
                key(SDLK_F5, windowId);
                require(!desktop.takeError() && desktop.messages().visible(), "Reload bypassed modal input");
                click("msgbox_close");
            };
            const auto entry = root / "editable/src/app/main.lua";
            copy("removed.lua", entry);
            reject("no longer registered");
            copy("missing.lua", entry);
            reject("reload:missing");
            if (!newsMode) {
                copy("forbidden.lua", entry);
                reject("Collection unavailable");
                copy("checkout.lua", entry);
                reject("Collection unavailable");
                copy("mixed.lua", entry);
                reject("Expected one named view source");
            }
            fs::copy_file(base / "src/app/main.lua", entry, fs::copy_options::overwrite_existing);
            copy("broken.lua", source);
            reject("live.lua");
            copy("rejected.lua", source);
            reject("failed preview");
            copy("preview.lua", source);
            if (newsMode) {
                const auto dates = root / "reload/dates.json";
                copy("missing-preview-date.json", dates);
                reject("reload:story-date");
                copy("preview-dates.json", dates);
            }
            copy("broken.lua", catalog);
            reject("locales/en.json");
            copy("edited.json", catalog);
            copy("changed.json", manifest);
            reject("Gameplay changed");
            fs::copy_file(base / "manifest.json", manifest, fs::copy_options::overwrite_existing);
            fs::copy_file(base / "locales/en.json", catalog, fs::copy_options::overwrite_existing);
            key(SDLK_F5, windowId);
            require(!desktop.buttons().contains(accepted) && button("preview.exit")->caption ==
                        shared->content->catalogs().lookup("en", "hacker-elite:remote.help.gateways.title").message.text,
                    "Catalog-only reload did not recover");
            copy("broken.lua", source);
            click("preview.exit");
            advance(1500);
            click(menu);
            require(bool(desktop.buttons().get("preview.exit")), "Reopening lost the accepted view");
            copy("router.lua", entry);
            key(SDLK_F5, windowId);
            require(desktop.buttons().get(original->id()) && !desktop.buttons().get("preview.exit"),
                    "An entry edit did not select a different view");
            key(SDLK_ESCAPE, windowId);
            if (!newsMode) {
                require(bool(desktop.buttons().get("guide.article")), "The edited entry lost its key mapping");
                key(SDLK_RETURN, windowId);
            }
            require(desktop.buttons().get(menu) && !desktop.takeError() && snapshot() == before && diskSnapshot(home) == disk,
                    "Reopen lost accepted routing or reload changed simulation or storage");
            continue;
        }
        if (newsMode) {
            if (test == "empty-news") session.state()->news.reset();
            const auto menu = button("menuscreentext 0 11 128.185.0.8");
            session.state()->speed = 0;
            const auto before = snapshot();
            click(menu->id());
            if (test == "denied") {
                require(!session.permitsRemote(RemoteOperation::ReadNews) && desktop.buttons().contains(menu) &&
                            !desktop.buttons().get("news_exit") && snapshot() == before && diskSnapshot(home) == disk,
                        "Denied News control opened a reader");
                continue;
            }
            if (test == "empty-news") {
                auto &world = *session.state();
                const auto body = button("news_details box");
                require(body->caption == "News history is unavailable.", "Missing history lost its explanation");
                world.news.emplace();
                advance(0);
                require(body->caption == "No reports have been published.", "Empty archive looked unavailable");
                world.news->push_back({world.date, 0, "", "", ""});
                world.news->push_back({world.date, 0, "", "", "Blank", ""});
                const auto populated = snapshot();
                advance(0);
                require(body->caption.empty() && button("news_item_0")->caption == "Untitled report",
                        "New headlines did not clear the empty state or supply a missing title");
                click("news_item_0");
                advance(2000);
                require(body->caption == "This report has no article text.", "Missing article lost its explanation");
                click("news_item_1");
                advance(2000);
                require(body->caption.empty() && snapshot() == populated && diskSnapshot(home) == disk,
                        "Allocated empty article became missing or changed the world");
                continue;
            }
            const auto &story = session.state()->news->front();
            const auto caption = [&](const SessionNewsText &value) {
                if (const auto *literal = std::get_if<std::string>(&value)) return *literal;
                return formatSessionText(*shared->content, shared->locale, std::get<SessionText>(value));
            };
            if (test == "guide") {
                const auto first = button("bulletin_0");
                key(SDLK_F5, SDL_GetWindowID(window.get()));
                require(desktop.buttons().contains(first) && !desktop.messages().visible(), "Reload active without opt-in");
                const auto article = button("story box");
                require(first->bounds.x == 44 && first->bounds.y == 92 && first->caption == "Archive report 0" &&
                            button("bulletin_1")->caption == caption(story.headline) &&
                            !desktop.buttons().get("news_exit") && !desktop.buttons().get("bulletin_2"),
                        "List replacement did not control geometry, order and visible count");
                click("bulletin_0");
                advance(50);
                require(article->caption == "Archive report 0", "Replacement selection or duration was ignored");
                click("bulletin.hidden");
                require(desktop.messages().visible() && desktop.takeError().value_or("").find("Row is not visible") != std::string::npos &&
                            article->caption == "Archive report 0" && desktop.buttons().contains(first),
                        "A replacement selected an undisplayed report or lost the open article");
                click("msgbox_close");
                click("scrolldown bulletins");
                require(first->caption == "Archive report 1" && article->caption == "Archive report 0",
                        "List refresh replaced the selected document");
                click("scrolldown bulletins");
                const auto error = desktop.takeError().value_or("no error");
                if (error.find("reject list after staging") == error.npos)
                    throw std::runtime_error("Unexpected list failure: " + error);
                require(desktop.messages().visible() && first->caption == "Archive report 1" &&
                            article->caption == "Archive report 0" && desktop.buttons().contains(first),
                        "Rejected refresh published a partial list or reset the document");
                click("msgbox_close");
                click("scrollup bulletins");
                require(first->caption == "Archive report 0", "Rejected scroll retained the candidate thumb position");

                const auto original = session.state()->news->at(1).headline;
                session.state()->news->at(1).headline = std::string{};
                advance(0);
                const auto failure = desktop.takeError().value_or("");
                require(desktop.messages().visible() && failure.find("reject empty headline") != std::string::npos &&
                            first->caption == "Archive report 0", "Rejected archive update changed the visible rows");
                click("msgbox_close");
                advance(0);
                require(!desktop.messages().visible() && !desktop.takeError(), "Rejected update retried without a change");
                session.state()->news->at(1).headline = std::string("Corrected");
                advance(0);
                require(first->caption == "Corrected" && article->caption == "Archive report 0",
                        "Same-size archive correction did not recover the list and preserve the article");
                session.state()->news->at(1).headline = original;
                advance(0);
                key(SDLK_RETURN, SDL_GetWindowID(window.get()));
                require(!desktop.buttons().contains(first) && desktop.buttons().get(menu->id()) &&
                            !desktop.buttons().get("story box") && !desktop.buttons().get("scrollup bulletins") &&
                            snapshot() == before && diskSnapshot(home) == disk,
                        "Replacement exit leaked controls or changed saved state");
                continue;
            }
            const auto first = button("news_item_0");
            const auto last = button("news_item_9");
            const auto rail = button("scrollup news_scroll");
            const auto body = button("news_details box");
            const auto exit = button("news_exit");
            const auto articleRail = button("scrolldown news_details");
            const auto dateHeader = button("news_date");
            const auto subjectHeader = button("news_subject");
            require(first->caption == caption(story.headline), "News changed saved headline order");
            require(dateHeader->caption == "Date" && subjectHeader->caption == "Subject" && exit->caption == "Exit News",
                    "The News column or exit labels changed");
            require(dateHeader->bounds.y == subjectHeader->bounds.y && dateHeader->bounds.x == first->bounds.x &&
                        dateHeader->bounds.x + dateHeader->bounds.w <= subjectHeader->bounds.x &&
                        dateHeader->bounds.y + dateHeader->bounds.h <= first->bounds.y &&
                        first->bounds.x == body->bounds.x && first->bounds.y == rail->bounds.y &&
                        first->bounds.x + first->bounds.w <= rail->bounds.x &&
                        last->bounds.y + last->bounds.h <= body->bounds.y,
                    "News did not stack the scrolling headlines above the article");
            require(exit->bounds.y == body->bounds.y + body->bounds.h + 1 && exit->bounds.h == 15 &&
                        exit->bounds.x + exit->bounds.w == articleRail->bounds.x + articleRail->bounds.w,
                    "Exit News is not anchored under the right edge of the article scrollbar");
            require(body->caption.empty(), "The reader starts with a selected article");
            const auto nearThemeColor = [&](SDL_Surface &surface, int x, int y, std::string_view name) {
                Uint8 red, green, blue, alpha;
                check(SDL_ReadSurfacePixel(&surface, x, y, &red, &green, &blue, &alpha));
                const auto expected = shared->assets->theme.color(name).rgb();
                return std::abs(red - expected.r) <= 9 && std::abs(green - expected.g) <= 9 &&
                       std::abs(blue - expected.b) <= 9;
            };
            auto unselected = frame();
            const auto second = button("news_item_1")->bounds;
            require(nearThemeColor(*unselected, first->bounds.x + 1, first->bounds.y + 1, "DarkPanelB") &&
                        nearThemeColor(*unselected, first->bounds.x + first->bounds.w - 2,
                                       first->bounds.y + 1, "DarkPanelA") &&
                        nearThemeColor(*unselected, second.x + 1, second.y + 1, "DarkPanelA"),
                    "News rows lost their alternating corner gradients");
            require(nearThemeColor(*unselected, body->bounds.x + 1, body->bounds.y + 1, "PanelBackgroundB") &&
                        nearThemeColor(*unselected, body->bounds.x + body->bounds.w - 2,
                                       body->bounds.y + 1, "PanelBackgroundA") &&
                        nearThemeColor(*unselected, body->bounds.x + body->bounds.w / 2,
                                       body->bounds.y, "PanelBorder"),
                    "The article pane did not use the bordered panel gradient");
            click("news_item_0");
            require(body->caption.empty(), "Selecting a report skipped the reveal");
            const auto details = caption(*story.details);
            advance(600);
            require(!body->caption.empty() && body->caption != details && details.starts_with(body->caption),
                    "The reader did not reveal an article prefix");
            auto partial = frame();
            advance(1400);
            require(body->caption == details, "The full report did not appear after two seconds");
            auto selected = frame();
            require(nearThemeColor(*selected, first->bounds.x + 1, first->bounds.y + 1, "PanelHighlightA") &&
                        nearThemeColor(*selected, first->bounds.x + first->bounds.w - 2,
                                       first->bounds.y + 1, "PanelHighlightB"),
                    "The selected headline did not use the panel highlight gradient");
            if (test == "default")
                check(SDL_SaveBMP(selected.get(), utf8(root / "news-reader.bmp").c_str()));
            Uint8 red, green, blue, a;
            Uint8 oldRed, oldGreen, oldBlue, oldA;
            unsigned changes = 0, partialChanges = 0, completedChanges = 0;
            for (int y = body->bounds.y + 1; y < body->bounds.y + body->bounds.h - 1; ++y)
                for (int x = body->bounds.x + 5; x < body->bounds.x + 330; ++x) {
                    check(SDL_ReadSurfacePixel(selected.get(), x, y, &red, &green, &blue, &a));
                    check(SDL_ReadSurfacePixel(unselected.get(), x, y, &oldRed, &oldGreen, &oldBlue, &oldA));
                    changes += red != oldRed || green != oldGreen || blue != oldBlue;
                    Uint8 midRed, midGreen, midBlue, midAlpha;
                    check(SDL_ReadSurfacePixel(partial.get(), x, y, &midRed, &midGreen, &midBlue, &midAlpha));
                    partialChanges += midRed != oldRed || midGreen != oldGreen || midBlue != oldBlue;
                    completedChanges += midRed != red || midGreen != green || midBlue != blue;
                }
            require(changes > 100 && partialChanges > 100 && completedChanges > 100,
                    "The rendered article did not change during and after the reveal");
            click("scrolldown news_scroll");
            require(first->caption == "Archive report 0" && body->caption == caption(*story.details),
                    "Scrolling one row reordered the archive or displaced the open article");
            auto scrolled = frame();
            require(nearThemeColor(*scrolled, first->bounds.x + 1, first->bounds.y + 1, "DarkPanelA"),
                    "Scrolling changed the parity of the first archive row");
            click("scrolldown news_scroll");
            click("news_item_8");
            advance(200);
            require(!body->caption.empty() && body->caption != "This report has no article text.",
                    "The replacement report did not start its reveal");
            click("news_item_9");
            require(body->caption.empty(), "Changing reports retained the old reveal");
            advance(700);
            const std::string unicode = "Résumé du dernier rapport.";
            require(body->caption.starts_with("Résumé") && body->caption != unicode && unicode.starts_with(body->caption),
                    "The Unicode article revealed an invalid prefix or skipped the animation");
            advance(1300);
            require(body->caption == unicode, "Reader lost a literal Unicode article");
            click("scrollup news_scroll");
            click("scrollup news_scroll");
            require(button("news_item_0")->caption == caption(story.headline) && snapshot() == before &&
                        diskSnapshot(home) == disk && !desktop.takeError(),
                    "Reading changed the news, world or saved profile");
            const auto previousArticle = body->caption;
            auto &world = *session.state();
            auto &news = *world.news;
            const auto beforeCount = news.size();
            if (test == "news-custom") {
                world.setCampaignProgramVersion("revelation", 0.1f);
                world.worldSchedule->insertPlotScene(world.date - 1, {2, 1});
            } else news.insert(news.begin(), {world.date, 0, "", "", "New report", "New article text"});
            auto &events = world.worldSchedule->events;
            std::ranges::find_if(events, Test::matchesScheduledEvent("offer-expiry"))->date = world.date - 1;
            std::ranges::sort(events, {}, [](const auto &event) { return std::pair{event.date, event.sequence}; });
            world.worldNextUpdate = world.date - 1;
            auto housekeeping = session.prepareWorldUpdate();
            session.commitSecurity(housekeeping);
            require(world.news->size() == beforeCount + (test == "news-custom" ? 1 : 0),
                    "Scheduled housekeeping ignored the selected news retention");
            const auto withNewReport = snapshot();
            advance(0);
            require(button("news_item_0")->caption == "New report" && body->caption == previousArticle &&
                        snapshot() == withNewReport && diskSnapshot(home) == disk,
                    "A newly published report displaced the open article or rewrote the save");
            if (test == "news-custom") {
                click("news_item_0");
                advance(2000);
                require(body->caption == "New article text", "The reader lost the scheduled scene's article");
            }
            for (int i = 0; i < 3; ++i) click("scrolldown news_scroll");
            require(last->caption == (test == "news-custom" ? "Archive report 10" : "Archive report 9"),
                    "The reader did not reflect the archived news after housekeeping");
            if (test == "news-custom") key(SDLK_ESCAPE, SDL_GetWindowID(window.get()));
            else click("news_exit");
            advance(1000);
            require(!desktop.buttons().get("news_details box") && desktop.buttons().get(menu->id()) &&
                        session.permitsRemote(RemoteOperation::ReadNews), "News did not return to the authenticated menu");
            continue;
        }
        const auto reportRow = "menuscreentext 8 3 128.185.0.8";
        if (test == "default") {
            require(session.remotePrincipal(), "Login did not grant the report principal");
            const auto principal = *session.remotePrincipal();
            const auto repeatReportRow = "menuscreentext 8 3 128.185.0.8 1";
            require(session.permitsRemote(RemoteOperation::ReadCampaignVersions) &&
                        button("menuscreentext 4 8 128.185.0.8")->bounds.y < button(reportRow)->bounds.y &&
                        button(reportRow)->bounds.y < button(repeatReportRow)->bounds.y &&
                        button(repeatReportRow)->bounds.y < button("menuscreentext 5 12 128.185.0.8")->bounds.y,
                    "The report is outside its fifth-index position in the authenticated menu");
            try {
                RemoteView forbidden(*renderer, {*shared, *shared->content}, desktop.buttons(), desktop.messages(),
                                     session, now, RemoteOperation::ReadHelp,
                                     {"hacker-elite:campaign-versions", {}, "campaign.versions", {}});
                throw std::runtime_error("Help received campaign data");
            } catch (const std::invalid_argument &why) {
                require(std::string_view(why.what()).starts_with("Snapshot unavailable"), "Unexpected snapshot rejection");
            }
            click(reportRow);
            const auto faith = button("campaign-versions-row-0");
            const auto revelation = button("campaign-versions-row-1");
            require(faith->caption == "Version 0.2" && revelation->caption == "Version 1.0" &&
                        faith->bounds.y < revelation->bounds.y && !desktop.buttons().get(reportRow) &&
                        button("campaign-versions-message")->caption.empty(),
                    "The report did not open with the current versions and a blank caption");
            const auto body = shared->content->catalogs().lookup("en", "hacker-elite:remote.internal.versions.body").message.text;
            advance(1999);
            const auto partial = button("campaign-versions-message")->caption;
            require(!partial.empty() && partial != body && body.starts_with(partial), "Report reveal ended early");
            advance(1);
            require(button("campaign-versions-message")->caption == body, "Report reveal missed its deadline");
            if (reloadReport) {
                namespace fs = std::filesystem;
                const auto reload = [&](const char *manifest) {
                    fs::copy_file(root / manifest, root / "briefing/manifest.json", fs::copy_options::overwrite_existing);
                    key(SDLK_F5, SDL_GetWindowID(window.get()));
                };
                const auto epoch = session.remoteAccessEpoch();
                session.state()->setCampaignProgramVersion("faith", 1.25f);
                std::ranges::reverse(session.state()->campaignVersionReport);
                const auto changed = snapshot();
                const auto entry = root / "editable/src/app/main.lua";
                fs::copy_file(root / "router.lua", entry, fs::copy_options::overwrite_existing);
                reload("briefing.json");
                require(desktop.takeError().value_or("").find("Cannot change a data source during reload") != std::string::npos &&
                            desktop.buttons().contains(faith) && session.remoteAccessEpoch() == epoch,
                        "Reload discarded the active report snapshot");
                click("msgbox_close");
                fs::copy_file(base / "src/app/main.lua", entry, fs::copy_options::overwrite_existing);

                auto &world = *session.state();
                const auto published = world.campaignVersionReport;
                const auto campaign = world.campaignState;
                world.campaignVersionReport.clear();
                world.campaignState = {};
                reload("briefing.json");
                require(desktop.takeError().value_or("").find("Snapshot unavailable") != std::string::npos &&
                            desktop.buttons().contains(faith), "Reload bypassed the campaign unlock");
                click("msgbox_close");
                world.campaignVersionReport = published;
                world.campaignState = campaign;
                reload("briefing.json");
                require(!desktop.buttons().contains(faith) && button("label-1")->caption == "Faith" &&
                            button("value-1")->caption == "Version 0.2" && button("value-2")->bounds.y < button("value-1")->bounds.y,
                        "Reload reread live programs or lost the selected layout");
                const auto back = button("back");
                fs::copy_file(root / "rejected.lua", root / "briefing/src/ui/screens/briefing.lua",
                              fs::copy_options::overwrite_existing);
                reload("briefing.json");
                const auto reason = desktop.takeError().value_or("");
                require(reason.find("failed preview") != reason.npos && desktop.messages().visible() &&
                            desktop.buttons().contains(back) && !desktop.buttons().get("partial") &&
                            snapshot() == changed && diskSnapshot(home) == disk && session.remoteAccessEpoch() == epoch,
                        "Rejected report changed the accepted view, grant or save");
                click("msgbox_close");
                key(SDLK_RETURN, SDL_GetWindowID(window.get()));
                advance(1000);
                click(repeatReportRow);
                require(button("label-1")->caption == "Revelation" && button("value-2")->caption == "Version 1.2",
                        "Reentry missed the current rows, half-even formatting or the accepted provider");
                reload("original.json");
                require(button("campaign-versions-row-1")->caption == "Version 1.2" &&
                            button("campaign-versions-message")->caption.empty() && session.remoteAccessEpoch() == epoch,
                        "Restoring the report lost its snapshot or grant");
                session.state()->setCampaignProgramVersion("faith", 0.2f);
            }
            click("campaign-versions-close");
            advance(1000);
            require(!desktop.buttons().contains(faith) && session.remotePrincipal() && *session.remotePrincipal() == principal,
                    "Closing the report displaced the authenticated principal");
            session.state()->setCampaignProgramVersion("survey", 0.4f);
            session.state()->setCampaignProgramVersion("baseline", 0.f);
            session.state()->campaignVersionReport = {
                {"survey", {"hacker-elite:world.plot-scene", "hacker-elite:remote.internal.versions.revelation", {}}},
                {"faith", {"hacker-elite:world.plot-scene", "hacker-elite:remote.internal.versions.faith", {}}},
                {"unknown", {"hacker-elite:world.plot-scene", "hacker-elite:remote.internal.versions.revelation", {}}},
                {"baseline", {"hacker-elite:world.plot-scene", "hacker-elite:remote.internal.versions.faith", {}}}
            };
            click(repeatReportRow);
            require(button("campaign-versions-row-0")->caption == "Version 0.4" &&
                        button("campaign-versions-row-0-label")->caption == "Revelation" &&
                        button("campaign-versions-row-1")->caption == "Version 0.2" &&
                        button("campaign-versions-row-2")->caption == "Unknown" &&
                        button("campaign-versions-row-3")->caption == "Version 0.0" &&
                        button("campaign-versions-row-3")->bounds.y + 25 <= button("campaign-versions-message")->bounds.y,
                    "Reopening did not show the selected row, catalog label and current version");
            key(SDLK_ESCAPE, SDL_GetWindowID(window.get()));
            advance(1000);
            require(desktop.buttons().get(reportRow) && desktop.buttons().get(repeatReportRow) &&
                        !desktop.buttons().get("campaign-versions-close") &&
                        session.remotePrincipal() && *session.remotePrincipal() == principal && !desktop.takeError(),
                    "Escape did not return to the authenticated menu");
            if (reloadReport) {
                click(reportRow);
                session.state()->campaignState.set(baseCampaignOwner, campaignVersionReportEntriesKey, std::int64_t(UINT32_MAX));
                click("campaign-versions-close");
                advance(1000);
                const auto last = button("menuscreentext 8 3 128.185.0.8 16");
                require(last->bounds.y + last->bounds.h <= 768 && last->bounds.x == 140 &&
                            !desktop.buttons().get("menuscreentext 8 3 128.185.0.8 17"),
                        "Repeated publications exceeded the menu or lost its final row");
                click(reportRow);
                session.state()->campaignState.set(baseCampaignOwner, campaignVersionReportEntriesKey, 2);
                click("campaign-versions-close");
                advance(1000);
            }
        } else if (test == "denied") {
            const auto denied = button(reportRow);
            click(reportRow);
            require(!session.permitsRemote(RemoteOperation::ReadCampaignVersions) &&
                        desktop.buttons().contains(denied) && !desktop.buttons().get("campaign-versions-close") &&
                        !desktop.messages().visible(), "Denied report entry bypassed its permission");
        } else {
            require(!desktop.buttons().get(reportRow), "The report appeared before its campaign unlock");
        }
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
                const auto operation = RemoteOperation::ReadHelp;
                RemoteView forbidden(*renderer, {*shared, *shared->content}, desktop.buttons(), desktop.messages(),
                                     session, now, operation, RemoteView::lookup(*shared->content, operation));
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
                        "hacker-elite:remote.help." + node.at("id").get<std::string>() + "." + field)
                .message.text;
        };
        if (test == "guide") {
            const auto read = button("guide.read");
            require(read->bounds.x == 155 && read->bounds.y == 135 &&
                        read->caption == expected(nodes.at(28), "title") && !desktop.buttons().get("menuscreeninterface"),
                    "Replacement view did not own its layout and catalog selection");
            for (const auto &[control, reason] : std::array{
                     std::pair{"guide.broken", "duplicate view control"},
                     std::pair{"guide.forge", "unavailable for mail"},
                     std::pair{"guide.abort", "rejected after staging"}}) {
                click(control);
                const auto error = desktop.takeError().value_or("no error");
                if (error.find(reason) == error.npos) throw std::runtime_error("Unexpected view error: " + error);
                require(desktop.messages().visible() &&
                            desktop.buttons().contains(read) && !desktop.buttons().get("partial") &&
                            snapshot() == before && diskSnapshot(home) == disk,
                        "View failure changed published state");
                click("msgbox_close");
            }
            click("guide.read");
            require(!desktop.buttons().contains(read) && button("guide.article")->caption.empty(),
                    "Replacement route retained its parent or skipped reveal");
            advance(40);
            require(button("guide.article")->caption == expected(nodes.at(30), "body"),
                    "Replacement document or reveal duration was ignored");
            key(SDLK_ESCAPE, SDL_GetWindowID(window.get()));
            require(!desktop.buttons().get("guide.article") && desktop.buttons().get(menu->id()) &&
                        snapshot() == before && diskSnapshot(home) == disk,
                    "Replacement keyboard routing failed to return to the menu cleanly");
            continue;
        }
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
                            "hacker-elite:remote.help.getting-started.connection.body" &&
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
            visited.insert(page);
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
                for (std::size_t i = 0; i < options.size(); ++i) {
                    const auto target = options[i].at("page").get<int>();
                    if (target == 1 || visited.contains(target)) continue;
                    click(optionId(i % 2 ? "menuscreentext" : "menuscreenimage", int(i), target));
                    visit(target);
                    settle();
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
                                receipt.subject.key == "hacker-elite:remote.help." + id + ".subtitle" &&
                                receipt.body.key == "hacker-elite:remote.help." + id + ".body" &&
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
                key(SDLK_RETURN, SDL_GetWindowID(window.get()) + 1);
                require(desktop.buttons().get("messagescreen_message") && !desktop.messages().visible(),
                        "Return from another window changed pages");
                if (page == 42) deliver();
                desktop.update(now = entered + 1999);
                require(button("messagescreen_message")->caption != expected(node, "body"),
                        "Help body completed before 2000ms");
                (void)TextBuffer(shared->data, button("messagescreen_message")->caption);
                advance(1);
                const auto shown = button("messagescreen_message");
                require(shown->caption == expected(node, "body") && bodyInk(desktop, shown->bounds) > 8,
                        "Help body text is incomplete or absent from final frame");
                const bool localized = test == "fallback" || (test == "translated" && page == 41);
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
                                catalogs.lookup(shared->locale, "hacker-elite:ui.action.failed.title"),
                                catalogs.lookup(shared->locale, "hacker-elite:ui.action.failed.body"), now),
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
        require(desktop.buttons().get(menu->id()) && !desktop.buttons().get("menuscreeninterface") &&
                    !desktop.buttons().get("messagescreen_message"),
                "Help did not return to authenticated main menu");
        require(!desktop.takeError(), "Help reported an unexpected failure");
        if (test == "default") {
            session.save(*shared->sessions, *shared->content);
            const auto saved = diskSnapshot(home);
            desktopOwner.reset();
            shared->locale = "fr";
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
                        body->caption.find(formatSessionText(*shared->content, "fr", receipt.body)) !=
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
        const bool newsMode = argc > 6 && std::string_view(argv[6]) == "--news";
        const int assetArgument = newsMode ? 7 : 6;
        const bool retail = argc == assetArgument + 2;
        require(argc == assetArgument || retail, "Expected root, ICU, base, font, ledger, optional mode and retail assets");
        run(argv[1], argv[2], argv[3], argv[4], argv[5],
            retail ? argv[assetArgument] : "macos", retail ? argv[assetArgument + 1] : "", newsMode);
        std::cout << (newsMode ? "News display, saved reports and menu permissions passed\n" :
            "Help pages, checked receipts, localized reload, native input and rollback passed\n");
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
