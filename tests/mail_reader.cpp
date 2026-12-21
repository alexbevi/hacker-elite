// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <fstream>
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
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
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
        // Settle the initial world sweep before checking UI-only state changes.
        auto sweep = session.prepareSecurity(SecurityEvent::Update);
        session.commitSecurity(sweep);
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
        shared->assets->theme.load(
            "NAME: Mail buttons\nAUTHOR: Tests\nCOMMENT: Distinct state colors\n"
            "ButtonNormalA 0 0 1\nButtonNormalB 0 0 1\n"
            "ButtonHighlightedA 1 0 0\nButtonHighlightedB 1 0 0\n"
            "ButtonClickedA 0 1 0\nButtonClickedB 0 1 0\n");
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.messages[0].date = 3720;
        model.messages[0].links = {model.account.bank, "127.0.0.1"};
        model.messages[0].codes = {{model.account.bank, "secret-b"}, {"127.0.0.1", "secret-a"}};
        model.messages[0].attachment = FileData{"Survey {Analyzer}", 2, 2, 0, 0, 1.25f, 24};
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
                    body.find("secret-a") < body.find("secret-b") &&
                    body.ends_with("\n\nAttached file: Survey {Analyzer}"),
                "Mail links, codes or attachment caption changed");
        const auto buttonPixels = [&](std::string_view selected, Rgb expected, std::string_view capture) {
            desktop.draw();
            const SDL_Rect area{728, 703, 289, 15};
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
                SDL_RenderReadPixels(renderer.get(), &area), SDL_DestroySurface);
            check(bool(pixels));
            for (const auto id : {"email_close", "email_reply", "email_delete"}) {
                const auto bounds = desktop.buttons().get(id)->bounds;
                Uint8 r, g, b, a;
                check(SDL_ReadSurfacePixel(pixels.get(), bounds.x - area.x + 2, 2, &r, &g, &b, &a));
                const auto color = selected == id ? expected : Rgb{0, 0, 255};
                require(r == color.r && g == color.g && b == color.b && a == 255,
                        "Mail footer background lost its normal, hover or pressed color");
            }
            if (!capture.empty())
                check(SDL_SaveBMP(pixels.get(), utf8(root / capture).c_str()));
            check(SDL_RenderPresent(renderer.get()));
        };
        buttonPixels({}, {}, "mail-buttons-normal.bmp");
        for (const auto id : {"email_close", "email_reply", "email_delete"}) {
            const auto bounds = desktop.buttons().get(id)->bounds;
            SDL_Event motion{};
            motion.type = SDL_EVENT_MOUSE_MOTION;
            motion.motion.windowID = SDL_GetWindowID(window.get());
            check(SDL_RenderCoordinatesToWindow(renderer.get(), bounds.x + 2.f, bounds.y + 2.f,
                                                &motion.motion.x, &motion.motion.y));
            desktop.event(motion, 1101);
            buttonPixels(id, {255, 0, 0}, id == std::string_view("email_reply") ? "mail-buttons-hover.bmp" : "");
            click(desktop, id, 1101, SDL_EVENT_MOUSE_BUTTON_DOWN);
            buttonPixels(id, {0, 255, 0}, id == std::string_view("email_reply") ? "mail-buttons-pressed.bmp" : "");
            desktop.buttons().pointer(PointerAction::Up, -1, -1);
        }
        desktop.buttons().pointer(PointerAction::Move, -1, -1);
        buttonPixels({}, {}, {});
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
        const auto previousRevision = session.revision();
        require(!session.deleteInboxMessage(previousRevision, 0, 0), "Missing session accepted mail deletion");
        prepare(*shared, session);
        auto &model = *session.state();
        const auto originalId = model.messages[0].id;
        require(!session.deleteInboxMessage(previousRevision, 0, originalId) &&
                    model.messages.size() == 1 && model.messages[0].id == originalId,
                "Stale revision deleted the current inbox message");
        auto next = model.messages[0];
        next.id = model.mail->nextMessageId++;
        model.messages.push_back(next);
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        desktop.update(1101);
        require(session.deleteInboxMessage(session.revision(), 0, originalId), "Current inbox deletion failed");
        require(!session.deleteInboxMessage(session.revision(), 0, originalId) &&
                    model.messages.size() == 1 && model.messages[0].id == next.id,
                "Stale inbox identity deleted the shifted message");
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
        session.state()->messages[0].id = session.state()->mail->nextMessageId++;
        desktop.update(3000);
        require(bool(desktop.buttons().get("email_title")), "Pending reader close bypassed modal navigation");
        desktop.messages().close();
        desktop.update(3001);
        require(!desktop.buttons().get("email_title"), "Modal consumed and lost a pending stale-reader close");
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        session.state()->messages[0].sender.clear();
        session.state()->draft = {"Kept", "subject", "body", {}, {{1, "Retained claim"}}};
        const auto record = encodeSessionRecord(*session.state(), *shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        const auto reader = desktop.buttons().get("email_title");
        click(desktop, "email_reply", 1100);
        require(desktop.messages().visible() && desktop.buttons().get("email_title") == reader &&
                    !desktop.buttons().get("sendmail_title") &&
                    encodeSessionRecord(*session.state(), *shared->content) == record &&
                    snapshot(root / "active") == files,
                "Unknown sender used translated routing, replaced the reader or changed its draft");
        const auto error = desktop.takeError();
        require(error && error->find("no stored sender identity") != std::string::npos,
                "Unknown sender had no explicit diagnostic");
        desktop.messages().close();
        click(desktop, "email_close", 1101);
        require(!desktop.buttons().get("email_title"), "Unknown-sender notice disabled ordinary reader Close");
    }
    for (const auto variant : {"bad-title", "bad-tooltip", "bad-scroll-tip", "bad-header", "bad-date",
                                "bad-subject", "bad-body", "bad-body-limit"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_status", 1001);
        const auto accepted = desktop.buttons().get("status_title");
        click(desktop, "hud_message 0", 1002);
        require(accepted && desktop.buttons().get("status_title") == accepted &&
                    !desktop.buttons().get("email_title") && !desktop.buttons().get("email_body box") &&
                    desktop.messages().visible() && desktop.takeError(),
                "Failed mail preparation replaced the accepted pane or published controls");
    }
    {
        auto shared = load("translation");
        GameSession session;
        prepare(*shared, session);
        require(ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256(),
                "Translation changed gameplay identity");
        const auto catalog = root / "mail-translation/locales/en.json";
        const auto bytes = Detail::readFile(catalog, 65536);
        {
            std::ofstream changed(catalog);
            changed << "changed after content load";
        }
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        require(desktop.buttons().get("email_title")->caption == "Courrier e\u0301",
                "Reader did not use its frozen translated title");
        session.state()->speed = 0;
        for (std::uint32_t now = 1002; now < 1101; ++now) {
            desktop.update(now);
            const auto &caption = desktop.buttons().get("email_from")->caption;
            TextBuffer valid(shared->data, caption);
            require(!caption.ends_with(" e"), "Caption reveal split a combining grapheme");
        }
        desktop.update(1101);
        require(desktop.buttons().get("email_from")->caption == "From : Émetteur e\u0301",
                "Paused reader did not reveal its frozen producer text");
        draw(desktop);
        session.state()->speed = 1;
        click(desktop, "email_delete", 1102);
        require(session.state()->messages.empty() && !desktop.buttons().get("email_title"),
                "Translated reader could not delete raw message identity");
        std::ofstream restored(catalog, std::ios::binary);
        restored.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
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
                              shared->assets->theme, buttons, messages, session, *shared->resources, entry, 0);
            const auto before = encodeSessionRecord(*session.state(), *shared->content);
            buttons.remove("email_delete");
            const auto replacement = buttons.add("email_delete", {0, 0, 1, 1});
            reader.update(50);
            require(reader.takeError() && messages.visible() && !reader.animating() &&
                        !reader.takeCloseRequest() && !reader.takeReplyRequest() &&
                        encodeSessionRecord(*session.state(), *shared->content) == before,
                    "Registration loss advanced mail or hid its error");
            messages.close();
            reader.update(10000);
            require(!reader.takeError() && !messages.visible(), "Failed mail owner retried");
            reader.cancel();
            require(buttons.contains(replacement), "Mail failure cancellation removed a reused control");
            buttons.remove(replacement);
        }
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
    for (const auto variant : {"bad-reply-limit", "bad-reply-glyph"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        session.state()->draft = {"Kept", "subject", "body", {}};
        const auto before = encodeSessionRecord(*session.state(), *shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "email_reply", 1100);
        require(desktop.buttons().get("email_title") && !desktop.buttons().get("sendmail_title") &&
                    encodeSessionRecord(*session.state(), *shared->content) == before,
                "Failed reply preparation changed the draft/reader");
        require(desktop.messages().visible() && desktop.takeError(), "Failed reply hid its error");
        desktop.messages().close();
        desktop.update(10000);
        require(!desktop.takeError() && !desktop.messages().visible(), "Failed reply retried automatically");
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
    for (const auto name : {"feature", "target"}) {
        try {
            auto shared = load(std::string("retired-") + name);
            throw std::logic_error("Retired mail provider accepted");
        } catch (const std::runtime_error &why) {
            require(std::string_view(why.what()).find(std::string_view(name) == "feature" ? "desktop-mail-v1" : "desktop.mail") != std::string_view::npos,
                    "Unexpected retired mail provider rejection");
        }
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "\nRenderer: " << SDL_GetRendererName(renderer.get()) << "\nMail reader contracts passed\n";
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
