// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <iostream>
#include <cstring>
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
std::string utf8(const fs::path &path) {
    const auto bytes = path.u8string();
    return {bytes.begin(), bytes.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files files;
    for (const auto &entry : fs::recursive_directory_iterator(root))
        if (entry.is_regular_file())
            files[entry.path().lexically_relative(root)] = {Detail::readFile(entry.path(), 4 * 1024 * 1024),
                                                            entry.last_write_time()};
    return files;
}
void run(const fs::path &root, const fs::path &icu, const fs::path &base, const fs::path &font) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Mail", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto load = [&](std::string_view variant = {}) {
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(icu),    utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font)};
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("mail-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Mail" + std::to_string(++serial), "mail-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create mail checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared.content);
        session.state()->bootComplete = true;
        session.state()->speed = 1;
        session.state()->route = {"127.0.0.1"};
        session.state()->connected = false;
        session.state()->validate(*shared.content);
    };
    const auto click = [&](Desktop &desktop, std::string_view name, std::uint32_t now,
                           Uint32 type = SDL_EVENT_MOUSE_BUTTON_UP) {
        auto control = desktop.buttons().get(name);
        if (!control)
            throw std::runtime_error("Missing mail control: " + std::string(name));
        SDL_Event event{};
        event.type = type;
        event.button.windowID = SDL_GetWindowID(window.get());
        event.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), control->bounds.x + 1.f, control->bounds.y + 1.f,
                                            &event.button.x, &event.button.y));
        desktop.event(event, now);
    };
    const auto open = [&](Desktop &desktop) {
        desktop.start(0);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_message 0", 1001);
    };
    const auto draw = [&](Desktop &desktop) {
        desktop.draw();
        check(SDL_RenderPresent(renderer.get()));
    };
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.messages[0].date = 3720;
        model.messages[0].links = {model.account.bank, "127.0.0.1"};
        model.messages[0].codes = {{model.account.bank, "secret-b"}, {"127.0.0.1", "secret-a"}};
        model.validate(*shared->content);
        const auto record = encodeSessionRecord(model, *shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        require(desktop.buttons().get("email_title") && !desktop.messages().visible(),
                "Mail notification did not open a reader");
        require(desktop.buttons().get("email_title")->bounds.x == 728 &&
                    desktop.buttons().get("email_body box")->bounds.w == 273,
                "Reader/body geometry changed");
        require(desktop.buttons().get("email_from")->caption.empty(), "Mail headers appeared before their reveal");
        desktop.update(1101);
        draw(desktop);
        require(desktop.buttons().get("email_from")->caption ==
                    "From : " + formatSessionText(*shared->content, "en", model.messages[0].from),
                "Sender header did not resolve its producer catalog");
        require(desktop.buttons().get("email_date")->caption == "Date : 01:02, 1-1-1970", "Mail date caption failed");
        const auto body = desktop.buttons().get("email_body box")->caption;
        const auto localName = formatSessionText(*shared->content, "en", model.findHost("127.0.0.1")->name);
        require(body.find("\n\nLinks included : \n") != body.npos && body.find("- " + localName + "\n") != body.npos &&
                    body.find("[" + localName + "]\n- secret-a\n") != body.npos &&
                    body.find("secret-a") < body.find("secret-b"),
                "Mail links/codes lost source order, framing or address sorting");
        click(desktop, "email_reply", 1102);
        require(desktop.buttons().get("sendmail_title") && !desktop.buttons().get("email_title") &&
                    !desktop.messages().visible(),
                "Reply did not hand off to the selected composer");
        click(desktop, "sendmail_close", 1103);
        require(!desktop.buttons().get("email_title") && model.messages.size() == 1, "Close did not preserve mail");
        require(encodeSessionRecord(model, *shared->content) == record && snapshot(root / "active") == files,
                "Reading/closing wrote state or files");
        click(desktop, "hud_message 0", 1104);
        require(bool(desktop.buttons().get("email_title")), "Mail did not reopen");
        click(desktop, "hud_message 0", 1105);
        require(!desktop.buttons().get("email_title"), "Selected notification did not toggle close");
        click(desktop, "hud_message 0", 1106);
        click(desktop, "hud_hardware", 1107);
        require(!desktop.buttons().get("email_title") && desktop.buttons().get("hw_title"),
                "Local replacement retained mail");
        click(desktop, "hud_message 0", 1108);
        require(!desktop.buttons().get("hw_title") && desktop.buttons().get("email_title"),
                "Mail did not replace a local pane");
        click(desktop, "worldmap_smallmap", 1109);
        require(!desktop.buttons().get("email_title") && desktop.buttons().get("worldmap_largemap"),
                "Map expansion did not retire its local reader");
        click(desktop, "hud_message 0", 1110);
        require(desktop.buttons().get("email_title") && desktop.buttons().get("worldmap_largemap"),
                "Mail did not preserve an already expanded map");
        click(desktop, "email_delete", 1111);
        require(model.messages.empty() && !desktop.buttons().get("email_title"),
                "Delete did not remove only its current entry and close");
        auto restored =
            decodeSessionRecord(encodeSessionRecord(model, *shared->content), model.profile, *shared->content);
        require(restored.messages.empty(), "Deleted mail did not round-trip in the existing record schema");
        require(snapshot(root / "active") == files, "Mail delete performed an unsolicited save");
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        auto next = model.messages[0];
        next.id += 1;
        model.messages.push_back(next);
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        desktop.update(1101);
        model.messages.erase(model.messages.begin());
        desktop.update(2000);
        require(bool(desktop.buttons().get("email_title")), "Reader poll lost its strict integral-second interval");
        model.speed = 0;
        desktop.update(4000);
        require(bool(desktop.buttons().get("email_title")), "Paused policy retired its reader");
        model.speed = 1;
        desktop.update(4001);
        require(!desktop.buttons().get("email_title") && model.messages.size() == 1,
                "Resume did not close a shifted reader");
        click(desktop, "hud_message 0", 4002);
        model.messages.clear();
        click(desktop, "email_delete", 4003);
        require(model.messages.empty() && !desktop.buttons().get("email_title"),
                "Stale deletion changed another message or remained open");
    }
    {
        auto shared = load("long-body");
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        desktop.update(1101);
        const auto pixels = [&] {
            desktop.draw();
            const SDL_Rect area{738, 300, 250, 398};
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
                SDL_RenderReadPixels(renderer.get(), &area), SDL_DestroySurface);
            check(bool(surface));
            std::vector<std::uint8_t> bytes(static_cast<std::size_t>(surface->pitch * surface->h));
            std::memcpy(bytes.data(), surface->pixels, bytes.size());
            check(SDL_RenderPresent(renderer.get()));
            return bytes;
        };
        const auto first = pixels();
        click(desktop, "scrolldown email_body", 1102);
        require(pixels() != first, "Scrollbar did not change the visible mail body");
        click(desktop, "scrollup email_body", 1103);
        require(pixels() == first, "Scrollbar did not restore the first body line");
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        desktop.update(1101);
        require(desktop.messages().show(
                    shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"),
                    shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), 1102),
                "Cannot open modal fixture");
        ++session.state()->messages[0].id;
        desktop.update(3000);
        require(bool(desktop.buttons().get("email_title")), "Pending reader close bypassed modal navigation");
        desktop.messages().close();
        desktop.update(3001);
        require(!desktop.buttons().get("email_title"), "Modal consumed and lost a pending stale-reader close");
    }
    {
        auto shared = load("poll-after");
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        desktop.update(1101);
        ++session.state()->messages[0].id;
        desktop.update(3000);
        require(desktop.buttons().get("email_title") && desktop.messages().visible() && desktop.takeError(),
                "Failed poll published close or lost its error");
        desktop.update(9000);
        require(!desktop.takeError(), "Failed poll retried");
    }
    for (const auto variant : {"start-after", "start-wrong", "start-budget", "scope", "bad-index", "feature"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        require(!desktop.buttons().get("email_title") && desktop.messages().visible() && desktop.takeError(),
                "Invalid mail start published controls or lost failure");
    }
    for (const auto variant : {"delete-after", "delete-wrong", "delete-budget", "suppress", "custom", "translation"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        const auto record = encodeSessionRecord(*session.state(), *shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        if (variant == std::string_view("translation")) {
            for (std::uint32_t now = 1002; now < 1101; ++now) {
                desktop.update(now);
                const auto &caption = desktop.buttons().get("email_from")->caption;
                TextBuffer valid(shared->data, caption);
                require(!caption.ends_with(" e"), "Caption reveal split a combining grapheme");
            }
        }
        desktop.update(1101);
        draw(desktop);
        if (variant == std::string_view("custom"))
            require(desktop.buttons().get("email_title")->caption == "COURRIER", "Custom mail labels fell back");
        if (variant == std::string_view("custom"))
            require(desktop.buttons().get("email_body box")->caption.starts_with("missing(Invalid)"),
                    "Custom missing-host body did not use the public snapshot/format hosts");
        if (variant == std::string_view("translation"))
            require(ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256(),
                    "Translation changed gameplay identity");
        click(desktop, "email_delete", 1102);
        if (std::string_view(variant).starts_with("delete-"))
            require(desktop.buttons().get("email_title") && desktop.messages().visible() && desktop.takeError(),
                    "Failed delete published its intent");
        else if (variant == std::string_view("suppress"))
            require(desktop.buttons().get("email_title") && !desktop.messages().visible(),
                    "Custom suppression called default delete");
        else if (variant == std::string_view("custom"))
            require(!desktop.buttons().get("email_title"), "Custom close did not replace deletion");
        else {
            require(session.state()->messages.empty(), "Translated reader could not delete raw message identity");
            continue;
        }
        require(encodeSessionRecord(*session.state(), *shared->content) == record,
                "Suppressed/failed/custom deletion changed records");
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        const auto foreign = buttons.add("foreign", {0, 0, 1, 1});
        auto token = std::make_shared<std::atomic_bool>(false);
        const auto entry = NotificationIdentity{NotificationKind::Message, 0, session.state()->messages[0].id};
        {
            MailReader reader(*renderer, shared->data, *shared->content, "en", shared->assets->fonts,
                              shared->assets->theme, buttons, messages, session, *shared->resources, entry, 0, false,
                              token);
            const SDL_Rect clip{1, 2, 10, 20};
            check(SDL_SetRenderClipRect(renderer.get(), &clip));
            reader.draw();
            SDL_Rect restored{};
            check(SDL_GetRenderClipRect(renderer.get(), &restored));
            require(SDL_RenderClipEnabled(renderer.get()) && SDL_RectsEqual(&clip, &restored),
                    "Mail drawing changed caller clip");
            check(SDL_SetRenderClipRect(renderer.get(), nullptr));
            buttons.remove("email_title");
            const auto replacement = buttons.add("email_title", {0, 0, 1, 1});
            token->store(true);
            reader.update(200);
            reader.cancel();
            require(buttons.contains(replacement) && buttons.contains(foreign),
                    "Mail cancellation removed reused or foreign controls");
            buttons.remove(replacement);
        }
        require(buttons.drawing().size() == 1, "Mail teardown retained controls");
    }
    for (const auto variant : {"reply-after", "reply-wrong", "reply-budget", "reply-conflict", "reply-suppress"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        session.state()->draft = {"Kept", "subject", "body", -1};
        const auto before = encodeSessionRecord(*session.state(), *shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "email_reply", 1100);
        require(desktop.buttons().get("email_title") && !desktop.buttons().get("sendmail_title") &&
                    encodeSessionRecord(*session.state(), *shared->content) == before,
                "Failed or suppressed reply changed the draft/reader");
        if (variant != std::string_view("reply-suppress"))
            require(desktop.messages().visible() && desktop.takeError(), "Failed reply hid its error");
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        const auto draft = session.state()->draft;
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        session.state()->messages.clear();
        click(desktop, "email_reply", 1100);
        require(!desktop.buttons().get("email_title") && !desktop.buttons().get("sendmail_title") &&
                    session.state()->draft.to == draft.to && session.state()->draft.body == draft.body,
                "Stale reply opened a composer or changed the draft");
    }
    try {
        auto shared = load("requires");
        throw std::logic_error("Mail feature accepted without formatter");
    } catch (const std::runtime_error &why) {
        require(std::string_view(why.what()).find("desktop-mail-v1 requires") != std::string_view::npos,
                "Unexpected mail requirement error");
    }
    std::cout << "Renderer: " << SDL_GetRendererName(renderer.get()) << "\nMail reader contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("mail-reader-contract ROOT ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string value = argv[i];
            return fs::path(std::u8string(value.begin(), value.end()));
        };
        run(path(1), path(2), path(3), path(4));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Mail: " << why.what() << '\n';
        return 1;
    }
}
