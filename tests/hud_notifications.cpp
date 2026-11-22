// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/hud_notifications.h"
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "ui/hud_header.h"
#include <SDL3/SDL_main.h>
#include <iostream>
#include <map>
namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F call) {
    try {
        call();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected notification rejection");
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
std::string utf8(const fs::path &p) {
    auto s = p.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files files;
    for (const auto &e : fs::directory_iterator(root))
        files[e.path().filename()] = {Detail::readFile(e.path(), 4 * 1024 * 1024), e.last_write_time()};
    return files;
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite notifications", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto sharedData = [&](std::string_view variant = {}, std::string locale = "en") {
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(data),   utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font), "--locale",   locale};
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("notifications-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned next = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Notice" + std::to_string(++next), "notification-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create notification fixture");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared.content);
        session.state()->bootComplete = true;
    };
    const auto pointer = [&](HudNotifications &hud, ButtonManager &buttons, std::string_view id, Uint32 type,
                             std::uint32_t now) {
        auto b = buttons.get(id);
        require(bool(b), "Missing notification control");
        SDL_Event e{};
        e.type = type;
        if (type == SDL_EVENT_MOUSE_MOTION) {
            e.motion.windowID = SDL_GetWindowID(window.get());
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.motion.x,
                                                &e.motion.y));
        } else {
            e.button.windowID = SDL_GetWindowID(window.get());
            e.button.button = SDL_BUTTON_LEFT;
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x,
                                                &e.button.y));
        }
        hud.event(*renderer, e, now);
    };
    const auto pixel = [&](HudNotificationsView &view, const HudNotifications &hud, const Button &button,
                           Rgb expected) {
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        check(SDL_SetRenderDrawColor(renderer.get(), 10, 20, 30, 255));
        check(SDL_RenderClear(renderer.get()));
        const SDL_Rect clip{12, 13, 14, 15};
        check(SDL_SetRenderClipRect(renderer.get(), &clip));
        view.draw(hud);
        SDL_Rect restored{};
        check(SDL_GetRenderClipRect(renderer.get(), &restored));
        require(SDL_RenderClipEnabled(renderer.get()) && restored.x == clip.x && restored.y == clip.y &&
                    restored.w == clip.w && restored.h == clip.h,
                "Notification view lost caller clip");
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        SDL_Rect area{button.bounds.x + 1, button.bounds.y + 1, 1, 1};
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(), &area),
                                                                          SDL_DestroySurface);
        check(bool(image));
        Uint8 r, g, b, a;
        check(SDL_ReadSurfacePixel(image.get(), 0, 0, &r, &g, &b, &a));
        require(r == expected.r && g == expected.g && b == expected.b, "Notification image selection/opacity differs");
    };
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.messages.push_back(model.messages.front());
        model.messages.back().id = 2;
        model.mail->nextMessageId = 3;
        model.missions.push_back(model.missions.front());
        model.missions.back().id = 2;
        const auto files = snapshot(root / "active");
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en", 768, true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        HudHeader header(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, [](unsigned) {}, sessionHudHeader(model),
                         *shared->resources);
        HudNotifications hud(*shared->content, "en", buttons, messages, sessionHudNotifications(model), *shared->resources, 1024, 768,
                             100);
        buttons.activate("hud_message 0");
        require(buttons.get("hud_message 0") && !hud.takeRequest() && !hud.takeError(),
                "Prepared notifications acted before publication/start");
        hud.start();
        HudNotificationsView view(*renderer, hud);
        require(buttons.get("hud_message 0")->bounds.x == 222 && buttons.get("hud_mission 1")->bounds.y == 727,
                "Arrival origin differs");
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_BUTTON_UP, 100);
        auto request = hud.takeRequest();
        require(request && request->entry == NotificationIdentity{NotificationKind::Mission, 1, 2} && !request->close,
                "Overlapping newest notification did not win");
        hud.rebaseClock(200);
        hud.update(700, true);
        require(buttons.get("hud_message 0")->bounds.x == 608 && buttons.get("hud_mission 0")->bounds.x == 578,
                "Stored float notification movement differs");
        hud.update(1199, true);
        require(buttons.get("hud_message 0")->bounds.x == 993, "Arrival snapped early");
        hud.update(1200, true);
        require(buttons.get("hud_message 0")->bounds.x == 994 && buttons.get("hud_message 1")->bounds.x == 964 &&
                    buttons.get("hud_mission 0")->bounds.x == 934,
                "Arrival order/deadline differs");
        const NotificationIdentity entry{NotificationKind::Message, 0, 1};
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_MOTION, 1201);
        require(buttons.getCurrentButton() == buttons.get("hud_message 0"), "Mail hover lost current identity");
        auto &m = model.messages.front();
        const auto subject = formatSessionText(*shared->content, "en", m.subject);
        const auto sender = formatSessionText(*shared->content, "en", m.from);
        const auto originalTip = "'" + subject + "', From '" + sender + "'";
        require(buttons.tooltip() == originalTip, "Native subject/sender tooltip differs");
        const auto originalSubject = m.subject;
        m.subject = m.from;
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_MOTION, 1201);
        require(buttons.tooltip() == originalTip, "Unpublished subject changed the HUD tooltip");
        hud.update(1201, true, sessionHudNotifications(model));
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_MOTION, 1201);
        require(buttons.tooltip() == "'" + sender + "', From '" + sender + "'",
                "Published subject did not update the tooltip for the same notification ID");
        m.subject = originalSubject;
        hud.update(1201, true, sessionHudNotifications(model));
        pointer(hud, buttons, "hud_mission 0", SDL_EVENT_MOUSE_MOTION, 1202);
        require(buttons.getCurrentButton() == buttons.get("hud_mission 0"), "Mission hover lost current identity");
        require(buttons.tooltip() == formatSessionText(*shared->content, "en", model.missions.front().description),
                "Mission tooltip is not catalog-owned description");
        const NotificationIdentity missionEntry{NotificationKind::Mission, 0, 1};
        hud.setSelection(missionEntry);
        pointer(hud, buttons, "hud_mission 0", SDL_EVENT_MOUSE_BUTTON_UP, 1202);
        request = hud.takeRequest();
        require(request && request->entry == missionEntry && request->close,
                "Selected mission icon did not request close");
        hud.setSelection({});
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_BUTTON_UP, 1203);
        pointer(hud, buttons, "hud_mission 0", SDL_EVENT_MOUSE_BUTTON_UP, 1203);
        SessionRandom random(model.randomSeed);
        random.draw(0, 10);
        model.randomSeed = random.state();
        request = hud.takeRequest();
        require(request && request->entry == entry && !request->close && !hud.takeRequest(),
                "Open intent is not identity-bearing/one-shot");
        hud.setSelection(entry);
        pixel(view, hud, *buttons.get("hud_message 0"), {0, 220, 0});
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_BUTTON_DOWN, 1204);
        pixel(view, hud, *buttons.get("hud_message 0"), {220, 0, 0});
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_BUTTON_UP, 1205);
        request = hud.takeRequest();
        require(request && request->close, "Selected icon did not request local close");
        hud.setSelection({});
        model.messages.pop_back();
        hud.update(1300, true, sessionHudNotifications(model));
        require(!buttons.get("hud_message 1") && buttons.get("hud_message 0")->bounds.x == 994,
                "Mail tail removal moved surviving slot");
        hud.update(1450, true);
        require(buttons.get("hud_mission 0")->bounds.x == 949, "Mission reflow duration differs");
        model.messages.push_back(model.messages.front());
        model.messages.back().id = 2;
        hud.update(1500, true, sessionHudNotifications(model));
        require(buttons.get("hud_mission 0")->bounds.x == 954, "In-flight mission was retargeted");
        hud.update(1600, true);
        require(buttons.get("hud_mission 0")->bounds.x == 964, "Mission did not finish original reflow");
        hud.update(1750, true);
        require(buttons.get("hud_mission 0")->bounds.x == 949, "Negative displacement did not truncate before origin");
        hud.update(1900, true);
        require(buttons.get("hud_mission 0")->bounds.x == 934, "Mission did not reflow after arrival completed");
        hud.update(2500, true);
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_BUTTON_UP, 2501);
        model.messages.erase(model.messages.begin());
        require(hud.current(entry), "Unpublished model change invalidated accepted identity");
        const auto previous = buttons.get("hud_message 0");
        hud.update(2600, false);
        require(buttons.get("hud_message 0") == previous && hud.current(entry),
                "Paused HUD changed without a publication");
        hud.update(2601, true, sessionHudNotifications(model));
        require(!hud.takeRequest(), "Changed index/ID delivered pending navigation after publication");
        rejects([&] { hud.setSelection(entry); });
        require(buttons.get("hud_message 0") == previous && previous->bounds.x == 994,
                "Published compaction replaced or moved the retained control");
        hud.update(3601, true);
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_BUTTON_UP, 3602);
        request = hud.takeRequest();
        require(request && request->entry.id == 2, "Repopulated slot retained stale callback ID");
        model.messages.push_back(model.messages.front());
        model.messages.back().id = 3;
        model.mail->nextMessageId = 4;
        hud.update(3700, true, sessionHudNotifications(model));
        hud.update(4700, true);
        auto retained = buttons.get("hud_message 0");
        model.messages.erase(model.messages.begin());
        hud.update(4701, true, sessionHudNotifications(model));
        require(buttons.get("hud_message 0") == retained && retained->bounds.x == 994,
                "Compaction replaced/moved valid existing slot");
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_BUTTON_UP, 4702);
        request = hud.takeRequest();
        require(request && request->entry.id == 3, "Compaction did not rebind refreshed identity");
        messages.show(shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"),
                      shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), 4800);
        auto dialog = buttons.get("msgbox_title");
        buttons.activate("hud_message 0");
        require(!hud.takeRequest(), "Shared modal was bypassed");
        hud.cancel();
        require(buttons.get("msgbox_title") == dialog && buttons.get("hud_date") && !buttons.get("hud_message 0"),
                "Notification teardown removed header/dialog");
        auto replacement = buttons.add("hud_message 0", {0, 0, 1, 1});
        hud.cancel();
        require(buttons.contains(replacement), "Stale teardown removed replacement control");
        require(snapshot(root / "active") == files, "Notification interaction wrote storage");
    }
    for (const auto locale : {"fr", "de"}) {
        const bool french = std::string_view(locale) == "fr";
        auto shared = sharedData(french ? "french" : "", locale);
        const auto defaults = ContentSet::load({base}, &shared->data);
        require(shared->content->sha256() == defaults.sha256(), "Notification catalogs changed gameplay identity");
        if (french)
            fs::remove_all(root / "notifications-french");
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, locale, 768, false);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), locale,
                            1024, 768);
        const auto token = std::make_shared<std::atomic_bool>(false);
        HudNotifications hud(*shared->content, locale, buttons, messages, sessionHudNotifications(*session.state()),
                             *shared->resources, 1024, 768, 100, token);
        hud.start();
        HudNotificationsView view(*renderer, hud);
        require(buttons.get("hud_message 0")->tooltip ==
                    (french ? "Lire ce message" : "Read this message"),
                "Notification generic tooltip ignored the frozen catalog");
        const auto files = snapshot(root / "active");
        hud.update(600, true);
        require(buttons.get("hud_message 0")->bounds.x == 608, "Translation changed fixed arrival movement");
        hud.update(1100, true);
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_MOTION, 1200);
        const auto &mail = session.state()->messages.front();
        const auto subject = formatSessionText(*shared->content, locale, mail.subject);
        const auto sender = formatSessionText(*shared->content, locale, mail.from);
        if (french)
            require(buttons.tooltip() == "De " + sender + " : " + subject, "French hover pattern was bypassed");
        else
            require(!buttons.tooltip().empty(), "Fallback hover pattern was bypassed");
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_BUTTON_UP, 1201);
        auto request = hud.takeRequest();
        const NotificationIdentity entry{NotificationKind::Message, 0, 1};
        require(request && request->entry == entry && !request->close, "Translated icon changed open intent");
        hud.setSelection(entry);
        pixel(view, hud, *buttons.get("hud_message 0"), {0, 220, 0});
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_BUTTON_UP, 1202);
        request = hud.takeRequest();
        require(request && request->close, "Translated selected icon changed close intent");
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_BUTTON_UP, 1203);
        token->store(true);
        require(!hud.takeRequest() && hud.takeSoundCommands().empty(), "Cancellation delivered pending work");
        check(SDL_RenderPresent(renderer.get()));
        require(snapshot(root / "active") == files, "Localized notification wrote storage");
    }
    for (const auto variant : {"retired-feature", "retired-sounds", "retired-target"})
        rejects([&] { auto ignored = sharedData(variant); });
    {
        auto shared = sharedData("bad-tip");
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en", 768, false);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        const auto retained = buttons.add("retained", {0, 0, 1, 1});
        rejects([&] {
            HudNotifications h(*shared->content, "en", buttons, messages, sessionHudNotifications(*session.state()),
                               *shared->resources, 1024, 768, 0);
        });
        require(buttons.drawing().size() == 1 && buttons.contains(retained) && !messages.visible(),
                "Failed tooltip preparation published controls or changed a shared dialog");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto duplicate = buttons.add("hud_mission 0", {0, 0, 1, 1});
        rejects([&] {
            HudNotifications h(*shared->content, "en", buttons, messages, sessionHudNotifications(*session.state()), *shared->resources,
                               1024, 768, 0);
        });
        require(buttons.drawing().size() == 1 && buttons.contains(duplicate),
                "Duplicate preparation removed existing control");
        buttons.remove(duplicate);
        const auto image = root / "graphics/hud/mission_c.tif", parked = root / "parked-notification.tif";
        fs::rename(image, parked);
        rejects([&] {
            HudNotifications h(*shared->content, "en", buttons, messages, sessionHudNotifications(*session.state()), *shared->resources,
                               1024, 768, 0);
        });
        require(buttons.drawing().empty(), "Late asset failure published controls");
        fs::rename(parked, image);
        HudNotifications hud(*shared->content, "en", buttons, messages, sessionHudNotifications(*session.state()), *shared->resources,
                             640, 480, 100);
        hud.start();
        hud.rebaseClock(UINT32_MAX - 100);
        hud.update(UINT32_MAX - 101, true);
        require(buttons.get("hud_message 0")->bounds.x == 222, "Prestart moved notification");
        hud.update(899, true);
        require(buttons.get("hud_message 0")->bounds.x == 610 && buttons.get("hud_message 0")->bounds.y == 439,
                "Wrapped clock/alternate viewport differs");
        pointer(hud, buttons, "hud_message 0", SDL_EVENT_MOUSE_BUTTON_UP, 900);
        auto reopening =
            prepareSession(*shared->sessions, *shared->content, session.state()->profile,
                           [](ScriptCancellation) -> SessionState { throw std::runtime_error("Unexpected creation"); });
        hud.cancel();
        session.publish(reopening, *shared->content);
        require(!hud.takeRequest(), "Retired HUD delivered a pending notification with matching ID");
        session.reset();
        buttons.activate("hud_message 0");
        require(!hud.takeRequest() && !buttons.get("hud_message 0"), "Reset session dispatched old notification");
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "Notification ordering, motion, identity, localized hover and C++ requests passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            return 2;
        const auto path = [](const char *x) {
            std::string_view s(x);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
