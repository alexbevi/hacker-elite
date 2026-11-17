// SPDX-License-Identifier: GPL-3.0-or-later
#include "file_bank_fixture.h"
#include "app/desktop.h"
#include "ui/mail_picker.h"
#include "i18n/text_buffer.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <fstream>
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
        shared->assets->theme.load(
            "NAME: Mail buttons\nAUTHOR: Tests\nCOMMENT: Distinct state colors\n"
            "ButtonNormalA 0 0 1\nButtonNormalB 0 0 1\n"
            "ButtonHighlightedA 1 0 0\nButtonHighlightedB 1 0 0\n"
            "ButtonClickedA 0 1 0\nButtonClickedB 0 1 0\n");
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
        // Settle the initial world sweep before checking UI-only state changes.
        auto sweep = session.prepareSecurity(SecurityEvent::Update);
        session.commitSecurity(sweep);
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
    const auto buttonPixels = [&](Desktop &desktop, std::initializer_list<std::string_view> ids,
                                  std::string_view selected = {}, Rgb color = {}) {
        desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
            SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
        check(bool(pixels));
        for (const auto id : ids) {
            const auto bounds = desktop.buttons().get(id)->bounds;
            Uint8 r, g, b, a;
            check(SDL_ReadSurfacePixel(pixels.get(), bounds.x + 2, bounds.y + 2, &r, &g, &b, &a));
            const auto expected = id == selected ? color : Rgb{0, 0, 255};
            if (r != expected.r || g != expected.g || b != expected.b || a != 255)
                throw std::runtime_error("Mail button background lost its normal, hover or pressed color: " +
                                         std::string(id));
        }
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
        model.gateway.files = Test::placedFiles(model.gateway.memory,
            {{{"A",1,2,4,1,2.f,0},40}, {{"B",2,3,0,0,1.f,1},5}, {{"A",2,1,0,0,1.f,1},20}});
        model.draft = {"Before", "Subject", "Body", model.gateway.files.atMemory(6)->data, {{1, "Retained claim"}}};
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
        require(text(desktop, "sendmail_file") == "File: B", "Restored copied attachment lost its label");
        click(desktop, "sendmail_file", 1100);
        require(text(desktop, "sendmail_file 0") == "A" && text(desktop, "sendmail_file 1") == "B" &&
                    text(desktop, "sendmail_file 2") == "A",
                "File rows lost sparse-index order or duplicate versions");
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
        buttonPixels(desktop, {"sendmail_file 0", "sendmail_file 1", "sendmail_file 2",
                               "sendmail_file", "sendmail_close", "sendmail_clear", "sendmail_send"});
        for (const auto id : {"sendmail_file 0", "sendmail_file 1", "sendmail_file 2"}) {
            const auto row = desktop.buttons().get(id);
            desktop.buttons().highlight(row);
            buttonPixels(desktop, {"sendmail_file 0", "sendmail_file 1", "sendmail_file 2"}, id, {255, 0, 0});
            desktop.buttons().press(row);
            buttonPixels(desktop, {"sendmail_file 0", "sendmail_file 1", "sendmail_file 2"}, id, {0, 255, 0});
            desktop.buttons().resetInteraction();
        }
        click(desktop, "sendmail_tto", 1433);
        desktop.update(2000);
        require(desktop.buttons().get("sendmail_file 0") && desktop.buttons().get("sendmail_addressbook 0"),
                "Pickers did not coexist");
        buttonPixels(desktop, {"sendmail_file 0", "sendmail_file 1", "sendmail_file 2",
                               "sendmail_addressbook 0"});
        click(desktop, "sendmail_file 2", 2001);
        require(!desktop.buttons().get("sendmail_file 0") && desktop.buttons().get("sendmail_addressbook 0") &&
                    model.draft.attachment && model.draft.attachment->title == "A" && model.draft.attachment->version == 2.f && model.draft.to == "Before" && model.draft.subject == "Subject" &&
                    model.draft.body == "Body" && text(desktop, "sendmail_file") == "File: A" &&
                    model.draft.claims == std::vector<MissionClaim>{{1, "Retained claim"}},
                "File selection lost current first-title match, committed fields or sibling picker");
        const auto record =
            decodeSessionRecord(encodeSessionRecord(model, *shared->content), model.profile, *shared->content);
        require(record.draft.attachment && record.draft.attachment->version == 2.f && record.gateway.files.at(0)->data.version == 2.f,
                "Attachment metadata did not round-trip");
        const auto attached = *model.draft.attachment;
        require(attached == model.gateway.files.at(0)->data && model.gateway.files.erase(model.gateway.files.at(0)->id),
                "Attachment did not copy complete metadata from the first matching file");
        const auto afterDeletion = decodeSessionRecord(encodeSessionRecord(model, *shared->content),
                                                        model.profile, *shared->content);
        require(afterDeletion.draft.attachment == attached && text(desktop, "sendmail_file") == "File: A",
                "Source deletion changed the displayed or persisted attachment copy");
        click(desktop, "sendmail_file", 2002);
        desktop.update(2502);
        click(desktop, "sendmail_clear", 2503);
        require(desktop.buttons().get("sendmail_file 0") && desktop.buttons().get("sendmail_addressbook 0") &&
                    model.draft.attachment == std::nullopt && text(desktop, "sendmail_file") == "File: None attached" &&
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
        session.state()->gateway.files.format();
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "sendmail_file", 1100);
        desktop.update(1600);
        draw(desktop);
        buttonPixels(desktop, {"sendmail_file 0"});
        require(text(desktop, "sendmail_file 0") ==
                        (std::string_view(variant).empty() ? "No files" : "Aucun fichier e\u0301") &&
                    desktop.buttons().get("sendmail_file 0")->tooltip.empty() &&
                    !desktop.buttons().get("sendmail_file 1"),
                "Empty file presentation changed");
        click(desktop, "sendmail_file 0", 1601);
        require(desktop.buttons().get("sendmail_file 0") && session.state()->draft.attachment == std::nullopt,
                "Empty file row selected an attachment");
        click(desktop, "sendmail_file", 1602);
        require(!desktop.buttons().get("sendmail_file 0"), "Empty picker did not toggle closed");
    }
    for (const auto variant : {"bad-row", "bad-tooltip"}) {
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
    for (const auto variant : {"bad-attachment", "translation"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        inventory(session, *shared);
        const bool translated = variant == std::string_view("translation");
        if (!translated)
            session.state()->draft.attachment.reset();
        const auto record = encodeSessionRecord(*session.state(), *shared->content);
        const auto catalog = root / "files-translation/locales/en.json";
        std::vector<std::uint8_t> original;
        if (translated) {
            original = Detail::readFile(catalog, 65536);
            std::ofstream changed(catalog);
            changed << "changed after content load";
        }
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "sendmail_file", 1100);
        desktop.update(1600);
        draw(desktop);
        if (translated)
            require(text(desktop, "sendmail_file 0") == "Choix e\u0301 A", "Frozen translation lost file framing");
        click(desktop, "sendmail_file 0", 1601);
        draw(desktop);
        if (translated) {
            require(!desktop.buttons().get("sendmail_file 0") && session.state()->draft.attachment && session.state()->draft.attachment->title == "A" &&
                        text(desktop, "sendmail_file") == "File: A",
                    "Translated framing changed the raw attachment selection");
            require(ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256(),
                    "Catalog-only file translation changed gameplay identity");
            std::ofstream restored(catalog, std::ios::binary);
            restored.write(reinterpret_cast<const char *>(original.data()), static_cast<std::streamsize>(original.size()));
        } else {
            require(desktop.buttons().get("sendmail_file 0") &&
                        encodeSessionRecord(*session.state(), *shared->content) == record &&
                        text(desktop, "sendmail_file") == "File: None attached" && desktop.messages().visible() &&
                        desktop.takeError(),
                    "Failed attachment label preparation published effects or hid its error");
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
        auto &files = session.state()->gateway.files;
        Test::editFile(files, 1, [](FileData &file) { file.title = "Changed"; });
        if (!missing) files.insert({"B",2,1,0,0,3.f,1},2);
        click(desktop, "sendmail_file 1", 1601);
        require(session.state()->draft.attachment && session.state()->draft.attachment->title == "B" &&
                    session.state()->draft.attachment->version == (missing ? 1.f : 3.f) &&
                    text(desktop, "sendmail_file") == "File: B",
                "Captured raw title did not resolve against the current bank while a missing title preserves its copy");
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
        Test::resizeBank(model.gateway.files, model.gateway.memory);
        model.gateway.files.format();
        for (unsigned i = 0; i < 256; ++i)
            model.gateway.files.insert({"F" + std::to_string(i),2,1,0,0,1.f,1},i * 2);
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
