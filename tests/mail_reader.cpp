// SPDX-License-Identifier: GPL-3.0-or-later
#include "inspection_scenario.h"
#include "game/incoming_mail.h"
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
void run(const fs::path &root, const fs::path &icu, const fs::path &base, const fs::path &font,
         const fs::path &home, std::string_view phase, bool save) {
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
                                      utf8(icu),    utf8(base), "--profiles", utf8(home),
                                      "--fallback", utf8(font)};
        if (variant == "reload")
            args.insert(args.end(), {"--pack", utf8(root / "alternate-mail"), "--dev-pack", utf8(base)});
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (!variant.empty() && variant != "reload")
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
    const Test::InspectionScenario scenario(*renderer, *window, root, "mail_reader.lua");
    const auto inspect = [&](const std::string &name, const CatalogLoginData &shared, GameSession &session) {
        using enum ScriptKind;
        using Test::Scenario::number;
        auto &model = *session.state();
        auto &inbox = model.messages;
        const auto record = encodeSessionRecord(model, *shared.content);
        const auto draft = model.draft;
        const auto files = snapshot(home);
        const auto text = [&](const SessionText &value) { return formatSessionText(*shared.content, "en", value); };
        Desktop desktop(*renderer, shared, session, model, 0, Desktop::Entry::Restored);
        desktop.start(0);
        Test::Scenario::Snapshots<std::vector<std::uint8_t>> regions;
        scenario(name, desktop, shared, 0, {
            {"step_game_date", {Integer}, Nil, [&](auto a) -> ScriptValue {
                model.date += number(a[0]);
                model.worldNextUpdate = model.date - 1;
                return {};
            }},
            {"set_speed", {Integer}, Nil, [&](auto a) -> ScriptValue {
                model.speed = number(a[0]);
                return {};
            }},
            {"identity", {Integer}, Integer, [&](auto a) { return std::int64_t(inbox.at(number(a[0]) - 1).id); }},
            {"replace", {}, Nil, [&](auto) -> ScriptValue {
                inbox.at(0).id = model.mail->nextMessageId++;
                return {};
            }},
            {"erase", {Integer}, Boolean, [&](auto a) {
                try {
                    auto deletion = prepareSessionCommand(session,
                        DeleteInboxMessage{session.revision(), 0, static_cast<std::uint32_t>(number(a[0]))});
                    deletion.commit(session);
                    return true;
                } catch (const std::logic_error &) {
                    return false;
                }
            }},
            {"count", {}, Integer, [&](auto) { return std::int64_t(inbox.size()); }},
            {"restored_count", {}, Integer, [&](auto) {
                auto encoded = encodeSessionRecord(model, *shared.content);
                return std::int64_t(decodeSessionRecord(encoded, model.profile, *shared.content).messages.size());
            }},
            {"sender", {}, String, [&](auto) { return inbox.at(0).sender; }},
            {"display_from", {}, String, [&](auto) { return text(inbox.at(0).from); }},
            {"subject", {}, String, [&](auto) { return text(inbox.at(0).subject); }},
            {"link_name", {Integer}, String, [&](auto a) {
                return text(model.findHost(inbox.at(0).links.at(number(a[0]) - 1))->name);
            }},
            {"unchanged", {}, Boolean, [&](auto) { return encodeSessionRecord(model, *shared.content) == record; }},
            {"draft_unchanged", {}, Boolean, [&](auto) { return model.draft == draft; }},
            {"valid_caption", {String}, String, [&](auto a) {
                const auto button = desktop.buttons().get(Test::Scenario::text(a[0]));
                require(bool(button), "Missing caption");
                TextBuffer valid(shared.data, button->caption);
                return button->caption;
            }},
            {"frame_region", {Integer, Integer, Integer, Integer}, Integer, [&](auto a) {
                desktop.draw();
                const SDL_Rect area{int(number(a[0])), int(number(a[1])), int(number(a[2])), int(number(a[3]))};
                std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
                    SDL_RenderReadPixels(renderer.get(), &area), SDL_DestroySurface);
                check(bool(surface));
                const auto *first = static_cast<const std::uint8_t *>(surface->pixels);
                return regions.capture({first, first + surface->pitch * surface->h});
            }},
        });
        require(snapshot(home) == files, "Reader wrote to profile storage");
        if (auto error = desktop.takeError()) throw std::runtime_error(*error);
    };
    if (!phase.empty()) {
        const auto shared = load("event-action");
        auto &storage = *shared->sessions;
        const auto &content = *shared->content;
        GameSession session;
        if (phase == "seed") {
            prepare(*shared, session);
        } else {
            OnboardingProfile profile;
            require(shared->onboarding->load("Mail1", profile).succeeded(), "Cannot load the editable checkpoint");
            const auto files = snapshot(home);
            auto opening = prepareSession(storage, content, profile, {});
            session.publish(opening, content);
            require(snapshot(home) == files, "Opening the checkpoint wrote profile storage");
            inspect(std::string(phase), *shared, session);
        }
        if (save) session.save(storage, content);
        std::cout << content.sha256() << '\n';
        return;
    }
    {
        const auto shared = load("event-notice");
        auto &storage = *shared->sessions;
        const auto &content = *shared->content;
        GameSession created;
        prepare(*shared, created);
        const auto profile = created.state()->profile;
        const auto &events = created.state()->worldSchedule->events;
        const auto pending = std::ranges::find_if(events, [](const auto &event) {
            return event.pack && event.pack->owner == "notice-fixture";
        });
        require(pending != events.end(), "The pack did not seed its notice");
        const auto deadline = pending->date;
        created.save(storage, content);
        created.reset();
        const auto saved = snapshot(root / "active");
        for (const auto variant : {"event-notice-error", "event-notice-foreign",
                                   "event-notice-dangling", "event-notice-duplicate"}) {
            const auto badContent = ContentSet::load({base, root / ("mail-" + std::string(variant))}, &shared->data);
            auto opening = prepareSession(storage, badContent, profile, {});
            GameSession attempt;
            attempt.publish(opening, badContent);
            attempt.state()->date = deadline + 1;
            attempt.state()->worldNextUpdate = deadline;
            const auto before = encodeSessionRecord(*attempt.state(), badContent);
            bool rejected = false;
            try {
                (void)attempt.prepareWorldUpdate();
            } catch (const std::exception &) {
                rejected = true;
            }
            require(rejected && encodeSessionRecord(*attempt.state(), badContent) == before &&
                        snapshot(root / "active") == saved, "Rejected notice changed the inbox, queue or save");
        }

        auto opening = prepareSession(storage, content, profile, {});
        GameSession restored;
        restored.publish(opening, content);
        restored.state()->date = deadline;
        restored.state()->worldNextUpdate = deadline - 1;
        inspect("dispatch_pack_notice", *shared, restored);
        require(std::ranges::none_of(restored.state()->worldSchedule->events, [](const auto &event) {
            return event.pack && event.pack->owner == "notice-fixture";
        }), "Delivered one-shot notice stayed queued");
        restored.save(storage, content);
        restored.reset();
        auto delivered = prepareSession(storage, content, profile, {});
        restored.publish(delivered, content);
        inspect("restore_pack_notice", *shared, restored);
    }
    {
        const auto shared = load("event-action");
        auto &storage = *shared->sessions;
        const auto &content = *shared->content;
        const auto unregistered = ContentSet::load({base, root / "unregistered-action"}, &shared->data);
        require(!unregistered.desktopForm("notice-fixture:survey") && content.desktopForm("notice-fixture:survey") &&
                    unregistered.sha256() == content.sha256(), "Desktop form registration changed gameplay identity");
        GameSession session;
        prepare(*shared, session);
        const auto profile = session.state()->profile;
        const auto before = *session.state()->worldSchedule;
        auto stale = prepareSessionCommand(session, RunPackAction{"notice-fixture", "request", content});
        require(session.state()->worldSchedule == before, "Preparing a pack action changed the live queue");

        inspect("request_pack_notice", *shared, session);
        const auto event = std::ranges::find_if(session.state()->worldSchedule->events, [](const auto &entry) {
            return entry.pack && entry.pack->owner == "notice-fixture" && entry.pack->name == "notice";
        });
        require(event != session.state()->worldSchedule->events.end() &&
                    event->date == session.state()->date + 60 && event->sequence == before.nextSequence,
                "The Lua control did not queue its own event");
        const auto queued = *session.state()->worldSchedule;
        bool rejected = false;
        try {
            stale.commit(session);
        } catch (const std::logic_error &) {
            rejected = true;
        }
        require(rejected && session.state()->worldSchedule == queued, "A stale pack action replaced the live queue");
        session.save(storage, content);
        session.reset();
        auto opening = prepareSession(storage, content, profile, {});
        session.publish(opening, content);
        require(session.state()->worldSchedule == queued, "Restore changed the queued action event");
        inspect("dispatch_requested_notice", *shared, session);
    }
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
        inspect("reader", *shared, session);
    }
    {
        auto shared = load();
        GameSession session;
        const auto previousRevision = session.revision();
        const auto rejectsDeletion = [&](DeleteInboxMessage request) {
            try {
                auto deletion = prepareSessionCommand(session, request);
                deletion.commit(session);
                return false;
            } catch (const std::logic_error &) {
                return true;
            }
        };
        require(rejectsDeletion({previousRevision, 0, 0}), "Missing session accepted mail deletion");
        prepare(*shared, session);
        auto &model = *session.state();
        const auto original = model.messages.front();
        require(rejectsDeletion({previousRevision, 0, original.id}) &&
                    model.messages.size() == 1 && model.messages.front() == original,
                "Stale revision deleted the current inbox message");
        auto deletion = prepareSessionCommand(session, DeleteInboxMessage{session.revision(), 0, original.id});
        require(deletion.state().messages.empty() && model.messages.size() == 1, "Deletion leaked before commit");
        model.messages.front().date++;
        bool rejected = false;
        try {
            deletion.commit(session);
        } catch (const std::logic_error &) {
            rejected = true;
        }
        require(rejected && model.messages.size() == 1 && model.messages.front().date == original.date + 1,
                "Prepared deletion replaced an intervening inbox edit");
        auto next = model.messages[0];
        next.id = model.mail->nextMessageId++;
        model.messages.push_back(next);
        inspect("stale", *shared, session);
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        auto &codes = session.state()->messages.front().codes;
        codes.clear();
        for (int i = 0; i < 256; ++i)
            codes.push_back({"127.0.0.1", "sample-" + std::to_string(i)});
        inspect("many_codes", *shared, session);
    }
    for (bool invalid : {false, true}) {
        auto shared = load("delete-handoff");
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        auto second = model.messages.front();
        second.id = model.mail->nextMessageId++;
        second.subject = authoredMailText("Remaining message");
        second.body = authoredMailText(invalid ? "\xf4\x8f\xbf\xbf" : "The second message stays in the inbox.");
        model.messages.push_back(std::move(second));
        inspect(invalid ? "failed_delete_handoff" : "delete_handoff", *shared, session);
    }
    for (const auto &[variant, name] : std::array{
            std::pair{"long-body", "scroll"}, std::pair{"", "modal"}, std::pair{"", "stale_reply"},
            std::pair{"alternate", "replacement"}, std::pair{"reject-deletion", "failed_delete"}}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        inspect(name, *shared, session);
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        session.state()->messages[0].sender.clear();
        session.state()->draft = {"Kept", "subject", "body", {}, {{1, "Retained claim"}}};
        inspect("unavailable", *shared, session);
    }
    for (const auto variant : {"bad-title", "bad-tooltip", "bad-scroll-tip", "bad-header", "bad-date",
                                "bad-subject", "bad-body", "bad-body-limit"}) {
        auto shared = load(variant);
        GameSession session;
        prepare(*shared, session);
        inspect("failure", *shared, session);
    }
    {
        auto shared = load("reload");
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        auto second = model.messages.front();
        second.id = model.mail->nextMessageId++;
        second.subject = second.from;
        model.messages.push_back(std::move(second));
        inspect("reload", *shared, session);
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
        inspect("translation", *shared, session);
        std::ofstream restored(catalog, std::ios::binary);
        restored.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        const auto foreign = buttons.add("foreign", {0, 0, 1, 1});
        auto token = std::make_shared<std::atomic_bool>(false);
        const auto entry = NotificationIdentity{NotificationKind::Message, 0, session.state()->messages[0].id};
        {
            LocalFormPane reader(*renderer, *shared, *shared->content, buttons, messages,
                LocalFormPane::Notification{session, entry}, [&] { return session.state() != nullptr; }, 0, "pane.mail");
            const auto before = encodeSessionRecord(*session.state(), *shared->content);
            buttons.remove("email_delete");
            const auto replacement = buttons.add("email_delete", {0, 0, 1, 1});
            reader.update(50);
            require(reader.takeError() && messages.visible() && !reader.animating() &&
                        !reader.takeCommand() &&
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
            LocalFormPane reader(*renderer, *shared, *shared->content, buttons, messages,
                LocalFormPane::Notification{session, entry}, [&] { return !token->load(); }, 0, "pane.mail");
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
        inspect("failed_reply", *shared, session);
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
        if (argc != 5 && argc != 7 && (argc != 8 || std::string_view(argv[7]) != "--save"))
            throw std::runtime_error("mail-reader-contract ROOT ICU BASE FONT [HOME SCENARIO [--save]]");
        const auto path = [&](int i) {
            const std::string value = argv[i];
            return fs::path(std::u8string(value.begin(), value.end()));
        };
        run(path(1), path(2), path(3), path(4), argc == 5 ? path(1) / "active" : path(5),
            argc == 5 ? std::string_view{} : std::string_view(argv[6]), argc == 8);
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Mail: " << why.what() << '\n';
        return 1;
    }
}
