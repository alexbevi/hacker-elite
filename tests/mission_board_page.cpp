// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>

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
         const std::filesystem::path &font, const std::filesystem::path &examples, std::string variant,
         const std::filesystem::path &retail) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Mission board", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));

    for (const auto scenario : {"default", "custom", "expiry", "expiry-error", "accept", "accept-failure", "locked", "fallback", "translated", "scroll", "bad-entry",
                                "bad-details", "rule-error", "access", "contribution"}) {
        const std::string test = scenario;
        std::cout << "Checking " << test << '\n';
        const auto home = root / (test + "-profiles");
        std::filesystem::create_directory(home);
        std::vector<std::string> arguments{"test",       "--login",  variant,      utf8(retail.empty() ? root : retail),
                                           utf8(data),   utf8(base), "--profiles", utf8(home),
                                           "--fallback", utf8(font), "--locale",   test == "fallback" ? "fr" : "en"};
        if (test != "default" && test != "bad-entry") {
            const auto pack = (test == "custom" || test == "accept" || test == "accept-failure" ||
                               test == "fallback" || test == "translated" || test == "access")
                                  ? examples / "org.example.mission-board"
                                  : root / test;
            arguments.insert(arguments.end(), {"--pack", utf8(pack)});
        }
        if (test == "translated" || test == "bad-entry")
            arguments.insert(arguments.end(), {"--pack", utf8(root / test)});
        const bool reload = retail.empty() && (test == "accept" || test == "locked");
        if (reload) arguments.insert(arguments.end(), {"--pack", utf8(root / "jobs"), "--dev-pack", utf8(base)});
        std::vector<char *> argv;
        for (auto &value : arguments)
            argv.push_back(value.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        OnboardingProfile profile{{"Agent", "board-page-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot create board profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(*shared->content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                          SessionRandom(12345));
        if (test == "contribution") {
            state = prepareMissionContributions(*shared->content, state);
            state.uplinkRating = 1;
        }
        state.bootComplete = true;
        shared->sessions->save(state, *shared->content);
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
        const auto disk = diskSnapshot(home);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        std::uint32_t now = 1000;
        const auto button = [&](std::string_view id) {
            auto b = desktop.buttons().get(id);
            if (!b)
                throw std::runtime_error(test + ": missing " + std::string(id) + ": " +
                                         desktop.takeError().value_or("no controller error"));
            return b;
        };
        const auto click = [&](std::string_view id, std::function<void()> whileHeld = {}) {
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
            if (whileHeld) whileHeld();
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
        const auto ink = [&](SDL_Rect bounds, Uint8 threshold) {
            auto pixels = frame();
            unsigned count = 0;
            for (int y = bounds.y; y < bounds.y + bounds.h; ++y)
                for (int x = bounds.x; x < bounds.x + bounds.w; ++x) {
                    Uint8 r, g, b, a;
                    check(SDL_ReadSurfacePixel(pixels.get(), x, y, &r, &g, &b, &a));
                    if (r > threshold && g > threshold && b > threshold) ++count;
                }
            return count;
        };
        const auto coloredPixels = [&](SDL_Rect bounds, Rgb color) {
            auto pixels = frame();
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
        require(session.remotePrincipal() && session.permitsRemote(RemoteOperation::ListMissions),
                "Login did not grant board permission");
        const auto menu = button("menuscreentext 1 4 128.185.0.8");
        if (test == "expiry") {
            auto &offers = session.state()->missionBoard->offers;
            offers[0].date = offers[1].date;
        }
        const auto beforeEntry = snapshot();
        click(menu->id());
        if (test == "bad-entry" || test == "rule-error") {
            require(desktop.messages().visible() && desktop.buttons().contains(menu) &&
                        !desktop.buttons().get("bbs_date"),
                    "Failed board entry replaced the menu or leaked controls");
            require(snapshot() == beforeEntry && diskSnapshot(home) == disk,
                    "Failed board entry changed the world/storage");
            click("msgbox_close");
            if (test == "rule-error") {
                click(menu->id());
                require(desktop.messages().visible() && desktop.buttons().contains(menu),
                        "Failed visibility provider fell back on retry");
            }
            continue;
        }
        if (desktop.buttons().contains(menu))
            throw std::runtime_error("Board entry retained menu: " +
                                     desktop.takeError().value_or("no controller error"));
        require(button("bbs_date")->bounds.x == 20 && button("bbs_subject")->bounds.w == 532 &&
                    button("BBmessage 25")->bounds.y == 550 && button("bbs_details")->bounds.w == 565 &&
                    button("bbs_exit")->bounds.y == 665,
                "Board native geometry or remote replacement differs");
        const auto assigned = session.state()->missions;
        require(snapshot() == beforeEntry && diskSnapshot(home) == disk, "Board entry changed the world/storage");
        if (test == "contribution") {
            const auto offer = session.state()->missionBoard->offers.front().mission;
            require(offer.definition == "org.example.relay:relay" &&
                        button("BBmessage 0")->caption.find("Recover the relay survey") != std::string::npos,
                    "Authored file offer did not appear on the board");
            session.state()->speed = 0;
            click("BBmessage 0");
            advance(2000);
            const auto beforeDenied = snapshot();
            click("bbs_accept");
            advance(6000);
            require(snapshot() == beforeDenied && button("bbs_details")->caption ==
                        shared->content->catalogs().lookup(shared->locale,
                            "hacker-elite:mission.board.ui.accept.insufficient-rating").message.text,
                    "Lower rating consumed an authored offer or omitted feedback");
            session.state()->uplinkRating = 2;
            advance(1);
            click("BBmessage 0");
            advance(2000);
            const auto balance = session.state()->account.balance;
            click("bbs_accept");
            require(session.state()->missionBoard->offers.empty() &&
                        session.state()->missions.size() == assigned.size() + 1 &&
                        session.state()->missions.back() == offer && session.state()->account.balance == balance,
                    "Admission lost the authored assignment or paid before completion");
            const auto accepted = snapshot();
            click("bbs_accept");
            require(snapshot() == accepted, "A repeated release duplicated the authored assignment");
            click("bbs_exit");
            click("hud_mission 1");
            advance(4000);
            const auto destination = session.state()->findHost(offer.links.front());
            require(destination && button("mission_details box")->caption ==
                        "Send relay.dat to internal@Uplink.net.\n\nLinks included : \n- " +
                            formatSessionText(*shared->content, shared->locale, destination->name) + "\n",
                    "The accepted mission pane lost the authored briefing or navigation link");
            require(diskSnapshot(home) == disk, "Board admission rewrote the profile");
            continue;
        }
        if (test == "default") {
            require(button("BBmessage 0")->caption.empty() &&
                        coloredPixels({20, 50, 620, 520}, shared->assets->theme.color("Background").rgb()) == 620 * 520,
                    "Empty bank leaked assigned missions or fabricated rows");
            click("BBmessage 0");
            click("bbs_accept");
            require(!desktop.messages().visible(), "Empty selection produced a mission action");
        } else {
            const bool locked = test == "locked";
            require(button("BBmessage 0")->caption.find(locked ? "Encrypted" : "Copy") != std::string::npos ||
                        test == "fallback",
                    "Offer row did not use selected visibility/text");
            require(ink({20, 50, 620, 17}, locked ? 40 : 200) > 8, "Offer text is absent from the final frame");
            if (locked) require(ink({20, 50, 620, 17}, 100) == 0, "Locked row did not use native dimming");
            click("BBmessage 0");
            if (test == "bad-details") {
                require(desktop.messages().visible() && desktop.buttons().get("bbs_exit") &&
                            button("bbs_details")->caption.empty(),
                        "Bad public details published text/selection or destroyed the page");
                click("msgbox_close");
                click("bbs_exit");
                require(bool(desktop.buttons().get(menu->id())), "Failed board could not return to menu");
                continue;
            }
            require(button("bbs_details")->caption.empty(), "Details bypassed native reveal");
            advance(1999);
            require(button("bbs_details")->caption !=
                        formatSessionText(*shared->content, shared->locale,
                                          session.state()->missionBoard->offers[0].publicDetails),
                    "Details completed before two seconds");
            advance(1);
            auto expected = locked ? shared->content->catalogs()
                                         .lookup(shared->locale, "hacker-elite:mission.board.ui.denied")
                                         .message.text
                                   : formatSessionText(*shared->content, shared->locale,
                                                       session.state()->missionBoard->offers[0].publicDetails);
            if (button("bbs_details")->caption != expected)
                throw std::runtime_error("Details got [" + button("bbs_details")->caption + "] expected [" + expected +
                                         "] error [" + desktop.takeError().value_or("none") + "]");
            if (reload) {
                const auto replace = [&](const char *manifest) {
                    std::filesystem::copy_file(root / manifest, root / "jobs/manifest.json",
                                               std::filesystem::copy_options::overwrite_existing);
                    key(SDLK_F5, SDL_GetWindowID(window.get()));
                };
                if (!locked) {
                    session.state()->uplinkRating = 3;
                    session.state()->missionBoard->offers[0].mission.paymentStatus = 1;
                    advance(1);
                }
                const auto before = snapshot();
                const auto original = button("bbs_exit");
                replace("replacement.json");
                require(!desktop.buttons().contains(original) && button("job_0")->bounds.x == 40,
                        "Board reload did not replace the original controls");
                click("job_0");
                const auto take = button("take");
                if (locked) {
                    require(button("brief")->caption.empty() && !desktop.messages().visible() &&
                                button("job_0")->caption.find("Encrypted") != std::string::npos,
                            "Replacement could read a restricted offer");
                } else {
                    require(button("brief")->caption == expected, "Replacement lost the public briefing");
                    click("take");
                    const auto error = desktop.takeError().value_or("no diagnostic");
                    if (error.find("rejected admission preview") == error.npos)
                        throw std::runtime_error("Unexpected admission error: " + error);
                    require(desktop.messages().visible() && desktop.buttons().contains(take) &&
                                !desktop.buttons().get("hud_mission 1"), "Rejected admission published controls");
                    click("msgbox_close");
                }
                replace("original.json");
                require(!desktop.buttons().contains(take) && snapshot() == before && diskSnapshot(home) == disk,
                        "Reload or rejected admission changed world or disk state");
                click("BBmessage 0");
                advance(2000);
            }
            if (test == "custom") {
                auto pixels = frame();
                check(SDL_SaveBMP(pixels.get(), utf8(root / "mission-board.bmp").c_str()));
            }
            require(coloredPixels({20, 570, 565, 110}, shared->assets->theme.color("DefaultText").rgb()) > 8,
                    "Public details text is absent from the final frame");
            require(button("bbs_details")->caption !=
                        formatSessionText(*shared->content, shared->locale, assigned[0].details),
                    "Board showed assigned mission instructions");
            if (test == "expiry" || test == "expiry-error") {
                const auto expiredId = session.state()->missionBoard->offers[1].mission.id;
                const auto nextId = session.state()->missionBoard->nextMissionId;
                const auto balance = session.state()->account.balance;
                click("BBmessage 1"); advance(2000);
                const auto selected = button("bbs_details")->caption;
                const auto row = button("BBmessage 1");
                const auto firstDate = std::ranges::find(session.state()->worldSchedule->events,
                    WorldEventKind::OfferExpiry, &WorldEvent::kind)->date;
                session.state()->speed = 0;
                const auto paused = snapshot();
                session.updateClock(now += 10000); advance(0);
                require(snapshot() == paused, "Paused board expired offers or changed queue/date");
                session.state()->speed = 4;
                session.updateClock(now += 151);
                const auto before = snapshot();
                advance(0);
                if (test == "expiry-error") {
                    require(snapshot() == before && desktop.messages().visible() && desktop.takeError() &&
                                button("bbs_details")->caption == selected && button("BBmessage 1") == row,
                            "Failed expiry published removal/selection or lost its diagnostic");
                    desktop.messages().close(); advance(1);
                    require(snapshot() == before && !desktop.messages().visible(), "Failed expiry retried or fell back");
                } else {
                    require(session.state()->missionBoard->offers.size() == 1 &&
                                session.state()->missionBoard->offers[0].mission.id != expiredId &&
                                session.state()->missionBoard->nextMissionId == nextId &&
                                session.state()->missions == assigned && session.state()->account.balance == balance &&
                                button("bbs_details")->caption.empty() && button("BBmessage 1")->caption.empty() &&
                                std::ranges::find(session.state()->worldSchedule->events, WorldEventKind::OfferExpiry,
                                    &WorldEvent::kind)->date == firstDate + 1 + 5,
                            "Live board expiry lost selection, captured identity, native first-entry policy or phase");
                    const auto after = snapshot();
                    click("BBmessage 1"); click("bbs_accept"); advance(1);
                    require(snapshot() == after && !desktop.messages().visible(), "Retired offer control admitted a replacement");
                    bool rejected = false;
                    try { (void)session.prepareMissionAdmission(expiredId, *shared->content); }
                    catch (const std::exception &) { rejected = true; }
                    require(rejected, "Expired captured ID was admitted");
                    const auto survivingId = session.state()->missionBoard->offers[0].mission.id;
                    session.state()->uplinkRating = 3;
                    advance(1);
                    click("BBmessage 0");
                    advance(2000);
                    require(button("bbs_details")->caption == expected,
                            "The surviving expired offer did not retain its details");
                    click("bbs_accept");
                    require(!desktop.messages().visible() && session.state()->missions.size() == assigned.size() + 1 &&
                                session.state()->missions.back().id == survivingId &&
                                session.state()->missionBoard->offers.empty(),
                            "Surviving offer could not be selected and accepted");
                }
                require(diskSnapshot(home) == disk, "Expiry wrote storage without an explicit save");
                if (test == "expiry") {
                    const auto &accepted = *session.state();
                    session.save(*shared->sessions, *shared->content);
                    const auto saved = diskSnapshot(home);
                    GameSession reopened;
                    auto restored = prepareSession(*shared->sessions, *shared->content, profile, {});
                    reopened.publish(restored, *shared->content);
                    require(reopened.state()->missions == accepted.missions &&
                                reopened.state()->missionBoard == accepted.missionBoard &&
                                reopened.state()->account.balance == accepted.account.balance,
                            "Reopening changed the accepted mission, empty board or balance");

                    auto connection = reopened.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, *shared->content);
                    reopened.commitConnection(connection);
                    auto access = reopened.prepareAuthentication(profile.registration.name, profile.registration.password);
                    require(access.has_value(), "Reopened board authentication failed");
                    reopened.commitAuthentication(*access);
                    require(reopened.permitsRemote(RemoteOperation::ListMissions), "Reopened board grant is missing");
                    for (const auto unavailable : {expiredId, accepted.missions.back().id}) {
                        bool rejected = false;
                        try { (void)reopened.prepareMissionAdmission(unavailable, *shared->content); }
                        catch (const std::invalid_argument &) { rejected = true; }
                        require(rejected, "Reopening made an expired or accepted offer admissible");
                    }
                    require(diskSnapshot(home) == saved, "Reopened board wrote storage");
                }
                continue;
            }
            click("BBmessage 25");
            if (test != "scroll")
                require(button("bbs_details")->caption == expected, "Empty row cleared the selected details");
            if (locked) {
                session.state()->uplinkRating = 2;
                advance(1);
                require(button("BBmessage 0")->caption.find("Copy") != std::string::npos,
                        "Rank change did not refresh the live permission");
                click("BBmessage 0");
                advance(2000);
                expected = formatSessionText(*shared->content, shared->locale,
                                             session.state()->missionBoard->offers[0].publicDetails);
                require(button("bbs_details")->caption == expected, "Inclusive native rank boundary stayed locked");
            }
            if (test == "access") {
                auto change = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
                session.commitConnection(change);
                const auto revoked = snapshot();
                desktop.buttons().activate("BBmessage 0");
                desktop.buttons().activate("bbs_accept");
                require(snapshot() == revoked && !desktop.messages().visible(),
                        "Stale principal retained board actions");
                bool denied = false;
                try {
                    session.missionOfferVisible(2);
                } catch (const std::exception &) {
                    denied = true;
                }
                require(denied, "Session allowed visibility without remote access");
                continue;
            }
            if (test == "scroll") {
                for (unsigned i = 0; i < 35; ++i)
                    click("scrolldown bbs_scroll");
                require(!button("BBmessage 11")->caption.empty() && button("BBmessage 12")->caption.empty(),
                        "Board scrollbar used row count instead of native window twelve");
                click("BBmessage 0");
                advance(2000);
            }
            if (test == "translated")
                require(button("bbs_exit")->bounds.w == 124 && button("bbs_exit")->caption.starts_with("Retour"),
                        "Translated action changed its ID or lost its caption");
            if (test == "accept" || test == "accept-failure") {
                session.state()->uplinkRating = 3;
                session.state()->missionBoard->offers[0].mission.paymentStatus = 1;
                advance(1);
                const auto offered = session.state()->missionBoard->offers[0].mission;
                const auto before = snapshot();
                const auto balance = session.state()->account.balance;
                if (test == "accept-failure") desktop.buttons().add("hud_mission 1", {0, 0, 1, 1});
                click("bbs_accept");
                if (test == "accept-failure") {
                    require(snapshot() == before && desktop.messages().visible() &&
                                session.state()->missionBoard->offers.size() == 2 &&
                                desktop.buttons().get("bbs_details"),
                            "Failed notification preflight committed admission or lost board");
                    continue;
                }
                require(!desktop.messages().visible() && session.state()->missions.size() == assigned.size() + 1 &&
                            session.state()->missions.back() == offered &&
                            session.state()->missionBoard->offers.size() == 1 &&
                            session.state()->account.balance == balance + 12 &&
                            desktop.buttons().get("hud_mission 1") && button("bbs_details")->caption.empty(),
                        "Accept failed to publish identity, payment, board and notification together");
                const auto icon = button("hud_mission 1");
                const int target = 994 - static_cast<int>(session.state()->messages.size() + assigned.size()) * 30;
                require(icon->bounds.x == 222, "Prepared mission notification skipped its arrival origin");
                // Model time spent preparing and publishing a populated-world admission.
                advance(1500);
                require(icon->bounds.x == 222, "Admission work consumed the notification before its first frame");
                advance(500);
                require(icon->bounds.x == 222 + (target - 222) / 2,
                        "Accepted mission did not slide through its midpoint");
                advance(500);
                require(icon->bounds.x == target, "Accepted mission missed its one-second arrival deadline");
                const auto after = snapshot();
                click("bbs_accept");
                require(snapshot() == after, "Repeated Accept paid twice or accepted an unselected offer");
                require(encodeSessionRecord(decodeSessionRecord(after, profile, *shared->content), *shared->content) == after,
                        "UI admission did not survive record reload");
                auto pixels = frame();
                check(SDL_SaveBMP(pixels.get(), utf8(root / "mission-board-accepted.bmp").c_str()));
                require(diskSnapshot(home) == disk, "Accept saved without an explicit save");
                continue;
            }
            if (locked) { session.state()->uplinkRating = 1; advance(1); }
            const auto speed = session.state()->speed;
            session.state()->speed = 0;
            const auto beforeDenied = snapshot();
            click("bbs_accept");
            advance(6000);
            require(!desktop.messages().visible() && snapshot() == beforeDenied &&
                        button("bbs_details")->caption == shared->content->catalogs().lookup(shared->locale,
                            "hacker-elite:mission.board.ui.accept.insufficient-rating").message.text,
                    "Denied Accept changed world or omitted native details feedback");
            session.state()->speed = speed;
            if (test == "custom") {
                auto pixels = frame();
                check(SDL_SaveBMP(pixels.get(), utf8(root / "mission-board.bmp").c_str()));
                click("BBmessage 0", [&] {
                    session.state()->missionBoard->offers.erase(session.state()->missionBoard->offers.begin());
                    advance(1);
                });
                advance(2000);
                require(button("bbs_details")->caption.empty(), "Stale offer click selected a replacement row");
                click("BBmessage 0");
                advance(2000);
                require(!button("bbs_details")->caption.empty(), "Remaining offer could not be selected");
                session.state()->missionBoard->offers.clear();
                advance(1);
                require(button("bbs_details")->caption.empty() && button("BBmessage 0")->caption.empty(),
                        "Removed offer retained details or row");
            }
        }
        require(session.state()->missions == assigned && diskSnapshot(home) == disk,
                "Read-only board changed assigned missions or saved files");
        key(SDLK_ESCAPE, SDL_GetWindowID(window.get()) + 1);
        require(bool(desktop.buttons().get("bbs_exit")), "Foreign Escape closed the board");
        session.state()->speed = 0;
        key(SDLK_ESCAPE, SDL_GetWindowID(window.get()));
        require(bool(desktop.buttons().get("bbs_exit")), "Paused Escape bypassed Desktop gate");
        session.state()->speed = 1;
        click("bbs_exit");
        advance(1500);
        require(desktop.buttons().get(menu->id()) && !desktop.buttons().get("bbs_details"),
                "Exit did not return to authenticated menu");
        click(menu->id());
        key(SDLK_ESCAPE, SDL_GetWindowID(window.get()));
        require(desktop.buttons().get(menu->id()) && !desktop.buttons().get("bbs_details"),
                "Escape did not return to same computer menu");
        require(!desktop.takeError(), "Board reported an unexpected controller error");
    }
}
} // namespace
int main(int argc, char **argv) {
    try {
        require(argc == 6 || argc == 8, "Expected root, ICU, base, font, examples and optional retail layout/root");
        run(argv[1], argv[2], argv[3], argv[4], argv[5], argc == 8 ? argv[6] : "macos", argc == 8 ? argv[7] : "");
        std::cout << "Authenticated board, selected visibility, reveal, scrolling, stale state and rollback passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
