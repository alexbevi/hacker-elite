// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "ui/mail_picker.h"
#include "i18n/text_buffer.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <iostream>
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
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("File picker", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    std::string variantName;
    const auto load = [&](std::string_view variant = {}) {
        variantName = variant;
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(icu),    utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font)};
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("files-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Files" + std::to_string(++serial), "files-private-key"},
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
            throw std::runtime_error("Missing file control: " + std::string(name) + " in " + variantName + " profile " +
                                     std::to_string(serial) + ": " + desktop.takeError().value_or("no provider error"));
        SDL_Event event{};
        event.type = type;
        event.button.windowID = SDL_GetWindowID(window.get());
        event.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), control->bounds.x + 1.f, control->bounds.y + 1.f,
                                            &event.button.x, &event.button.y));
        if (type == SDL_EVENT_MOUSE_MOTION) {
            const auto x = event.button.x, y = event.button.y;
            event.motion.windowID = SDL_GetWindowID(window.get());
            event.motion.x = x;
            event.motion.y = y;
        }
        desktop.event(event, now);
    };
    const auto open = [&](Desktop &desktop) {
        desktop.start(0);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_sendmail", 1001);
    };
    const auto draw = [&](Desktop &desktop) {
        desktop.draw();
        check(SDL_RenderPresent(renderer.get()));
    };

    const auto text = [&](Desktop &desktop, std::string_view id) {
        const auto value = desktop.buttons().get(id);
        require(bool(value), "Missing composer field");
        return value->caption;
    };

    const auto inventory = [&](GameSession &session, const CatalogLoginData &shared) {
        auto &model = *session.state();
        model.gateway.memory = 128;
        model.gateway.software = {{"A", 2, 40, 2.f}, {"B", 3, 5, 1.f}, {"A", 1, 20, 1.f}};
        model.draft = {"Before", "Subject", "Body", 6};
        model.validate(*shared.content);
    };
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        inventory(session, *shared);
        auto &model = *session.state();
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        require(text(desktop, "sendmail_file") == "File: B", "Restored occupied-slot attachment lost its label");
        click(desktop, "sendmail_file", 1100);
        require(text(desktop, "sendmail_file 0") == "B" && text(desktop, "sendmail_file 1") == "A" &&
                    text(desktop, "sendmail_file 2") == "A",
                "File rows lost ascending slots or duplicate versions");
        for (unsigned i = 0; i < 3; ++i) {
            const auto rect = desktop.buttons().get("sendmail_file " + std::to_string(i))->bounds;
            require(rect.x == 598 && rect.y == 683 && rect.w == 120 && rect.h == 15,
                    "Files did not begin at the native anchor");
        }
        desktop.update(1182);
        draw(desktop);
        require(desktop.buttons().get("sendmail_file 1")->bounds.y == 675 &&
                    desktop.buttons().get("sendmail_file 2")->bounds.y == 675,
                "File movement lost negative float displacement/truncation");
        model.speed = 0;
        desktop.update(1432);
        require(desktop.buttons().get("sendmail_file 1")->bounds.y == 666 &&
                    desktop.buttons().get("sendmail_file 2")->bounds.y == 649,
                "File movement lost staggered deadlines or stopped while paused");
        click(desktop, "sendmail_tto", 1433);
        desktop.update(2000);
        require(desktop.buttons().get("sendmail_file 0") && desktop.buttons().get("sendmail_addressbook 0"),
                "Pickers did not coexist");
        click(desktop, "sendmail_file 2", 2001);
        require(!desktop.buttons().get("sendmail_file 0") && desktop.buttons().get("sendmail_addressbook 0") &&
                    model.draft.attachment == 20 && model.draft.to == "Before" && model.draft.subject == "Subject" &&
                    model.draft.body == "Body" && text(desktop, "sendmail_file") == "File: A",
                "File selection lost current lowest-title match, committed fields or sibling picker");
        const auto record =
            decodeSessionRecord(encodeSessionRecord(model, *shared->content), model.profile, *shared->content);
        require(record.draft.attachment == 20 && record.gateway.software[0].version == 2.f,
                "Attachment metadata did not round-trip");
        click(desktop, "sendmail_file", 2002);
        desktop.update(2502);
        click(desktop, "sendmail_clear", 2503);
        require(desktop.buttons().get("sendmail_file 0") && desktop.buttons().get("sendmail_addressbook 0") &&
                    model.draft.attachment == -1 && text(desktop, "sendmail_file") == "File: None attached" &&
                    text(desktop, "sendmail_body box") == " ",
                "Clear lost picker lifetime or attachment reset");
        click(desktop, "sendmail_file", 2504);
        require(!desktop.buttons().get("sendmail_file 0") && desktop.buttons().get("sendmail_addressbook 0"),
                "File toggle retired its sibling");
        click(desktop, "sendmail_file", 2505);
        click(desktop, "hud_hardware", 2506);
        require(!desktop.buttons().get("sendmail_file 0") && !desktop.buttons().get("sendmail_addressbook 0") &&
                    desktop.buttons().get("hw_title"),
                "Local retirement retained file rows");
        require(snapshot(root / "active") == files, "File selection performed an unsolicited save");
    }
    for (const auto variant : {"", "translation"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        session.state()->gateway.software.clear();
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "sendmail_file", 1100);
        desktop.update(1600);
        draw(desktop);
        require(text(desktop, "sendmail_file 0") ==
                        (std::string_view(variant).empty() ? "No files" : "Aucun fichier e\u0301") &&
                    desktop.buttons().get("sendmail_file 0")->tooltip.empty() &&
                    !desktop.buttons().get("sendmail_file 1"),
                "Empty file presentation changed");
        click(desktop, "sendmail_file 0", 1601);
        require(desktop.buttons().get("sendmail_file 0") && session.state()->draft.attachment == -1,
                "Empty file row selected an attachment");
        click(desktop, "sendmail_file", 1602);
        require(!desktop.buttons().get("sendmail_file 0"), "Empty picker did not toggle closed");
    }
    for (const auto variant : {"menu-after", "menu-wrong", "menu-budget", "duplicate", "bad-index", "mixed"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        inventory(session, *shared);
        const auto record = encodeSessionRecord(*session.state(), *shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "sendmail_file", 1100);
        require(desktop.messages().visible() && desktop.takeError() && !desktop.buttons().get("sendmail_file 0") &&
                    encodeSessionRecord(*session.state(), *shared->content) == record,
                "Failed file preparation published partial controls or state");
    }
    for (const auto variant : {"choose-after", "choose-wrong", "choose-budget", "choose-phase", "choose-suppress",
                               "bad-slot", "custom", "translation"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        inventory(session, *shared);
        const auto record = encodeSessionRecord(*session.state(), *shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "sendmail_file", 1100);
        desktop.update(1600);
        draw(desktop);
        if (variant == std::string_view("custom"))
            require(text(desktop, "sendmail_file 0") == "Alias B", "Custom file label fell back");
        if (variant == std::string_view("translation"))
            require(text(desktop, "sendmail_file 0") == "Choix e\u0301 B", "Translation lost file framing");
        click(desktop, "sendmail_file 0", 1601);
        draw(desktop);
        if (variant == std::string_view("custom") || variant == std::string_view("translation")) {
            const auto slot = variant == std::string_view("custom") ? 40 : 5;
            require(!desktop.buttons().get("sendmail_file 0") && session.state()->draft.attachment == slot &&
                        text(desktop, "sendmail_file") == (slot == 40 ? "File: A" : "File: B"),
                    "Selected policy or translated framing changed the wrong attachment");
            if (variant == std::string_view("translation"))
                require(ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256(),
                        "Catalog-only file translation changed gameplay identity");
        } else {
            require(desktop.buttons().get("sendmail_file 0") &&
                        encodeSessionRecord(*session.state(), *shared->content) == record &&
                        text(desktop, "sendmail_file") == "File: B",
                    "Failed or suppressed selection published effects");
            if (variant != std::string_view("choose-suppress"))
                require(desktop.messages().visible() && desktop.takeError(), "Failed file selection hid its error");
        }
    }
    for (const bool missing : {false, true}) {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        inventory(session, *shared);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "sendmail_file", 1100);
        desktop.update(1600);
        auto &files = session.state()->gateway.software;
        files[1].title = "Changed";
        if (!missing)
            files.push_back({"B", 1, 2, 3.f});
        click(desktop, "sendmail_file 0", 1601);
        require(session.state()->draft.attachment == (missing ? -1 : 2) &&
                    text(desktop, "sendmail_file") == (missing ? "File: None attached" : "File: B"),
                "Captured raw title did not resolve against the current source-model inventory");
    }
    {
        auto shared = load("reverse");
        GameSession session;
        prepare(*shared, session);
        inventory(session, *shared);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "sendmail_file", 1100);
        desktop.update(1600);
        require(text(desktop, "sendmail_file 0") == "A", "Custom file order fell back");
        click(desktop, "sendmail_file 0", 1601);
        require(session.state()->draft.attachment == 20, "Reordered row selected its display position");
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        inventory(session, *shared);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_message 0", 1001);
        click(desktop, "email_reply", 1100);
        desktop.update(1200);
        const auto to = text(desktop, "sendmail_to"), subject = text(desktop, "sendmail_subject"),
                   body = text(desktop, "sendmail_body box");
        click(desktop, "sendmail_file", 1201);
        click(desktop, "sendmail_file 0", 1202);
        require(session.state()->draft.to == to && session.state()->draft.subject == subject &&
                    session.state()->draft.body == body,
                "Attachment selection did not capture visible committed prefixes");
        desktop.update(2100);
        require(text(desktop, "sendmail_subject") == "RE your email" &&
                    text(desktop, "sendmail_body box").starts_with("RE your email\n'"),
                "File selection restarted or canceled reply deadlines");
        click(desktop, "sendmail_file", 2101);
        click(desktop, "worldmap_smallmap", 2102);
        require(!desktop.buttons().get("sendmail_file 0"), "Map retirement retained file rows");
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.memory = 512;
        model.gateway.software.clear();
        for (unsigned i = 0; i < 256; ++i)
            model.gateway.software.push_back({"F" + std::to_string(i), 1, i * 2, 1.f});
        model.validate(*shared->content);
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "sendmail_file", 1100);
        desktop.update(1600);
        require(!desktop.messages().visible() && text(desktop, "sendmail_file 255") == "F255" &&
                    desktop.buttons().get("sendmail_file 255")->bounds.y == 683 - 17 * 255 &&
                    !desktop.buttons().get("sendmail_file 256"),
                "Maximum inventory exceeded script budgets or changed unclamped geometry");
    }
    std::cout << "Renderer: " << SDL_GetRendererName(renderer.get()) << "\nMail file picker contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("mail-files-contract ROOT ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string v = argv[i];
            return fs::path(std::u8string(v.begin(), v.end()));
        };
        run(path(1), path(2), path(3), path(4));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "File picker: " << why.what() << '\n';
        return 1;
    }
}
