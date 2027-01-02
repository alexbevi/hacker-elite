// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/game_date_text.h"
#include "company_world_fixture.h"
#include "password_child_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <array>
#include <iostream>
namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool v, const char *why) {
    if (!v)
        throw std::runtime_error(why);
}
void check(bool v) {
    if (!v)
        throw std::runtime_error(SDL_GetError());
}
void checkArrestPair(const fs::path &root, const ContentSet &content, const WorldEvent &arrest,
                     const WorldEvent &warning, bool replacement, std::uint32_t start = 0) {
    require(isArrestEvent(arrest) && isArrestWarningEvent(warning) && arrest.legal && warning.legal,
            "Expected captured arrest and warning events");
    const auto path = root / "criminal_arrest_queue.lua";
    const auto script = Detail::readFile(path, maxScriptSourceBytes);
    const auto event = [&](auto args) -> const WorldEvent & { return std::get<bool>(args[0]) ? warning : arrest; };
    using enum ScriptKind;
    ScriptProgram check(std::string(script.begin(), script.end()), path.filename().string(), {
        {"name", {Boolean}, String, [&](auto args) { return event(args).legal->name; }},
        {"has_address", {Boolean}, Boolean, [&](auto args) { return event(args).legal->address.has_value(); }},
        {"deadline", {Boolean}, Integer, [&](auto args) { return std::int64_t(event(args).date); }},
        {"sequence", {Boolean}, Integer, [&](auto args) { return std::int64_t(event(args).sequence); }},
        {"wrapped_date", {Boolean}, Integer, [&](auto args) {
            return std::int64_t(event(args).legal->wrappedDate.value_or(0));
        }},
        {"same_reason", {}, Boolean, [&](auto) { return warning.legal->reason == arrest.legal->reason; }},
        {"reason_key", {}, String, [&](auto) { return arrest.legal->reason.key; }},
        {"reason_text", {}, String, [&](auto) { return formatSessionText(content, "en", arrest.legal->reason); }},
    });
    const std::array<ScriptValue, 2> args{replacement, std::int64_t(start)};
    check.invoke("run", args);
}
std::string utf8(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
struct Tour {
    SDL_Renderer &renderer;
    SDL_Window &window;
    Desktop &desktop;
    std::uint32_t now = 1000;
    std::shared_ptr<Button> button(std::string_view id) {
        auto b = desktop.buttons().get(id);
        if (!b)
            throw std::runtime_error("Missing control " + std::string(id) + ": " +
                                     desktop.takeError().value_or("no error"));
        return b;
    }
    void click(std::string_view id) {
        const auto b = button(id);
        float x, y;
        check(
            SDL_RenderCoordinatesToWindow(&renderer, float(b->bounds.x + 1), float(b->bounds.y + 1), &x, &y));
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.windowID = SDL_GetWindowID(&window);
        e.motion.x = x;
        e.motion.y = y;
        desktop.event(e, ++now);
        e = {};
        e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        e.button.windowID = SDL_GetWindowID(&window);
        e.button.button = SDL_BUTTON_LEFT;
        e.button.x = x;
        e.button.y = y;
        desktop.event(e, ++now);
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        desktop.event(e, ++now);
        (void)desktop.takeSoundCommands();
    }
    void text(const char *id, const char *value) {
        click(id);
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.windowID = SDL_GetWindowID(&window);
        e.key.key = SDLK_ESCAPE;
        desktop.event(e, ++now);
        e = {};
        e.type = SDL_EVENT_TEXT_INPUT;
        e.text.windowID = SDL_GetWindowID(&window);
        e.text.text = value;
        desktop.event(e, ++now);
    }
    void key(SDL_Keycode key) {
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.windowID = SDL_GetWindowID(&window);
        e.key.key = key;
        desktop.event(e, ++now);
    }
    void advance(std::uint32_t delta) {
        desktop.update(now += delta);
        desktop.draw();
        check(SDL_RenderPresent(&renderer));
        (void)desktop.takeSoundCommands();
    }
    void capture(const fs::path &p) {
        desktop.draw();
        auto image = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
            SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
        check(bool(image));
        check(SDL_SaveBMP(image.get(), utf8(p).c_str()));
    }
};
struct Parent final : HighSecurityPresentation {
    bool active() const noexcept override { return true; }
};
struct Cells final : CypherTargetPresentation {
    bool active() const noexcept override { return true; }
    unsigned unlocked() const noexcept override { return 0; }
};
void login(GameSession &game) {
    auto parent = std::make_shared<Parent>();
    const auto passwordPage = std::make_shared<Test::PasswordChildView>(&game);
    auto password = game.prepareAuthentication("admin", "admin", passwordPage);
    require(bool(password), "Fixture password failed");
    auto returned = game.prepareHighSecurityReturn(parent, std::move(*password));
    game.commitHighSecurity(returned);
    auto cells = std::make_shared<Cells>();
    auto target = game.openCypherTarget(cells);
    auto cypher = game.prepareCypherAuthentication(target);
    require(bool(cypher), "Fixture cypher failed");
    auto child = game.prepareHighSecurityReturn(parent, std::move(*cypher));
    game.commitHighSecurity(child);
    auto final = game.prepareHighSecurityFinish(parent);
    game.commitHighSecurity(final);
    require(game.remotePrincipal(), "Fixture full authority failed");
}
void controller(SDL_Renderer &renderer, const CatalogLoginData &shared, GameSession &game,
                const fs::path &root) {
    ButtonManager buttons;
    MessageBox messages(shared.data, buttons, shared.assets->fonts, *shared.content, "en", 1024,
                        768);
    const auto bank = [&]() -> RecordBank & { return game.state()->companyWorld->computers[1].records; };
    const auto history = [&](RecordId id) { return bank().find(id)->field("Convictions"); };
    const auto reset = [&] {
        constexpr auto operation = RemoteOperation::ReadRecords;
        RemoteBranch branch{"criminal.records", {}};
        auto route = RemoteView::lookup(*shared.content, operation, branch.name);
        return std::make_unique<RemoteView>(renderer, ViewSource(shared, *shared.content), buttons, messages,
            game, 9000, operation, std::move(route), nullptr, std::nullopt, std::move(branch));
    };
    auto page = reset();
    page->start();
    buttons.get("name 0 0")->caption = "AGENT";
    buttons.activate("OK 15 -1");
    require(buttons.get("criminal_name")->caption == " " && page->takeTaskRevealRequest(),
            "Search did not replace dialog with blank records");
    page->update(100);
    require(buttons.get("criminal_name")->caption == " ", "Scan ran at equality");
    page->update(101);
    require(buttons.get("criminal_name")->caption == "Ada", "First scan candidate differs");
    const auto beforeAda = *history(4);
    buttons.get("criminal_newconvictiontext")->caption = "Charge";
    buttons.activate("criminal_newconvictionadd");
    require(*history(4) == beforeAda && *history(5) == "Charge" &&
                buttons.get("criminal_name")->caption == "Agent" &&
                buttons.get("criminal_newconvictiontext")->caption.empty() && !messages.visible(),
            "Scan mutation used shown record instead of advanced cursor, or failed input publication");
    page->update(201);
    require(buttons.get("criminal_name")->caption == "Agent", "Scan ran before strict interval");
    page->update(202);
    require(!page->animating() && !page->takeError(), "Matching scan did not finish");
    buttons.get("criminal_newconvictiontext")->caption = "Keep";
    buttons.activate("criminal_clear");
    require(*history(5) == "None" && buttons.get("criminal_newconvictiontext")->caption == "Keep",
            "Clear changed the draft");
    auto &schedule = *game.state()->worldSchedule;
    std::erase_if(schedule.events, [](const WorldEvent &event) {
        return !isLoanInterestEvent(event);
    });
    schedule.missionDueEnabled = false;
    const auto deniedQueue = game.state()->worldSchedule;
    buttons.activate("criminal_arrest");
    require(messages.visible() && !page->takeError(), "Arrest refusal dialog did not open");
    require(game.state()->worldSchedule == deniedQueue, "Ineligible arrest changed the event queue");
    messages.close();
    page.reset();
    page = reset();
    page->start();
    buttons.get("name 0 0")->caption = "Missing";
    buttons.activate("OK 15 -1");
    // A fresh controller's clock is zero even when construction was much later.
    page->update(9000);
    require(buttons.get("criminal_name")->caption == "Ada",
            "New criminal controller retained a previous scan clock");
    page->update(9900);
    require(buttons.get("criminal_name")->caption == "Agent", "Long interval caught up multiple records");
    const auto oldHistory = buttons.get("criminal_history")->caption;
    page->update(10001);
    require(buttons.get("criminal_name")->caption == "Missing" &&
                buttons.get("criminal_history")->caption == oldHistory,
            "Missing history failed to retain prior caption");
    buttons.get("criminal_newconvictiontext")->caption = "Discard";
    buttons.activate("criminal_newconvictionadd");
    require(!history(6) && buttons.get("criminal_newconvictiontext")->caption.empty(),
            "Add created missing history or retained input");
    buttons.get("criminal_newconvictiontext")->caption = "Retain";
    buttons.activate("criminal_clear");
    require(history(6) && *history(6) == "None" &&
                buttons.get("criminal_newconvictiontext")->caption == "Retain",
            "Clear did not create missing history");
    page.reset();
    page = reset();
    page->start();
    buttons.get("name 0 0")->caption = "No such person";
    buttons.activate("OK 15 -1");
    page->update(101);
    page->update(202);
    page->update(303);
    const auto exhausted = bank();
    buttons.get("criminal_newconvictiontext")->caption = "Unselected";
    buttons.activate("criminal_newconvictionadd");
    require(bank() == exhausted && buttons.get("criminal_newconvictiontext")->caption == "Unselected",
            "Exhausted cursor edited the final displayed record");
    buttons.activate("criminal_arrest");
    require(!messages.visible() && game.state()->worldSchedule == deniedQueue,
            "Exhausted cursor scheduled an arrest");
    page.reset();
    page = reset();
    page->start();
    buttons.get("name 0 0")->caption = "Agent";
    buttons.activate("OK 15 -1");
    page->update(101);
    {
        const std::array hidden{buttons.get("criminal_photo")};
        ButtonManager::Replacement remove(buttons, hidden);
        page->update(202);
        require(buttons.get("criminal_name")->caption == "Ada", "Hidden photo registration advanced scan");
    }
    page->update(202);
    require(buttons.get("criminal_name")->caption == "Agent", "Restored scan did not resume");
    const auto oldAdd = buttons.get("criminal_newconvictionadd");
    // Resource failure must occur before either the bank or draft is published.
    buttons.get("criminal_newconvictiontext")->caption = "Rollback";
    const auto before = bank();
    fs::rename(root / "graphics/photos/image0.tif", root / "graphics/photos/missing.tif");
    buttons.activate("criminal_newconvictionadd");
    fs::rename(root / "graphics/photos/missing.tif", root / "graphics/photos/image0.tif");
    require(page->takeError().has_value() && bank() == before &&
                buttons.get("criminal_newconvictiontext")->caption == "Rollback",
            "Photo preflight failure published edit/input");
    bank().setField(5, "Convictions", "Newer");
    buttons.activate("criminal_newconvictionadd");
    require(page->takeError().has_value() && *history(5) == "Newer",
            "Stale criminal form overwrote newer bank");
    page.reset();
    const auto retired = bank();
    {
        ButtonManager::Replacement restore(buttons, {});
        const std::array old{oldAdd};
        restore.attach(old);
        buttons.activate(oldAdd->id());
    }
    require(bank() == retired && !buttons.get("criminal_name"),
            "Retired criminal callback changed state or retained controls");
    const std::string longName = std::string(150, 'A') + "é";
    std::string longHistory;
    for (unsigned i = 0; i < 40; ++i)
        longHistory += "Charge é continues on this line\n";
    bank().setField(4, "Name", longName);
    bank().setField(4, "Convictions", longHistory);
    page = reset();
    page->start();
    buttons.get("name 0 0")->caption = "No match";
    buttons.activate("OK 15 -1");
    game.state()->speed = 0;
    page->update(101);
    require(buttons.get("criminal_name")->caption == longName &&
                buttons.get("criminal_history")->caption == longHistory && !page->takeError(),
            "Paused scan rejected long name/history or unknown person");
    check(SDL_SetRenderDrawColor(&renderer, 0, 0, 0, 255));
    check(SDL_RenderClear(&renderer));
    const SDL_Rect clip{5, 6, 700, 600};
    check(SDL_SetRenderClipRect(&renderer, &clip));
    page->draw();
    SDL_Rect after{};
    check(SDL_GetRenderClipRect(&renderer, &after));
    require(after.x == 5 && after.y == 6 && after.w == 700 && after.h == 600,
            "Criminal drawing leaked the clip");
    const auto image = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
        SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
    check(bool(image));
    std::uint8_t r, g, b, a;
    check(SDL_ReadSurfacePixel(image.get(), 389, 250, &r, &g, &b, &a));
    require(r || g || b, "History lost its permanent border");
    check(SDL_ReadSurfacePixel(image.get(), 400, 250, &r, &g, &b, &a));
    require(!r && !g && !b, "History escaped its horizontal clip");
    check(SDL_ReadSurfacePixel(image.get(), 383, 170, &r, &g, &b, &a));
    require(!r && !g && !b, "Long name escaped its single-line clip");
    check(SDL_SaveBMP(image.get(), utf8(root / "clipped-records.bmp").c_str()));
    check(SDL_SetRenderClipRect(&renderer, nullptr));
    game.state()->speed = 1;
    const auto searchForAgent = [&] {
        page.reset();
        page = reset();
        page->start();
        buttons.get("name 0 0")->caption = "Agent";
        buttons.activate("OK 15 -1");
        page->update(101);
        page->update(202);
    };
    bank().setField(5, "Convictions", "First\nSecond\nPAROLE");
    searchForAgent();
    buttons.activate("criminal_arrest");
    require(messages.visible() && game.state()->worldSchedule == deniedQueue,
            "Uppercase PAROLE bypassed the case-sensitive gate");
    messages.close();
    bank().setField(5, "Convictions", "First\nSecond\nParole");
    searchForAgent();
    auto &state = *game.state();
    require(state.worldSchedule.has_value(), "Arrest fixture has no event schedule");
    const auto sequence = state.worldSchedule->nextSequence;
    const auto now = state.date;
    const auto records = bank();
    buttons.activate("criminal_arrest");
    require(messages.visible() && !page->takeError() && bank() == records &&
                state.worldSchedule->nextSequence == sequence + 2,
            "Authorised arrest changed records or failed to append both events");
    const auto &events = state.worldSchedule->events;
    const auto arrest = std::ranges::find(events, sequence, &WorldEvent::sequence);
    const auto warning = std::ranges::find(events, sequence + 1, &WorldEvent::sequence);
    require(arrest != events.end() && warning != events.end(), "Arrest did not queue both events");
    checkArrestPair(root, *shared.content, *arrest, *warning, false, now);
    game.save(*shared.sessions, *shared.content);
    const auto restored = shared.sessions->load(state.profile, *shared.content);
    require(restored && restored->state.worldSchedule == state.worldSchedule,
            "Criminal arrest event pair did not survive reopening");
    GameSession continued;
    auto reopening = prepareSession(*shared.sessions, *shared.content, state.profile,
        [](ScriptCancellation) -> SessionState { throw std::runtime_error("Arrest checkpoint regenerated"); },
        {}, nullptr, shared.resources->reader());
    continued.publish(reopening, *shared.content);
    auto &loaded = *continued.state();
    const auto hasEvent = [&](std::uint64_t value) {
        return std::ranges::find(loaded.worldSchedule->events, value, &WorldEvent::sequence) !=
            loaded.worldSchedule->events.end();
    };
    const auto sweep = [&](std::uint32_t date) {
        loaded.date = date;
        auto update = continued.updateWorld();
        if (update) continued.commitSecurity(*update);
    };
    require(loaded.news.has_value() && loaded.actorFacts(PlayerActor{}).has_value(),
            "Restored arrest fixture lost status or news");
    const auto beforeWarning = loaded.actorFacts(PlayerActor{})->status;
    const auto newsCount = loaded.news->size();
    sweep(warning->date + 1);
    require(!hasEvent(sequence + 1) && hasEvent(sequence) &&
                loaded.actorFacts(PlayerActor{})->status == beforeWarning && loaded.news->size() == newsCount,
            "Saved arrest warning did not retire silently");
    sweep(arrest->date + 1);
    require(!hasEvent(sequence) && loaded.actorFacts(PlayerActor{})->status == 1 &&
                loaded.news->size() == newsCount + 1 && loaded.news->front().type == 2,
            "Saved arrest did not publish Player status and arrest news");
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font, bool restart,
         const fs::path &retail) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    const auto window = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>(
        SDL_CreateWindow("Criminal records", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    const auto renderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    for (const std::string &name :
         restart ? std::vector<std::string>{"default", "custom"}
                 : std::vector<std::string>{"default", "custom", "readonly", "bad-result", "controller", "legacy-controller"}) {
        std::cout << "Checking criminal page " << name << (restart ? " restore" : "") << std::endl;
        const bool custom = name == "custom";
        const bool legacy = name == "legacy-controller";
        const bool controllerCase = legacy || name == "controller";
        const auto home = root / (name + "-profiles");
        fs::create_directories(home);
        std::vector<std::string> args{"test",
                                      "--login",
                                      retail.empty() ? "macos" : "windows-linux",
                                      utf8(retail.empty() ? root : retail),
                                      utf8(data),
                                      utf8(base),
                                      "--profiles",
                                      utf8(home),
                                      "--fallback",
                                      utf8(font)};
        if (custom || name == "bad-result" || legacy)
            args.insert(args.end(), {"--pack", utf8(root / name)});
        if (name == "default" && !restart)
            args.insert(args.end(), {"--dev-pack", utf8(base), "--pack", utf8(root / "criminal-layout")});
        std::vector<char *> argv;
        for (auto &a : args)
            argv.push_back(a.data());
        auto shared = loadCatalogLogin(int(argv.size()), argv.data(), 1);
        OnboardingProfile profile;
        if (restart)
            require(shared->onboarding->load("Agent", profile).succeeded(),
                    "Cannot restore criminal page profile");
        else {
            profile = {{"Agent", "criminal-page-private-key"},
                       {3, true},
                       OnboardingProfile::Stage::GatewaySelected,
                       captureOnboardingIdentity(*shared->content)};
            require(shared->onboarding->create(profile).succeeded() &&
                        shared->onboarding->complete(profile).succeeded(),
                    "Cannot create criminal page profile");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
        }
        GameSession game;
        auto opening = prepareSession(
            *shared->sessions, *shared->content, profile,
            [&](ScriptCancellation token) {
                require(!restart, "Restore regenerated world");
                auto s = createSession(*shared->content, profile,
                                       {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                       SessionRandom(12345), token);
                Test::addCompanyWorld(s);
                if (controllerCase) {
                    s.population = SessionPopulation{1, {}, {}};
                    for (auto &company : s.companyWorld->companies) company.administrator = "";
                }
                auto &c = s.companyWorld->computers[1];
                c.name = "Global Criminal Database";
                c.records = Test::accountRecords(
                    {{"admin", "admin", 1}, {"readwrite", "rw", 2}, {"readonly", "ro", 4}});
                c.records.append({{"Name", "Ada"}, {"Convictions", "First\nSecond"}});
                c.records.append({{"Name", "Agent"}, {"Convictions", "None"}, {"Extra", "Preserve"}});
                c.records.append({{"Name", "Missing"}});
                c.highSecurity = std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password, 10},
                                                                       {SecurityChallengeKind::Cypher, 10}};
                c.cypherDifficulty = 1;
                c.loginDifficulty = 180;
                c.security = {0, 15, 3, {{1, 1, name == "default", false}}};
                s.criminal = SessionCriminalDatabase{Test::companyInternal};
                s.links.push_back(Test::companyInternal);
                s.gateway.files.insert({"Proxy_Disable", 2, 2, 0, 0, 5, 3});
                return s;
            },
            {}, nullptr, shared->resources->reader());
        game.publish(opening, *shared->content);
        game.state()->bootComplete = true;
        game.state()->speed = 1;
        auto &bank = game.state()->companyWorld->computers[1].records;
        if (controllerCase) {
            auto connection =
                game.prepareConnection({"127.0.0.1", Test::companyInternal}, true, *shared->content);
            game.commitConnection(connection);
            login(game);
            controller(*renderer, *shared, game, root);
            continue;
        }
        if (restart)
            require(!game.remoteIdentity() && !game.state()->connected &&
                        !game.tasks()->first("Proxy_Disable"),
                    "Restore recreated access or tasks");
        if (restart && custom) {
            const auto &events = game.state()->worldSchedule->events;
            const auto arrest = std::ranges::find_if(events, isArrestEvent);
            const auto warning = std::ranges::find_if(events, isArrestWarningEvent);
            require(arrest != events.end() && warning != events.end(), "Restore lost the pack arrest or warning");
            checkArrestPair(root, *shared->content, *arrest, *warning, true);
        }
        auto desktop =
            std::make_unique<Desktop>(*renderer, *shared, game, *game.state(), 0, Desktop::Entry::Restored);
        desktop->start(0);
        Tour t{*renderer, *window, *desktop};
        t.click("okbutton 0 0 127.0.0.1");
        t.advance(1100);
        const auto link = std::ranges::find(game.state()->links, Test::companyInternal);
        t.click("linksscreen_link " + std::to_string(link - game.state()->links.begin()));
        for (unsigned i = 0; i < 18 && desktop->buttons().get("dialler.number"); ++i)
            t.advance(110);
        t.click(std::string("messagescreen_click 1 ") + Test::companyInternal);
        t.click("highsecurity_systemtitle 0");
        t.text("useridscreen_name", name == "readonly" || custom ? "readonly" : "admin");
        t.text("useridscreen_code", name == "readonly" || custom ? "ro" : "admin");
        t.click("useridscreen_proceed");
        t.click("highsecurity_systemtitle 1");
        require(desktop->currentCypher(), "Missing cypher controller");
        desktop->currentCypher()->lockCypher(420);
        t.click("cypherscreen_proceed");
        t.click("highsecurity_proceed");
        t.advance(1200);
        const auto menu = std::string("menuscreentext 0 7 ") + Test::companyInternal;
        t.click(menu);
        require(t.button("name 0 0")->caption == "Enter name here" && t.button("OK 15 -1")->bounds.x == 150,
                "Criminal search controls differ");
        t.click("Cancel 4 -1");
        require(bool(desktop->buttons().get(menu)), "Cancel did not return to criminal menu");
        t.advance(1200);
        t.click(menu);
        t.text("name 0 0", "AGENT");
        t.key(SDLK_RETURN);
        t.advance(101);
        t.advance(101);
        require(t.button("criminal_name")->caption == "Agent" && t.button("criminal_photo")->bounds.w == 128,
                "Criminal search did not present selected record");
        require(t.button("criminal_historytitle")->caption == (custom ? "History é" : "Criminal History"),
                "Selected history caption differs");
        if (name == "readonly") {
            require(!desktop->buttons().get("criminal_newconvictiontext") &&
                        !desktop->buttons().get("criminal_clear") &&
                        !desktop->buttons().get("criminal_arrest"),
                    "Read-only view registered edit controls");
            continue;
        }
        if (restart) {
            require(t.button("criminal_history")->caption == (custom ? "Lua é:Charge é" : "Charge é"),
                    "Restored history differs");
            t.capture(root / (name + "-restore.bmp"));
            continue;
        }
        t.text("criminal_newconvictiontext", "Charge é");
        if (name == "default") {
            const auto state = *game.state();
            const auto layout = root / "criminal-layout";
            const auto reload = [&](const char *manifest) {
                fs::copy_file(layout / manifest, layout / "manifest.json", fs::copy_options::overwrite_existing);
                t.key(SDLK_F5);
            };
            const auto before = t.button("criminal_newconvictiontext");
            reload("replacement.json");
            const auto field = t.button("criminal_newconvictiontext");
            require(field != before && field->bounds.x == 600 && field->caption == "Charge é" &&
                        desktop->buttons().highlighted() == field &&
                        t.button("criminal_name")->caption == "Agent" && game.state()->sameWorld(state),
                    "Layout reload lost the selected record, draft, or editor focus");
            reload("invalid.json");
            require(desktop->messages().visible() && !desktop->buttons().get("criminal_partial") &&
                        t.button("criminal_newconvictiontext") == field && field->caption == "Charge é" &&
                        game.state()->sameWorld(state),
                    "Rejected layout published controls or changed world state");
            desktop->messages().close();
            reload("original.json");
            require(t.button("criminal_newconvictiontext")->bounds.x == 180 &&
                        t.button("criminal_newconvictiontext")->caption == "Charge é" &&
                        game.state()->sameWorld(state),
                    "Restoring the original layout lost the draft or changed world state");
        }
        const auto before = bank;
        t.key(SDLK_RETURN);
        require(bank == before && t.button("criminal_newconvictiontext")->caption == "Charge é",
                "Return submitted Add");
        t.click("criminal_newconvictionadd");
        if (name == "bad-result") {
            require(bank == before && t.button("criminal_newconvictiontext")->caption == "Charge é" &&
                        desktop->messages().visible(),
                    "Unrenderable result leaked bank or input publication");
            continue;
        }
        if (name == "default") {
            require(desktop->messages().visible() && bank == before &&
                        t.button("criminal_newconvictiontext")->caption == "Charge é",
                    "Proxy denial changed bank/draft");
            desktop->messages().close();
            const auto schedule = game.state()->worldSchedule;
            t.click("criminal_arrest");
            require(desktop->messages().visible() && game.state()->worldSchedule == schedule,
                    "Active Proxy disclosed or published an arrest result");
            desktop->messages().close();
            const auto task = game.runInstalledSoftware("Proxy_Disable", 5, *shared->content, "en");
            require(bool(task), "Cannot launch actual Proxy work");
            // Native navigation reveals the newly launched window before task work.
            t.click("criminal_close");
            t.advance(1200);
            t.click(menu);
            t.text("name 0 0", "Agent");
            t.click("OK 15 -1");
            t.advance(101);
            t.advance(101);
            const auto suffix = " " + std::to_string(task->instance);
            t.click("proxydisable_title" + suffix);
            for (unsigned i = 0; i < 250 && game.securityDisable(*task) &&
                                 game.securityDisable(*task)->phase != SecurityDisablePhase::Success;
                 ++i)
                t.advance(110);
            require(game.securityDisable(*task) && game.securityDisable(*task)->phase == SecurityDisablePhase::Success,
                    "Actual Proxy work did not complete");
            game.tasks()->remove(*task);
            t.advance(1);
            t.text("criminal_newconvictiontext", "Charge é");
            t.click("criminal_newconvictionadd");
        }
        require(!desktop->messages().visible() && t.button("criminal_newconvictiontext")->caption.empty() &&
                    bank.find(5)->fields ==
                        RecordFields{{"Name", "Agent"},
                                     {"Convictions", custom ? "Lua é:Charge é" : "Charge é"},
                                     {"Extra", "Preserve"}},
                "Accepted edit differs or changed unrelated fields");
        if (custom) {
            const auto sequence = game.state()->worldSchedule->nextSequence;
            const auto date = game.state()->date;
            game.state()->date = GameDate::fromFields({2010, 1, 24, 1, 1, 1})->seconds();
            const auto beforeInvalid = *game.state();
            const auto control = t.button("criminal_arrest");
            t.click("criminal_arrest");
            require(game.state()->sameWorld(beforeInvalid), "A missing arrest date recipe changed the world");
            require(t.button("criminal_arrest") == control, "A missing arrest date recipe retired its record form");
            const auto notice = desktop->buttons().get("msgbox_title");
            require(!notice || notice->caption != "Arrest queued", "A missing date recipe leaked the approval dialog");
            game.state()->date = date;
            t.advance(0);
            require(desktop->takeError().value_or("").find("Editable record form action failed") != std::string::npos,
                    "The invalid date recipe did not reject the record action");
            desktop->messages().close();

            t.click("criminal_arrest");
            t.advance(3000);
            const auto &events = game.state()->worldSchedule->events;
            const auto warning = std::ranges::find(events, sequence, &WorldEvent::sequence);
            const auto event = std::ranges::find(events, sequence + 1, &WorldEvent::sequence);
            require(event != events.end() && warning != events.end(), "Pack arrest did not queue both events");
            checkArrestPair(root, *shared->content, *event, *warning, true, date);
            const auto expected = shared->content->catalogs().format(
                "en", "hacker-elite:calendar.short", gameDateArguments(GameDate(event->date).fields())).message.text;
            require(desktop->messages().visible() && desktop->messages().text().find(expected) != std::string_view::npos,
                    "Arrest confirmation did not show the selected deadline");
            desktop->messages().close();
        }
        t.capture(root / (name + "-records.bmp"));
        game.save(*shared->sessions, *shared->content);
        t.click("criminal_close");
        require(bool(desktop->buttons().get(menu)), "Done did not return to criminal menu");
    }
}
} // namespace
int main(int argc, char **argv) {
    try {
        require(argc == 6 || argc == 7, "Expected root/data/base/font/mode and optional retail assets");
        run(argv[1], argv[2], argv[3], argv[4], std::string_view(argv[5]) == "restart",
            argc == 7 ? fs::path(argv[6]) : fs::path{});
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
