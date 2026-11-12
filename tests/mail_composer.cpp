// SPDX-License-Identifier: GPL-3.0-or-later
#include "file_bank_fixture.h"
#include "app/desktop.h"
#include "ui/text_input_owner.h"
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
void require(bool ok, std::string_view why) {
    if (!ok)
        throw std::runtime_error(std::string(why));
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
                ContentSet::load({base, root / ("composer-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Composer" + std::to_string(++serial), "composer-private-key"},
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
            throw std::runtime_error("Missing composer control: " + std::string(name));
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

    const auto key = [&](Desktop &desktop, SDL_Keycode key, std::uint32_t now) {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = SDL_GetWindowID(window.get());
        event.key.key = key;
        desktop.event(event, now);
    };
    const auto type = [&](Desktop &desktop, std::string value, std::uint32_t now) {
        SDL_Event event{};
        event.type = SDL_EVENT_TEXT_INPUT;
        event.text.windowID = SDL_GetWindowID(window.get());
        event.text.text = value.c_str();
        desktop.event(event, now);
    };
    const auto focus = [&](Desktop &desktop, std::string_view id, std::uint32_t now) {
        click(desktop, id, now, SDL_EVENT_MOUSE_MOTION);
    };
    const auto text = [&](Desktop &desktop, std::string_view id) {
        const auto value = desktop.buttons().get(id);
        require(bool(value), "Missing composer field");
        return value->caption;
    };
    {
        const auto props = SDL_CreateProperties();
        check(props != 0);
        {
            TextInputOwner second(*window);
            {
                TextInputOwner first(*window);
                first.start(props);
                require(first.owns(), "First editor did not own SDL input");
                second.start(props);
                first.stop();
                require(second.owns(), "Old editor stopped replacement input");
            }
            require(second.owns() && SDL_TextInputActive(window.get()), "Editor destruction stopped its replacement");
        }
        require(!SDL_TextInputActive(window.get()), "Last editor retained SDL input");
        SDL_DestroyProperties(props);
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.memory = 128;
        Test::resizeBank(model.gateway.files, model.gateway.memory);
        model.gateway.files = Test::placedFiles(128, {{{"File_Copier",2,3,0,0,1,1},40}});
        model.draft = {"Recipient", "Subject", "Body", model.gateway.files.at(0)->data, {{1, "Captured claim"}}};
        const auto seed = model.hosts.front();
        while (model.links.size() < 42) {
            auto host = seed;
            host.address = "composer-host-" + std::to_string(model.links.size());
            model.links.push_back(host.address);
            model.hosts.push_back(std::move(host));
        }
        model.validate(*shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        require(desktop.buttons().get("sendmail_title") && !desktop.messages().visible(),
                "New Mail did not open a composer");
        require(desktop.buttons().get("sendmail_body box")->bounds.y == 275 &&
                    desktop.buttons().get("sendmail_body box")->bounds.w == 273,
                "Composer body geometry changed");
        require(text(desktop, "sendmail_to") == "Recipient" && text(desktop, "sendmail_subject") == "Subject" &&
                    text(desktop, "sendmail_body box") == "Body",
                "Composer did not restore the retained draft");
        require(text(desktop, "sendmail_file") == "File: File_Copier", "Composer did not retain attachment metadata");
        require(desktop.buttons().editable("sendmail_to") && desktop.buttons().editable("sendmail_subject") &&
                    desktop.buttons().editable("sendmail_body box"),
                "Draft fields are not editable");
        click(desktop, "linksscreen_filter", 1001);
        focus(desktop, "sendmail_to", 1002);
        type(desktop, " e\u0301", 1003);
        key(desktop, SDLK_BACKSPACE, 1004);
        require(text(desktop, "sendmail_to") == "Recipient ", "Backspace split a grapheme");
        require(model.draft.to == "Recipient", "Typing prematurely stored the draft");
        key(desktop, SDLK_TAB, 1005);
        require(desktop.buttons().highlighted()->id() == "sendmail_subject", "Tab did not visit Subject after To");
        key(desktop, SDLK_RETURN, 1006);
        require(text(desktop, "sendmail_subject") == "Subject\n", "Return submitted instead of appending a newline");
        key(desktop, SDLK_TAB, 1007);
        require(desktop.buttons().highlighted()->id() == "sendmail_body box", "Tab did not visit body after Subject");
        key(desktop, SDLK_ESCAPE, 1008);
        type(desktop, "a", 1009);
        SDL_Event preedit{};
        preedit.type = SDL_EVENT_TEXT_EDITING;
        preedit.edit.windowID = SDL_GetWindowID(window.get());
        preedit.edit.text = "e\u0301";
        preedit.edit.start = 1;
        preedit.edit.length = 1;
        desktop.event(preedit, 1010);
        draw(desktop);
        require(text(desktop, "sendmail_body box") == "a", "IME preview changed the committed body");
        desktop.storeState();
        require(model.draft.body == "a" && model.draft.claims == std::vector<MissionClaim>{{1, "Captured claim"}},
                "Draft storage captured IME preedit or dropped claim metadata");
        key(desktop, SDLK_ESCAPE, 1011);
        require(text(desktop, "sendmail_body box") == "a", "IME cancel cleared the committed body");
        desktop.event(preedit, 1012);
        type(desktop, "e\u0301", 1013);
        require(text(desktop, "sendmail_body box") == "ae\u0301", "IME commit lost text");
        desktop.event(preedit, 1014);
        focus(desktop, "linksscreen_filtertext", 1015);
        draw(desktop);
        require(SDL_TextInputActive(window.get()), "Composer focus loss stopped the Links editor");
        focus(desktop, "sendmail_body box", 1016);
        type(desktop, " retained", 1017);
        draw(desktop);
        click(desktop, "sendmail_send", 1018);
        require(desktop.messages().visible() && desktop.buttons().get("sendmail_title") && model.messages.size() == 1,
                "Send fabricated delivery or retired the draft");
        desktop.messages().close();
        click(desktop, "sendmail_file", 1019);
        require(!desktop.messages().visible() && desktop.buttons().get("sendmail_file 0"), "File picker did not open");
        const auto body = text(desktop, "sendmail_body box");
        click(desktop, "hud_hardware", 1020);
        require(!desktop.buttons().get("sendmail_title") && desktop.buttons().get("hw_title") &&
                    model.draft.body == body && model.draft.to == "Recipient " &&
                    model.draft.claims == std::vector<MissionClaim>{{1, "Captured claim"}},
                "Local replacement lost visible fields");
        click(desktop, "hud_sendmail", 1021);
        require(text(desktop, "sendmail_body box") == body, "Reopening lost the retained body");
        click(desktop, "worldmap_smallmap", 1022);
        require(!desktop.buttons().get("sendmail_title") && model.draft.body == body, "Map expansion lost the draft");
        click(desktop, "hud_sendmail", 1023);
        click(desktop, "sendmail_clear", 1024);
        require(text(desktop, "sendmail_to") == " " && text(desktop, "sendmail_subject") == " " &&
                    text(desktop, "sendmail_body box") == " " &&
                    text(desktop, "sendmail_file") == "File: None attached" && model.draft.attachment == std::nullopt &&
                    model.draft.claims.empty(),
                "Clear did not reset all visible fields and attachment");
        click(desktop, "sendmail_close", 1025);
        auto restored =
            decodeSessionRecord(encodeSessionRecord(model, *shared->content), model.profile, *shared->content);
        require(restored.draft.to == " " && restored.draft.body == " " && restored.draft.attachment == std::nullopt,
                "Retained draft failed the existing record schema");
        require(snapshot(root / "active") == files, "Composer performed an unsolicited save");
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        focus(desktop, "sendmail_to", 1002);
        type(desktop, std::string(127, 'a'), 1003);
        type(desktop, "e\u0301", 1004);
        require(desktop.messages().visible() && text(desktop, "sendmail_to") == std::string(127, 'a'),
                "Rejected byte-limit edit changed To");
        desktop.messages().close();
        focus(desktop, "sendmail_body box", 1005);
        std::string lines;
        for (unsigned i = 0; i < 100; ++i)
            lines += std::to_string(i) + "\n";
        type(desktop, lines, 1006);
        draw(desktop);
        click(desktop, "scrolldown sendmail_body", 1007);
        focus(desktop, "sendmail_body box", 1008);
        key(desktop, SDLK_ESCAPE, 1009);
        draw(desktop);
        require(text(desktop, "sendmail_body box").empty() && !desktop.messages().visible(),
                "Body shrink failed to clamp the scrollbar");
        SDL_Event foreign{};
        foreign.type = SDL_EVENT_TEXT_INPUT;
        foreign.text.windowID = SDL_GetWindowID(window.get()) + 100;
        foreign.text.text = "foreign";
        desktop.event(foreign, 1010);
        require(text(desktop, "sendmail_body box").empty(), "Foreign window inserted text");
    }
    for (const auto variant : {"bad-title", "bad-tooltip", "bad-field-tip", "bad-scroll-tip"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_status", 1001);
        const auto accepted = desktop.buttons().get("status_title");
        click(desktop, "hud_sendmail", 1002);
        require(accepted && desktop.buttons().get("status_title") == accepted &&
                    !desktop.buttons().get("sendmail_title") && !desktop.buttons().get("sendmail_body box") &&
                    desktop.messages().visible() && desktop.takeError(),
                "Composer preparation replaced the accepted pane or published partial controls");
    }
    for (const auto variant : {"bad-clear-label", "bad-send-title", "bad-send-body", "translation"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.draft = {"Kept", "Fields", "Body", model.gateway.files.at(0)->data};
        const auto record = encodeSessionRecord(model, *shared->content);
        const auto catalog = root / "composer-translation/locales/en.json";
        std::vector<std::uint8_t> original;
        if (variant == std::string_view("translation")) {
            original = Detail::readFile(catalog, 65536);
            std::ofstream changed(catalog);
            changed << "changed after content load";
        }
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        draw(desktop);
        if (variant == std::string_view("translation")) {
            require(ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256() &&
                        text(desktop, "sendmail_title") == "Courrier e\u0301",
                    "Frozen composer translation changed identity or presentation");
        }
        const bool send = std::string_view(variant).starts_with("bad-send");
        click(desktop, send ? "sendmail_send" : "sendmail_clear", 1002);
        if (variant == std::string_view("translation")) {
            require(model.draft.attachment == std::nullopt && text(desktop, "sendmail_to") == " ",
                    "Translated composer could not clear");
            std::ofstream restored(catalog, std::ios::binary);
            restored.write(reinterpret_cast<const char *>(original.data()), static_cast<std::streamsize>(original.size()));
        } else {
            require(text(desktop, "sendmail_to") == "Kept" && encodeSessionRecord(model, *shared->content) == record &&
                        desktop.messages().visible() && desktop.takeError(),
                    "Failed action preparation changed the draft or hid its error");
            desktop.messages().close();
            desktop.update(10000);
            require(!desktop.messages().visible() && !desktop.takeError(), "Failed composer retried automatically");
        }
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto token = std::make_shared<std::atomic_bool>(false);
        const auto foreign = buttons.add("foreign", {0, 0, 1, 1});
        {
            MailComposer composer(*renderer, shared->data, *shared->content, "en", shared->assets->fonts,
                                  shared->assets->theme, buttons, messages, session, *shared->resources,
                                  session.state()->draft, 0);
            buttons.highlight(buttons.get("sendmail_to"));
            composer.synchronizeInput();
            buttons.remove("sendmail_title");
            const auto replacement = buttons.add("sendmail_title", {0, 0, 1, 1});
            const auto before = encodeSessionRecord(*session.state(), *shared->content);
            composer.update(1);
            require(composer.takeError() && messages.visible() && !SDL_TextInputActive(window.get()) &&
                        !composer.animating() && !composer.takeCloseRequest() &&
                        encodeSessionRecord(*session.state(), *shared->content) == before,
                    "Registration loss retained editing or changed committed state");
            messages.close();
            composer.update(10000);
            require(!composer.takeError() && !messages.visible(), "Failed composer owner retried");
            composer.cancel();
            require(buttons.contains(replacement) && buttons.contains(foreign),
                    "Failed composer cancellation removed a replacement control");
            buttons.remove(replacement);
        }
        {
            MailComposer composer(*renderer, shared->data, *shared->content, "en", shared->assets->fonts,
                                  shared->assets->theme, buttons, messages, session, *shared->resources,
                                  session.state()->draft, 0, false, token);
            buttons.highlight(buttons.get("sendmail_to"));
            composer.synchronizeInput();
            require(SDL_TextInputActive(window.get()), "Composer did not acquire text input");
            buttons.remove("sendmail_title");
            const auto replacement = buttons.add("sendmail_title", {0, 0, 1, 1});
            token->store(true);
            composer.synchronizeInput();
            composer.cancel();
            require(!SDL_TextInputActive(window.get()) && buttons.contains(replacement) && buttons.contains(foreign),
                    "Canceled composer retained input or removed reused/foreign controls");
            buttons.remove(replacement);
        }
        require(buttons.drawing().size() == 1, "Composer teardown retained controls");
    }

    const auto reply = [&](Desktop &desktop) {
        desktop.start(0);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_message 0", 1001);
        click(desktop, "email_reply", 1100);
    };
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.draft = {"Before", "Before subject", "Before body", model.gateway.files.at(0)->data,
                       {{1, "Previous mission claim"}}};
        const auto original = encodeSessionRecord(model, *shared->content);
        const auto files = snapshot(root / "active");
        const auto sender = model.messages[0].sender;
        const auto subject = formatSessionText(*shared->content, "en", model.messages[0].subject);
        const auto body = "RE your email\n'" + subject + "'\n\n";
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        reply(desktop);
        require(desktop.buttons().get("sendmail_title") && !desktop.buttons().get("email_title") &&
                    text(desktop, "sendmail_to") == "Before" && text(desktop, "sendmail_body box") == "Before body" &&
                    encodeSessionRecord(model, *shared->content) == original,
                "Reply changed retained fields before its first update");
        desktop.update(1100);
        require(text(desktop, "sendmail_to").empty() && text(desktop, "sendmail_subject").empty() &&
                    text(desktop, "sendmail_body box").empty(),
                "Reply did not start at the zero prefix");
        desktop.update(1101);
        require(text(desktop, "sendmail_to") == sender && text(desktop, "sendmail_subject").empty(),
                "Recipient's 1 ms reveal or subject timing changed");
        desktop.update(1151);
        require(text(desktop, "sendmail_subject") == "R", "Subject lost native 50 ms/byte timing");
        desktop.update(1750);
        require(text(desktop, "sendmail_subject") == "RE your email" &&
                    text(desktop, "sendmail_body box").size() < body.size(),
                "Reply subject/body did not keep independent deadlines");
        focus(desktop, "sendmail_body box", 1751);
        type(desktop, " typed", 1752);
        require(text(desktop, "sendmail_body box").ends_with(" typed"), "Pending reveal blocked editing");
        model.speed = 0;
        desktop.update(1800);
        require(!text(desktop, "sendmail_body box").ends_with(" typed"), "Typing canceled the native pending reveal");
        desktop.storeState();
        const auto partial = model.draft.body;
        require(body.starts_with(partial) && partial.size() < body.size() && model.draft.claims.empty(),
                "Storage completed a pending reveal or kept mission claims in an unrelated email reply");
        desktop.update(2100);
        draw(desktop);
        require(text(desktop, "sendmail_body box") == body && model.draft.body == partial &&
                    model.messages.size() == 1 && model.draft.attachment.has_value(),
                "Reply quoted the wrong text, eagerly stored it or lost attachment metadata");
        type(desktop, " kept", 2101);
        desktop.update(2200);
        require(text(desktop, "sendmail_body box") == body + " kept", "Finished reveal overwrote a later edit");
        click(desktop, "sendmail_close", 2201);
        const auto restored =
            decodeSessionRecord(encodeSessionRecord(model, *shared->content), model.profile, *shared->content);
        require(restored.draft.body == body + " kept" && restored.draft.to == sender &&
                    snapshot(root / "active") == files,
                "Reply close lost its visible draft or performed an unsolicited save");
    }
    for (bool clear : {false, true}) {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        reply(desktop);
        desktop.update(1400);
        const auto partial = text(desktop, "sendmail_body box");
        click(desktop, clear ? "sendmail_clear" : "hud_hardware", 1401);
        desktop.update(3000);
        if (clear)
            require(text(desktop, "sendmail_body box") == " " && session.state()->draft.body == " ",
                    "Clear left reply animations active");
        else {
            click(desktop, "hud_sendmail", 3001);
            require(text(desktop, "sendmail_body box") == partial && session.state()->draft.body == partial,
                    "Retired reply continued into the retained/reopened draft");
        }
    }
    for (const auto variant :
         {"bad-prefill-subject", "bad-prefill-body", "bad-prefill-limit"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        session.state()->draft = {"Kept", "subject", "body", {}, {{1, "Retained claim"}}};
        const auto record = encodeSessionRecord(*session.state(), *shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        reply(desktop);
        require(desktop.buttons().get("email_title") && !desktop.buttons().get("sendmail_title") &&
                    desktop.messages().visible() && desktop.takeError() &&
                    encodeSessionRecord(*session.state(), *shared->content) == record,
                std::string(variant) + ": failed composer/navigation prefill replaced the reader or changed the draft");
    }
    for (const auto variant : {"prefill-empty", "translation"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        if (variant == std::string_view("translation")) session.state()->messages[0].sender = "training@example";
        session.state()->draft = {"Kept", "subject", "body", {}};
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        reply(desktop);
        focus(desktop, "sendmail_body box", 1101);
        type(desktop, " typed", 1102);
        for (unsigned time = 1150; time <= 2300; time += 50) {
            desktop.update(time);
            draw(desktop);
            TextBuffer valid(shared->data, text(desktop, "sendmail_body box"));
        }
        if (variant == std::string_view("translation")) {
            require(text(desktop, "sendmail_to") == session.state()->messages[0].sender &&
                        text(desktop, "sendmail_to") !=
                            formatSessionText(*shared->content, "en", session.state()->messages[0].from) &&
                        text(desktop, "sendmail_subject") == "Réponse e\u0301" &&
                        text(desktop, "sendmail_body box") == "Suite\n'Épreuve e\u0301'\n\n",
                    "Translated reply changed raw routing identity or lost localized framing");
            require(ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256(),
                    "Reply translations changed gameplay identity");
        } else
            require(text(desktop, "sendmail_to") == session.state()->messages[0].sender &&
                        text(desktop, "sendmail_body box") == "body typed",
                    "Empty prefill overwrote accepted fields or edits");
    }
    {
        auto shared = load("prefill-long");
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        reply(desktop);
        desktop.update(7450);
        require(text(desktop, "sendmail_subject") == std::string(127, 'x'),
                "Subject duration used the unbounded target rather than the accepted field");
    }
    for (const auto name : {"feature", "target"}) {
        try {
            auto shared = load(std::string("retired-") + name);
            throw std::logic_error("Retired composer provider accepted");
        } catch (const std::runtime_error &why) {
            require(std::string_view(why.what()).find(std::string_view(name) == "feature" ? "desktop-compose-v1" : "desktop.compose") != std::string_view::npos,
                    "Unexpected retired composer provider rejection");
        }
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "\nRenderer: " << SDL_GetRendererName(renderer.get()) << "\nMail composer contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("mail-composer-contract ROOT ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string value = argv[i];
            return fs::path(std::u8string(value.begin(), value.end()));
        };
        run(path(1), path(2), path(3), path(4));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Composer: " << why.what() << '\n';
        return 1;
    }
}
