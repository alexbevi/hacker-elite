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
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Address picker", 1024, 768, 0),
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
                ContentSet::load({base, root / ("address-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Address" + std::to_string(++serial), "address-private-key"},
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
            throw std::runtime_error("Missing address control: " + std::string(name) + " in " + variantName +
                                     " profile " + std::to_string(serial) + ": " +
                                     desktop.takeError().value_or("no provider error"));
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

    const auto contacts = [&](GameSession &session, const CatalogLoginData &shared, std::vector<std::string> values) {
        auto &model = *session.state();
        require(!model.missions.empty() && model.missionBoard, "Contact fixture needs the initial mission and board");
        const auto original = model.missions.front();
        model.missions.clear();
        for (std::size_t i = 0; i < values.size(); ++i) {
            auto mission = original;
            mission.id = static_cast<std::uint32_t>(model.missionBoard->nextMissionId++);
            mission.contact = values[i];
            mission.details.arguments["contact"] = values[i];
            model.missions.push_back(std::move(mission));
        }
        model.validate(*shared.content);
    };
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        contacts(session, *shared, {"first", "second", "first"});
        auto &model = *session.state();
        model.draft = {"Before", "Subject", "Body", model.gateway.files.at(0)->data};
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "sendmail_tto", 1100);
        require(text(desktop, "sendmail_addressbook 0") == "first" &&
                    text(desktop, "sendmail_addressbook 1") == "second" &&
                    text(desktop, "sendmail_addressbook 2") == "first",
                "Address rows sorted or deduplicated contacts");
        for (unsigned i = 0; i < 3; ++i) {
            const auto rect = desktop.buttons().get("sendmail_addressbook " + std::to_string(i))->bounds;
            require(rect.x == 578 && rect.y == 210 && rect.w == 140 && rect.h == 15,
                    "Rows did not begin at the native anchor");
        }
        desktop.update(1182);
        draw(desktop);
        require(desktop.buttons().get("sendmail_addressbook 1")->bounds.y == 219 &&
                    desktop.buttons().get("sendmail_addressbook 2")->bounds.y == 219,
                "Address movement lost native float velocity/truncation");
        model.speed = 0;
        desktop.update(1432);
        require(desktop.buttons().get("sendmail_addressbook 1")->bounds.y == 230 &&
                    desktop.buttons().get("sendmail_addressbook 2")->bounds.y == 250,
                "Address rows lost staggered deadlines or paused animation");
        // Rows retain the values captured at opening even if the mission list changes.
        std::swap(model.missions[0], model.missions[1]);
        click(desktop, "sendmail_addressbook 1", 1500);
        require(!desktop.buttons().get("sendmail_addressbook 0") && text(desktop, "sendmail_to") == "Before",
                "Selection changed To before update or retained the picker");
        desktop.update(1500);
        require(text(desktop, "sendmail_to").empty(), "Selected To did not start at the zero prefix");
        desktop.update(1800);
        require(text(desktop, "sendmail_to") == "second" && text(desktop, "sendmail_subject") == "Subject" &&
                    text(desktop, "sendmail_body box") == "Body" && model.draft.attachment.has_value(),
                "Selection used changed mission order or changed sibling fields/attachment");
        click(desktop, "sendmail_tto", 1801);
        desktop.update(2301);
        require(text(desktop, "sendmail_addressbook 0") == "second", "Reopening did not refresh the contact snapshot");
        click(desktop, "sendmail_tto", 2302);
        require(!desktop.buttons().get("sendmail_addressbook 0") && desktop.buttons().get("linksscreen_link 0"),
                "Toggle removed unrelated desktop controls");
        click(desktop, "sendmail_tto", 2303);
        click(desktop, "sendmail_clear", 2304);
        require(desktop.buttons().get("sendmail_addressbook 0") && text(desktop, "sendmail_to") == " ",
                "Clear changed picker lifetime");
        click(desktop, "hud_hardware", 2305);
        desktop.update(3000);
        require(!desktop.buttons().get("sendmail_addressbook 0") && desktop.buttons().get("hw_title"),
                "Local retirement retained address rows");
        require(snapshot(root / "active") == files, "Address selection performed an unsolicited save");
        const auto roundtrip =
            decodeSessionRecord(encodeSessionRecord(model, *shared->content), model.profile, *shared->content);
        require(roundtrip.draft.to == " ", "Retained address draft failed the existing record schema");
    }
    for (const auto variant : {"", "translation"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        contacts(session, *shared, {});
        session.state()->draft.to = "Kept";
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "sendmail_tto", 1100);
        desktop.update(1200);
        draw(desktop);
        require(text(desktop, "sendmail_addressbook 0") ==
                        (std::string_view(variant).empty() ? "No contacts" : "Aucun contact e\u0301") &&
                    desktop.buttons().get("sendmail_addressbook 0")->tooltip.empty() &&
                    !desktop.buttons().get("sendmail_addressbook 1"),
                "Empty contact presentation or tooltip changed");
        click(desktop, "sendmail_addressbook 0", 1201);
        desktop.update(1500);
        require(desktop.buttons().get("sendmail_addressbook 0") && text(desktop, "sendmail_to") == "Kept",
                "Empty row selected a fabricated recipient");
        click(desktop, "sendmail_tto", 1501);
        require(!desktop.buttons().get("sendmail_addressbook 0"), "Empty picker did not toggle closed");
    }
    for (const auto variant : {"bad-row", "bad-tooltip"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        contacts(session, *shared, {"one", "two"});
        const auto record = encodeSessionRecord(*session.state(), *shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "sendmail_tto", 1100);
        require(desktop.messages().visible() && desktop.takeError() &&
                    !desktop.buttons().get("sendmail_addressbook 0") &&
                    encodeSessionRecord(*session.state(), *shared->content) == record,
                "Failed address preparation published partial controls/state");
    }
    for (const auto variant : {"choose-bad-glyph", "translation"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        const bool translated = variant == std::string_view("translation");
        contacts(session, *shared, {translated ? "value e\u0301" : "\U0010ffff"});
        session.state()->draft.to = "Kept";
        const auto record = encodeSessionRecord(*session.state(), *shared->content);
        const auto catalog = root / "address-translation/locales/en.json";
        std::vector<std::uint8_t> original;
        if (translated) {
            original = Detail::readFile(catalog, 65536);
            std::ofstream changed(catalog);
            changed << "changed after content load";
        }
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "sendmail_tto", 1100);
        desktop.update(1600);
        draw(desktop);
        if (translated)
            require(text(desktop, "sendmail_addressbook 0") == "Choix e\u0301 value e\u0301",
                    "Frozen translation lost contact framing");
        click(desktop, "sendmail_addressbook 0", 1601);
        desktop.update(2301);
        draw(desktop);
        if (translated) {
            require(!desktop.buttons().get("sendmail_addressbook 0") &&
                        text(desktop, "sendmail_to") == "value e\u0301",
                    "Translated label changed the raw recipient");
            require(ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256(),
                    "Catalog-only address translation changed gameplay identity");
            std::ofstream restored(catalog, std::ios::binary);
            restored.write(reinterpret_cast<const char *>(original.data()), static_cast<std::streamsize>(original.size()));
        } else {
            require(desktop.buttons().get("sendmail_addressbook 0") && text(desktop, "sendmail_to") == "Kept" &&
                        encodeSessionRecord(*session.state(), *shared->content) == record &&
                        desktop.messages().visible() && desktop.takeError(),
                    "Failed recipient preparation published effects or hid its error");
        }
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        contacts(session, *shared, {"one", "two"});
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "sendmail_tto", 1100);
        const auto row = desktop.buttons().get("sendmail_addressbook 1");
        const auto before = row->bounds;
        desktop.buttons().remove("sendmail_addressbook 0");
        const auto replacement = desktop.buttons().add("sendmail_addressbook 0", {0, 0, 1, 1});
        desktop.update(1120);
        require(desktop.messages().visible() && desktop.takeError() && SDL_RectsEqual(&before, &row->bounds),
                "Picker registration loss advanced movement or hid its error");
        desktop.messages().close();
        desktop.update(5000);
        require(!desktop.takeError() && SDL_RectsEqual(&before, &row->bounds) && desktop.buttons().contains(replacement),
                "Failed picker retried movement or removed its replacement");
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        contacts(session, *shared, {"chosen"});
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_message 0", 1001);
        click(desktop, "email_reply", 1100);
        desktop.update(1200);
        click(desktop, "sendmail_tto", 1201);
        click(desktop, "sendmail_addressbook 0", 1202);
        desktop.update(2100);
        require(text(desktop, "sendmail_to") == "chosen" && text(desktop, "sendmail_subject") == "RE your email" &&
                    text(desktop, "sendmail_body box").starts_with("RE your email\n'"),
                "Contact selection restarted or canceled sibling reply deadlines");
        click(desktop, "sendmail_tto", 2101);
        click(desktop, "hud_hardware", 2102);
        require(!desktop.buttons().get("sendmail_addressbook 0"), "Reply retirement retained its picker");
    }
    {
        auto shared = load();
        ButtonManager buttons;
        const auto value = shared->content->catalogs().format("en",
                                                   "org.hackerelite.base:desktop.compose.address.contact",
                                                   {{"value", std::string("contact")}});
        auto label = prepareRemoteText(shared->data, shared->assets->fonts, value, RemoteTextStyle::Button,
                                       {578, 210, 140, 15}, true);
        const auto foreign = buttons.add("foreign", {0, 0, 1, 1});
        std::shared_ptr<Button> reused;
        {
            MailPicker picker(*renderer, shared->assets->fonts, shared->assets->theme, buttons,
                              {"sendmail_addressbook", {578, 210, 140, 15}, 20}, {{0, std::move(label), {}, 0}}, 0,
                              [](std::size_t) {});
            auto original = buttons.get("sendmail_addressbook 0");
            buttons.remove(original);
            reused = buttons.add("sendmail_addressbook 0", {0, 0, 1, 1});
        }
        require(buttons.contains(foreign) && buttons.contains(reused) && buttons.drawing().size() == 2,
                "Picker teardown removed reused or unrelated controls");
    }
    std::cout << "Renderer: " << SDL_GetRendererName(renderer.get()) << "\nMail address book contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("mail-address-book-contract ROOT ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string v = argv[i];
            return fs::path(std::u8string(v.begin(), v.end()));
        };
        run(path(1), path(2), path(3), path(4));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Address book: " << why.what() << '\n';
        return 1;
    }
}
