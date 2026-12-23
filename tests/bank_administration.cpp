// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "file_bank_fixture.h"
#include "financial_world_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "debug/log.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <atomic>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr auto phone = "10.20.30.42";
std::string stage;
void require(bool ok, const std::string &why) {
    if (!ok)
        throw std::runtime_error(stage + ": " + why);
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
std::string path(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
template <class F> void rejects(F f) {
    try {
        f();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error(stage + ": missing rejection");
}
struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    GameSession session;
    std::uint32_t now = 0;
    bool custom;
    Fixture(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font, std::string name,
            bool restore = false)
        : custom(name == "custom") {
        stage = name;
        const auto home = root / (name + "-profiles");
        fs::create_directory(home);
        std::vector<std::string> args{"test",     "--login",    "macos",    path(root),   path(data),
                                      path(base), "--profiles", path(home), "--fallback", path(font)};
        if (name != "default" && name != "guards" && name != "empty-records")
            args.insert(args.end(), {"--pack", path(root / name)});
        if (custom) args.insert(args.end(), {"--pack", path(root / "waveform"), "--dev-pack", path(base)});
        std::vector<char *> argv;
        for (auto &a : args)
            argv.push_back(a.data());
        shared = loadCatalogLogin(argv.size(), argv.data(), 1);
        Debug::configure({3,std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Tracing)});
        OnboardingProfile profile{{"Agent", "bank-private-marker"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        if (restore)
            require(shared->onboarding->load("Agent", profile).succeeded(), "Cannot restore bank profile");
        else {
            require(shared->onboarding->create(profile).succeeded() &&
                        shared->onboarding->complete(profile).succeeded(),
                    "Cannot create bank profile");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
        }
        const auto makeNew = [&](ScriptCancellation cancellation) {
            auto s =
                createSession(*shared->content, profile, {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                              SessionRandom(42), cancellation);
            Test::addFinancialWorld(s);
            auto &bank = s.companyWorld->computers[1];
            bank.security.systems.clear();
            if (name == "proxy-records" || name == "allow-proxy") bank.security.systems = {{1,1,true,false}};
            bank.records.append({{"Name","Detached record"},{"Memo","First line\nSecond line"}});
            bank.passwordChallenge = SessionPasswordChallenge{"bank-private-secret", 300};
            bank.cypherDifficulty = 300;
            if (name == "bad-final" || name == "denied" || name == "records-denied" ||
                name == "bad-records" || name == "record-log-error" || name == "commit-log-error" ||
                name == "proxy-records" || name == "allow-proxy" || name == "empty-records")
                bank.highSecurity = std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password, 1},
                                                                          {SecurityChallengeKind::Voice, 1},
                                                                          {SecurityChallengeKind::Cypher, 1}};
            if (name == "empty-records") {
                bank.records = {};
                s.financial->banks[0].accounts = FinancialBank(999);
                for (auto &person : s.financial->people) { person.accounts.clear(); person.currentAccount.reset(); }
            }
            s.highSecurityHacks = 0;
            s.companyWorld->companies[0].administrator = "Speaker";
            s.companyWorld->companies[0].managingDirector = "Speaker";
            auto &person = s.population->people[0];
            person.name = "Speaker";
            person.phone = phone;
            s.companyWorld->companies.push_back({"Speaker", {}, {}, 0, 0, 0, 0, false, "Unlisted", "Unlisted"});
            s.companyWorld->computers.push_back(
                {phone, "Speaker phone", "Speaker", {32, 0, 1, {}}, 0, true, true, {}});
            auto host = *s.findHost(Test::companyPublic);
            host.address = phone;
            host.location = {300, 100};
            s.hosts.push_back(std::move(host));
            s.links.push_back(Test::companyInternal);
            s.links.push_back(phone);
            s.gateway.memory = 128;
            Test::resizeBank(s.gateway.files, 128);
            for (const auto &file : std::array{
                     FileData{"Voice_Analyser", 2, 5, 0, 0, 2, 10}, FileData{"Password_Breaker", 2, 2, 0, 0, 1, 4},
                     FileData{"Decypher", 2, 2, 0, 0, 3, 4}, FileData{"Log_Deleter", 2, 1, 0, 0, 4, 3},
                     FileData{std::string(phone) + " ignored suffix", 1, 1, 0, 0, 1, 0}})
                require(s.gateway.files.insert(file).has_value(), "Cannot install bank fixture");
            return s;
        };
        if (name == "empty-records") {
            auto captured = makeNew({});
            shared->sessions->save(captured,*shared->content);
        }
        auto opening = prepareSession(*shared->sessions,*shared->content,profile,makeNew,
                                      {},nullptr,shared->resources->reader());
        session.publish(opening, *shared->content);
        session.state()->bootComplete = true;
        session.state()->speed = 1;
        require(session.state()->findComputer(Test::companyInternal)->highSecurity->size() == 3,
                "Missing bank parent setup");
    }
    auto record() const { return encodeSessionRecord(*session.state(), *shared->content); }
    void connect() {
        auto c = session.prepareConnection({"127.0.0.1", Test::companyInternal}, true, *shared->content);
        session.commitConnection(c);
    }
    unsigned accepted() const {
        unsigned count = 0;
        const auto &logs = *session.state()->findComputer(Test::companyInternal)->logs;
        for (const auto &entry : logs.entries())
            if (entry.visible && entry.visible->data[0] == "Password authentication accepted") {
                require(entry.original && *entry.original == *entry.visible && entry.visible->type == 1 &&
                            entry.visible->suspicious == 0,
                        "Password evidence is not an intact native pair");
                ++count;
            }
        return count;
    }
    std::int32_t level(SecurityChallengeKind kind) const {
        const auto &rows = *session.state()->findComputer(Test::companyInternal)->highSecurity;
        return std::ranges::find(rows, kind, &SessionSecurityChallenge::kind)->security;
    }
};
struct Tour {
    Fixture &f;
    SDL_Renderer &renderer;
    Desktop desktop;
    Tour(Fixture &fixture, SDL_Renderer &r)
        : f(fixture), renderer(r), desktop(r, *f.shared, f.session, *f.session.state(), 0, Desktop::Entry::Restored) {
        desktop.start(0);
        click("okbutton 0 0 127.0.0.1");
        frames(10);
    }
    void frame() {
        desktop.update(f.now += 110);
        if (auto e = desktop.takeError())
            throw std::runtime_error(stage + ": " + *e);
    }
    void frames(unsigned count) {
        while (count--)
            frame();
    }
    std::shared_ptr<Button> button(const std::string &id) {
        const auto b = desktop.buttons().get(id);
        require(bool(b), "Missing control " + id);
        return b;
    }
    void click(const std::string &id) {
        const auto b = button(id);
        float x, y;
        check(SDL_RenderCoordinatesToWindow(&renderer, b->bounds.x + 1.f, b->bounds.y + 1.f, &x, &y));
        for (const auto type : {SDL_EVENT_MOUSE_MOTION, SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_EVENT_MOUSE_BUTTON_UP}) {
            SDL_Event e{};
            e.type = type;
            if (type == SDL_EVENT_MOUSE_MOTION) {
                e.motion.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
                e.motion.x = x;
                e.motion.y = y;
            } else {
                e.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
                e.button.button = SDL_BUTTON_LEFT;
                e.button.x = x;
                e.button.y = y;
            }
            desktop.event(e, ++f.now);
        }
        frame();
        (void)desktop.takeSoundCommands();
    }
    void connect() {
        const auto &links = f.session.state()->links;
        const auto at = std::ranges::find(links, Test::companyInternal);
        click("linksscreen_link " + std::to_string(at - links.begin()));
        for (unsigned i = 0; i < 40 && desktop.buttons().get("dialler.number"); ++i)
            frame();
        frames(10);
        require(f.session.state()->connected &&
                    desktop.buttons().get("menuscreentext 3 6 " + std::string(Test::companyInternal)),
                "Bank public entry failed");
    }
    void text(const char *value) {
        SDL_Event e{};
        e.type = SDL_EVENT_TEXT_INPUT;
        e.text.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
        e.text.text = value;
        desktop.event(e, ++f.now);
    }
    void parent() {
        click("menuscreentext 3 6 " + std::string(Test::companyInternal));
        require(bool(desktop.buttons().get("highsecurity_proceed")), "Administration skipped the parent");
    }
    void row(SecurityChallengeKind kind) {
        const auto &rows = *f.session.state()->findComputer(Test::companyInternal)->highSecurity;
        const auto index = std::ranges::find(rows, kind, &SessionSecurityChallenge::kind) - rows.begin();
        click("highsecurity_systemtitle " + std::to_string(index));
    }
    TaskHandle launch(const std::string &title, int category) {
        click("hud_software");
        frames(6);
        click("hud_swmenu " + std::to_string(category));
        frames(6);
        std::string id;
        for (const auto &row : desktop.buttons().drawing())
            if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with(title))
                id = row.button->id();
        require(!id.empty(), "Missing installed " + title);
        click(id);
        const auto handle = f.session.tasks()->first(title);
        require(bool(handle), "Launcher rejected " + title);
        return handle;
    }
    void password() {
        row(SecurityChallengeKind::Password);
        const auto count = f.accepted();
        const auto task = launch("Password_Breaker", 4);
        click("passwordscreen_password");
        for (unsigned i = 0; i < 3000 && !desktop.buttons().get("highsecurity_proceed"); ++i)
            frame();
        require(desktop.buttons().get("highsecurity_proceed") && f.level(SecurityChallengeKind::Password) == 1 &&
                    f.accepted() == count + 1 && !f.session.remotePrincipal() && !f.session.passwordBreaker(task),
                "Raw password did not return its log and partial identity together");
    }
    void reloadVoice(const fs::path &pack, const char *manifest) {
        fs::copy_file(pack / manifest, pack / "manifest.json", fs::copy_options::overwrite_existing);
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
        event.key.key = SDLK_F5;
        desktop.event(event, ++f.now);
    }
    void replacePlayingVoice(const fs::path &pack, TaskHandle task) {
        const auto old = button("voicescreen_access");
        const auto before = f.record();
        const auto deadline = f.session.voiceAnalyser(task)->deadline;
        reloadVoice(pack, "broken.json");
        require(desktop.takeError().value_or("").find("absent.tif") != std::string::npos &&
                    desktop.messages().visible() && desktop.buttons().contains(old) &&
                    !desktop.buttons().get("trial") && !desktop.buttons().get("trial_match"),
                "Missing granted artwork replaced the working voice screen");
        desktop.buttons().activate("msgbox_close");
        reloadVoice(pack, "replacement.json");
        const auto wave = button("recording");
        const auto *playing = f.session.voiceAnalyser(task);
        require(!desktop.messages().visible() && !desktop.buttons().contains(old) &&
                    wave->bounds.x == 60 && wave->bounds.w == 240 && button("match")->caption == "Access denied" &&
                    playing && playing->phase == VoiceAnalyserPhase::Playing && playing->deadline == deadline &&
                    f.record() == before, "Reload changed playback, the saved world or the replacement layout");
        desktop.buttons().activate("match");
        frame();
        require(desktop.buttons().contains(wave) && !f.session.remotePrincipal() &&
                    f.level(SecurityChallengeKind::Voice) == 10, "Replacement skipped playback");
    }
    void voice(const fs::path &pack) {
        const auto task = launch("Voice_Analyser", 10);
        const auto suffix = " " + std::to_string(task.instance);
        click("hud_memory");
        frames(6);
        click("analyser_title" + suffix);
        const auto &bank = f.session.state()->gateway.files;
        int slot = -1;
        for (std::size_t i = 0; i < bank.entries().size(); ++i)
            if (bank.entries()[i] && bank.entries()[i]->data.title == std::string(phone) + " ignored suffix")
                slot = bank.memoryIndex(i);
        require(slot >= 0 && slot < 48, "Voice source fixture not visible");
        click("memory_block " + std::to_string(slot));
        for (unsigned i = 0; i < 500 && f.session.voiceAnalyser(task)->phase != VoiceAnalyserPhase::Ready; ++i)
            frame();
        require(f.session.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Ready,
                "UI file click did not load voice sample");
        click("memory_title");
        frames(12);
        row(SecurityChallengeKind::Voice);
        click("analyser_play" + suffix);
        if (f.custom) replacePlayingVoice(pack, task);
        const auto limit = SDL_GetTicks() + 10000;
        while (f.session.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Playing && SDL_GetTicks() < limit) {
            SDL_Delay(10);
            frame();
        }
        if (f.custom) {
            const auto match = button("match");
            require(match->caption == "Access granted", "Replacement did not receive the match");
            reloadVoice(pack, "original.json");
            require(!desktop.buttons().contains(match) && !desktop.takeError(), "Granted voice reload failed");
        }
        require(button("voicescreen_access")->caption == "Access granted" && !f.session.remotePrincipal(),
                "Playback did not reach the live bank child");
        click("voicescreen_access");
        require(f.level(SecurityChallengeKind::Voice) == (f.custom ? 7 : 1) && !f.session.remotePrincipal(),
                "Voice return bypassed parent scope");
    }
    void cypher() {
        row(SecurityChallengeKind::Cypher);
        const auto task = launch("Decypher", 4);
        click("cypherscreen_cypher");
        for (unsigned i = 0; i < 5000 && desktop.currentCypher() && desktop.currentCypher()->unlocked(); ++i)
            frame();
        require(desktop.currentCypher() && desktop.currentCypher()->unlocked() == 0,
                "Decypher did not bind the live bank grid");
        click("cypherscreen_proceed");
        require(f.level(SecurityChallengeKind::Cypher) == 1 && !f.session.remotePrincipal(),
                "Cypher supplied full bank access");
        (void)task;
    }
};
void capture(SDL_Renderer &r, Desktop &desktop, const fs::path &file) {
    check(SDL_SetRenderClipRect(&r, nullptr));
    check(SDL_SetRenderDrawColor(&r, 0, 0, 0, 255));
    check(SDL_RenderClear(&r));
    desktop.draw();
    auto surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(SDL_RenderReadPixels(&r, nullptr),
                                                                               SDL_DestroySurface);
    check(bool(surface));
    check(SDL_SaveBMP(surface.get(), path(file).c_str()));
}
void records(Tour &t, const fs::path &root, bool save) {
    auto &f = t.f;
    const auto &content = *f.shared->content;
    const auto snapshot = *f.session.state();
    const auto bank = snapshot.findComputer(Test::companyInternal)->records;
    const auto logCount = snapshot.findComputer(Test::companyInternal)->logs->entries().size();
    const auto principal = *f.session.remotePrincipal();
    const auto speed = f.session.state()->speed;
    f.session.state()->speed = 0;
    t.click("menuscreentext 0 17 " + std::string(Test::companyInternal));
    const auto logs = [&]() -> const auto & { return *f.session.state()->findComputer(Test::companyInternal)->logs; };
    const auto paired = [&](std::string_view description) {
        const auto &pair = logs().entries().back();
        require(pair.visible && pair.original && *pair.visible == *pair.original && pair.visible->type == 1 &&
                    pair.visible->suspicious == 0 && pair.visible->source == "127.0.0.1" &&
                    pair.visible->owner == "PLAYER" && pair.visible->data[0] == description &&
                    !pair.visible->data[1] && !pair.visible->data[2],
                "Record evidence lost its native paired fields or used record data");
    };
    require(t.button("recordscreen_subtitle")->caption == "Bank accounts" &&
                t.button("recordscreen_title 0")->caption == "Name" &&
                t.button("recordscreen_title 1")->caption == "Account Number" &&
                t.button("recordscreen_title 2")->caption == "Password" &&
                t.button("recordscreen_title 3")->caption == "Security" &&
                t.button("recordscreen_value 0")->caption == "Other owner" &&
                t.button("recordscreen_value 1")->caption == "3" && logs().entries().size() == logCount+1 &&
                f.session.state()->findComputer(Test::companyInternal)->records == bank,
            "Record entry changed storage, enumerated financial order or lost owner projection/default fields");
    paired("Accessed logs");
    t.click("recordscreen_scrollleft");
    require(t.button("recordscreen_value 1")->caption == "3", "Record Prev wrapped at ordinal zero");
    t.click("recordscreen_scrollright");
    require(t.button("recordscreen_value 0")->caption == "Speaker" &&
                t.button("recordscreen_value 1")->caption == "50" && logs().entries().size() == logCount+1,
            "Record Next did not use inherited bank order or wrote browse evidence");
    const auto visible = t.button("recordscreen_value 0");
    t.click(visible->id()); t.text("Must not edit");
    for (const auto key : {SDLK_RETURN,SDLK_ESCAPE}) {
        SDL_Event e{}; e.type=SDL_EVENT_KEY_DOWN; e.key.key=key;
        e.key.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&t.renderer));
        t.desktop.event(e,++f.now);
    }
    require(t.desktop.buttons().contains(visible) && visible->caption == "Speaker" &&
                f.session.state()->findComputer(Test::companyInternal)->records == bank,
            "Record values became editable or inherited an unsupported Enter/Escape action");
    capture(t.renderer,t.desktop,root/(f.custom?"bank-records-custom.bmp":"bank-records.bmp"));
    auto source = *f.session.remoteHostRecord(1);
    Debug::configure({});
    auto first = f.session.prepareHostRecordCommit(source,content);
    Debug::configure({3,std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Tracing)});
    auto traced = f.session.prepareHostRecordCommit(source,content);
    require(encodeSessionRecord(*first.state(),content) == encodeSessionRecord(*traced.state(),content),
            "Record diagnostics changed a prepared record/log world");
    auto cancelled = std::make_shared<std::atomic_bool>(false);
    auto pending = f.session.prepareHostRecordCommit(source,content,cancelled);
    cancelled->store(true);
    const auto before = f.record();
    rejects([&] { f.session.commitHostRecords(pending,content); });
    require(f.record() == before, "Cancelled record candidate published part of its world");
    t.click("recordscreen_commit");
    if (f.custom) {
        require(t.desktop.messages().visible() && f.session.state()->findComputer(Test::companyInternal)->records == bank &&
                    logs().entries().size() == logCount+1,
                "Selected bank Commit denial changed records or appended a success log");
        t.desktop.messages().close();
    } else {
        const auto *renamed = f.session.state()->findComputer(Test::companyInternal)->records.first("Name","Speaker");
        require(!t.desktop.messages().visible() &&
                    renamed && renamed->field("Account Number") && *renamed->field("Account Number") == "50",
                "Commit did not retain the projected owner as the login Name");
        paired("Changed Record #1");
        const auto accepted = f.record();
        rejects([&] { f.session.commitHostRecords(first,content); });
        require(f.record() == accepted, "A stale record candidate published records or logs");
        t.click("recordscreen_commit");
        paired("Changed Record #1");
    }
    t.click("recordscreen_scrollright");
    require(t.button("recordscreen_value 1")->caption == "6", "Record Next lost ordinal two");
    t.click("recordscreen_commit");
    if (f.custom) t.desktop.messages().close(); else paired("Changed Record #2");
    t.click("recordscreen_scrollright");
    require(t.button("recordscreen_value 0")->caption == "Detached record" &&
                t.button("recordscreen_title 1")->caption == "Memo" &&
                t.button("recordscreen_value 1")->caption == "First line\nSecond line" &&
                t.button("recordscreen_value 1")->bounds.h == 30,
            "Record browser skipped a noncredential row, invented an owner or lost stored newline height");
    t.click("recordscreen_scrollright");
    require(t.button("recordscreen_value 0")->caption == "Detached record", "Record Next wrapped at the final ordinal");
    require(f.session.state()->financial == snapshot.financial && f.session.state()->account == snapshot.account &&
                f.session.state()->randomSeed == snapshot.randomSeed && *f.session.remotePrincipal() == principal,
            "Record browsing/Commit changed money, account history, RNG or administrator authority");
    if (save) {
        const auto home = root/(f.custom?"custom-records":"default-records"); fs::create_directory(home);
        auto captured = *f.session.state(); captured.generation = 0;
        auto profile = captured.profile;
        profile.stage = OnboardingProfile::Stage::GatewaySelected;
        const OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
                "Cannot create record continuation checkpoint");
        SessionStorage(home).save(captured,content);
    }
    t.click("recordscreen_click 16 " + std::string(Test::companyInternal)); t.frames(12);
    require(t.desktop.buttons().get("menuscreentext 0 17 " + std::string(Test::companyInternal)) &&
                !t.desktop.buttons().get("recordscreen_commit"), "Record Close did not return to bank administration");
    const auto unchanged = f.record();
    { ButtonManager::Replacement old(t.desktop.buttons(),{}); const std::array retired{visible}; old.attach(retired); old.commit(); }
    t.desktop.buttons().activate(visible->id()); t.desktop.update(f.now);
    require(f.record() == unchanged && !t.desktop.buttons().get("recordscreen_commit"),
            "Retired record callbacks acted after Close");
    t.desktop.buttons().remove(visible); f.session.state()->speed = speed;
}
void journey(Fixture &f, SDL_Renderer &renderer, const fs::path &root, bool restore) {
    stage = f.custom ? "custom journey" : restore ? "restored journey" : "default journey";
    Tour t(f, renderer);
    t.connect();
    t.parent();
    const auto &initial = *f.session.state()->findComputer(Test::companyInternal)->highSecurity;
    require(initial[0].kind == (f.custom ? SecurityChallengeKind::Voice : SecurityChallengeKind::Password),
            "Parent ignored selected requirement order");
    t.click("highsecurity_proceed");
    require(t.desktop.buttons().get("highsecurity_proceed") && !f.session.remotePrincipal() &&
                *f.session.state()->highSecurityHacks == 0,
            "Incomplete parent granted access");
    if (!restore) {
        t.password();
        require(f.level(SecurityChallengeKind::Voice) == 10 && f.level(SecurityChallengeKind::Cypher) == 10,
                "Password captured another row");
        if (!f.custom) {
            t.desktop.storeState();
            f.session.save(*f.shared->sessions, *f.shared->content);
        }
    } else
        require(f.level(SecurityChallengeKind::Password) == 1 && f.accepted() == 1,
                "Restore lost password row or repeated acceptance");
    t.voice(root / "waveform");
    require(f.level(SecurityChallengeKind::Cypher) == 10, "Voice captured the cypher row");
    t.cypher();
    capture(renderer, t.desktop, root / (f.custom ? "bank-parent-custom.bmp" : "bank-parent.bmp"));
    t.click("highsecurity_proceed");
    t.frames(12);
    require(f.session.remotePrincipal() && *f.session.remotePrincipal() == RemotePrincipal{"Valid", f.custom ? 7 : 1} &&
                *f.session.state()->highSecurityHacks == 1 && f.level(SecurityChallengeKind::Password) == 10 &&
                f.level(SecurityChallengeKind::Voice) == 10 && f.level(SecurityChallengeKind::Cypher) == 10,
            "Final bank publication did not aggregate/reset/count once");
    require(t.button("menuscreentext 0 17 " + std::string(Test::companyInternal))->caption == "View All Accounts",
            "Admin menu lost native first row");
    capture(renderer, t.desktop, root / (f.custom ? "bank-admin-custom.bmp" : "bank-admin.bmp"));
    records(t,root,!restore);
    t.click("menuscreentext 1 18 " + std::string(Test::companyInternal));
    require(bool(t.desktop.buttons().get("logscreen_close")), "Bank admin did not open computer Logs");
    const auto extent = f.session.state()->findComputer(Test::companyInternal)->logs->entries().size();
    const auto deleter = t.launch("Log_Deleter", 3);
    t.click("logscreen_log 0");
    for (unsigned i = 0; i < 500 && f.session.logDeleter(deleter) && f.session.logDeleter(deleter)->slot != -1; ++i)
        t.frame();
    require(f.session.logDeleter(deleter) && f.session.logDeleter(deleter)->slot == -1 &&
                f.session.state()->findComputer(Test::companyInternal)->logs->entries().size() + 1 == extent &&
                f.session.permitsRemote(RemoteOperation::ReadLogs),
            "Bank host Logs did not publish selected version-4 deletion under administration authority");
    const auto logs = *f.session.state()->findComputer(Test::companyInternal)->logs;
    const auto accepted = f.accepted();
    t.click("logscreen_close");
    t.frames(12);
    require(t.desktop.buttons().get("menuscreentext 1 18 " + std::string(Test::companyInternal)) &&
                f.session.state()->findComputer(Test::companyInternal)->logs == logs && f.accepted() == accepted &&
                *f.session.state()->highSecurityHacks == 1,
            "Logs return reran authentication or score");
    t.click("menuscreentext 2 0 " + std::string(Test::companyInternal));
    t.frames(12);
    require(bool(t.desktop.buttons().get("menuscreentext 3 6 " + std::string(Test::companyInternal))),
            "Admin Done lost the public bank menu");
    t.parent();
    t.click("highsecurity_proceed");
    require(t.desktop.buttons().get("highsecurity_proceed") && *f.session.state()->highSecurityHacks == 1 &&
                f.level(SecurityChallengeKind::Password) == 10 && f.level(SecurityChallengeKind::Voice) == 10 &&
                f.level(SecurityChallengeKind::Cypher) == 10,
            "Public-menu reentry recaptured a reset child or repeated final score");
}
void failures(Fixture &f, SDL_Renderer &renderer, bool parent) {
    Tour t(f, renderer);
    t.connect();
    t.parent();
    if (parent) {
        t.row(SecurityChallengeKind::Password);
        t.click("passwordscreen_password");
    }
    const auto source = t.button(parent ? "passwordscreen_password" : "highsecurity_proceed");
    const auto before = f.record();
    if (parent)
        t.text("bank-private-secret");
    else
        t.desktop.buttons().activate(source->id());
    t.desktop.update(f.now);
    require(t.desktop.takeError().has_value() && t.desktop.messages().visible() &&
                t.desktop.buttons().contains(source) && !f.session.remotePrincipal() && f.record() == before,
            "Failed parent/menu preflight published authority, log, levels or score");
    for (const auto &command : t.desktop.takeSoundCommands())
        if (const auto *sound = std::get_if<PlaySound>(&command))
            require(sound->resource != "sounds/login.wav", "Failed bank password publication leaked login audio");
}
void guards(Fixture &f, SDL_Renderer &renderer) {
    f.connect();
    rejects([&] { f.session.preparePasswordAuthentication("bank-private-secret"); });
    auto &shared = *f.shared;
    ButtonManager buttons;
    MessageBox messages(shared.data, buttons, shared.assets->fonts, shared.content->catalogs(), "en", 1024, 768);
    auto page =
        std::make_unique<PasswordScreenPage>(renderer, shared, buttons, messages, f.session, *f.session.state(), 0);
    page->start();
    auto pending = f.session.preparePasswordAuthentication("bank-private-secret", page->presentation());
    require(bool(pending), "Current bank password child did not prepare");
    const auto before = f.record();
    const auto old = page->presentation();
    page->reload(*shared.content, 1);
    rejects([&] { f.session.commitAuthentication(*pending); });
    require(!old->active() && page->current() && !f.session.remoteIdentity() && f.record() == before,
            "Password reload reused the old proof or changed the bank challenge");
    auto refreshed = f.session.preparePasswordAuthentication("bank-private-secret", page->presentation());
    require(bool(refreshed), "Reloaded bank password child did not prepare");
    page.reset();
    rejects([&] { f.session.commitAuthentication(*refreshed); });
    require(f.record() == before && !f.session.remoteIdentity(), "Retired password source published authority/log");
    page = std::make_unique<PasswordScreenPage>(renderer, shared, buttons, messages, f.session, *f.session.state(), 0);
    page->start();
    auto expired = f.session.preparePasswordAuthentication("bank-private-secret", page->presentation());
    f.connect();
    const auto reconnect = f.record();
    rejects([&] { f.session.commitAuthentication(*expired); });
    require(f.record() == reconnect, "Same-route reconnect retained raw password authority");
    auto customer = f.session.prepareAuthentication("50", "private-bank-password-50");
    require(bool(customer), "Bank parent blocked customer account authentication");
    f.session.commitAuthentication(*customer);
    require(f.session.remotePrincipal() && f.session.remotePrincipal()->name == "50" &&
                f.level(SecurityChallengeKind::Password) == 10 && f.level(SecurityChallengeKind::Voice) == 10 &&
                f.level(SecurityChallengeKind::Cypher) == 10 && *f.session.state()->highSecurityHacks == 0 &&
                !f.accepted(),
            "Customer login captured administrator requirements or raw password evidence");
    require(!f.session.permitsRemote(RemoteOperation::ReadLogs) &&
                !f.session.permitsRemote(RemoteOperation::ReadRecords) && !f.session.remoteHostRecord(0) &&
                !f.session.permitsRemote(RemoteOperation::AdministerHost) && !f.session.remoteComputerLogs(),
            "Customer identity bypassed the bank administration scope");
    rejects([&] { f.session.prepareHostRecords(*f.shared->content); });
}
void denied(Fixture &f, SDL_Renderer &renderer) {
    Tour t(f, renderer);
    t.connect();
    t.parent();
    t.click("highsecurity_proceed");
    t.frames(12);
    require(f.session.remotePrincipal() && !f.session.permitsRemote(RemoteOperation::ReadLogs),
            "Selected bank Logs denial was replaced");
    const auto row = t.button("menuscreentext 1 18 " + std::string(Test::companyInternal));
    const auto before = f.record();
    t.desktop.buttons().activate(row->id());
    t.desktop.update(f.now);
    require(t.desktop.buttons().contains(row) && !t.desktop.buttons().get("logscreen_close") && f.record() == before,
            "Dimmed bank Logs row invoked a denied operation");
}
void recordFailure(Fixture &f, SDL_Renderer &renderer, std::string_view mode) {
    Tour t(f,renderer); t.connect(); t.parent(); t.click("highsecurity_proceed"); t.frames(12);
    f.session.state()->speed = 0;
    const auto menu = t.button("menuscreentext 0 17 " + std::string(Test::companyInternal));
    const auto before = f.record();
    if (mode == "records-denied") {
        require(!f.session.permitsRemote(RemoteOperation::ReadRecords) && f.session.permitsRemote(RemoteOperation::ReadLogs),
                "Record permission was coupled to bank Logs");
        t.desktop.buttons().activate(menu->id()); t.desktop.update(f.now);
        require(t.desktop.buttons().contains(menu) && !t.desktop.buttons().get("recordscreen_commit") && f.record() == before,
                "Denied record row retained an active callback");
        return;
    }
    if (mode == "bad-records" || mode == "record-log-error") {
        t.desktop.buttons().activate(menu->id()); t.desktop.update(f.now);
        require(t.desktop.takeError().has_value() && t.desktop.messages().visible() &&
                    t.desktop.buttons().contains(menu) && !t.desktop.buttons().get("recordscreen_commit") &&
                    f.session.remotePrincipal() && f.record() == before,
                "Failed record entry published evidence or replaced the current menu/authority");
        return;
    }
    t.click(menu->id());
    const auto shown = t.button("recordscreen_commit");
    const auto entered = f.record();
    if (mode == "empty-records") {
        require(!t.desktop.buttons().get("recordscreen_value 0"), "Empty bank fabricated a record");
        t.click("recordscreen_scrollleft"); t.click("recordscreen_scrollright");
    }
    if (mode == "commit-log-error" || mode == "empty-records") {
        t.desktop.buttons().activate(shown->id()); t.desktop.update(f.now);
        require(t.desktop.takeError().has_value() && t.desktop.messages().visible() &&
                    t.desktop.buttons().contains(shown) && f.session.remotePrincipal() && f.record() == entered,
                "Failed record Commit published records, logs or authentication facts");
        return;
    }
    t.click(shown->id());
    const auto &bank = f.session.state()->findComputer(Test::companyInternal)->records;
    if (mode == "proxy-records") {
        require(t.desktop.messages().visible() && f.record() == entered, "Proxy refusal changed records/logs");
        for (unsigned i=0; i<100 && t.desktop.messages().animating(); ++i) t.frame();
        require(t.desktop.messages().text() == "Denied access by Proxy Server", "Proxy refusal lost its native reason");
    } else {
        require(!t.desktop.messages().visible() && bank.entries()[0].field("Name") &&
                    *bank.entries()[0].field("Name") == "Other owner" && f.record() != entered &&
                    f.session.permitsRemote(RemoteOperation::ReadRecords),
                "Selected Commit permission could not allow the live Proxy case");
    }
}
void restoreRecords(const fs::path &root,const fs::path &dataPath,const fs::path &base) {
    const IcuData data(dataPath);
    for (const auto *name : {"default","custom"}) {
        stage = std::string(name) + " record restore";
        const auto content = std::string_view(name) == "default" ? ContentSet::load({base},&data) :
                             ContentSet::load({base,root/name},&data);
        const OnboardingProfile profile{{"Agent","bank-private-marker"},{3,true},
            OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
        const SessionStorage storage(root/(std::string(name)+"-records"));
        const auto saved = storage.load(profile,content); require(bool(saved),"Missing committed record checkpoint");
        auto expected = saved->state; expected.connected = false; expected.route = {"127.0.0.1"};
        auto opening = prepareSession(storage,content,profile,{});
        require(encodeSessionRecord(*opening.state(),content) == encodeSessionRecord(expected,content),
                "Restore changed committed records, financial facts, log pairs, RNG or saved schedules");
        GameSession game; game.publish(opening,content);
        require(!game.remotePrincipal(),"Record restore recreated administrator authority");
        auto connection = game.prepareConnection({"127.0.0.1",Test::companyInternal},true,content);
        game.commitConnection(connection);
        const bool custom = std::string_view(name) == "custom";
        auto login = game.prepareAuthentication(custom?"50":"Speaker",custom?"private-bank-password-50":"private-bank-password-6");
        require(bool(login),"Stored record Commit outcome lost subsequent credentials");
        game.commitAuthentication(*login);
        const auto account = game.remoteBankAccount();
        require(account && account->reference.number == 50 && account->balance == -200 &&
                    !game.permitsRemote(RemoteOperation::ReadRecords) && storage.load(profile,content)->record == saved->record,
                "Restored duplicate-name lookup selected the password row, granted admin records or rewrote storage");
    }
    std::cout << "Saved accepted/denied record Commits retained exact facts and required new customer authorization\n";
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font, bool restore) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    auto window = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>(
        SDL_CreateWindow("Bank administration", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    auto renderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    if (restore) {
        Fixture f(root, data, base, font, "default", true);
        require(!f.session.remoteIdentity() && f.session.tasks()->snapshot().empty(),
                "Restore kept transient authority/tasks");
        journey(f, *renderer, root, true);
        return;
    }
    {
        Fixture f(root, data, base, font, "default");
        journey(f, *renderer, root, false);
    }
    {
        Fixture f(root, data, base, font, "custom");
        journey(f, *renderer, root, false);
    }
    {
        Fixture f(root, data, base, font, "bad-parent");
        failures(f, *renderer, true);
    }
    {
        Fixture f(root, data, base, font, "bad-final");
        failures(f, *renderer, false);
    }
    {
        Fixture f(root, data, base, font, "guards");
        guards(f, *renderer);
    }
    {
        Fixture f(root, data, base, font, "denied");
        denied(f, *renderer);
    }
    for (const auto *name : {"records-denied","bad-records","record-log-error","commit-log-error","proxy-records","allow-proxy","empty-records"}) {
        Fixture f(root,data,base,font,name); recordFailure(f,*renderer,name);
    }
    std::cout << "Default/custom bank password, voice, cypher, final authority, computer Logs and saved continuation "
                 "passed\n";
}
} // namespace
int main(int argc, char *argv[]) {
    try {
        if (argc != 5 && argc != 6)
            return 2;
        if (argc == 6 && std::string_view(argv[5]) == "records-restore") restoreRecords(argv[1],argv[2],argv[3]);
        else run(argv[1], argv[2], argv[3], argv[4], argc == 6);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << stage << ": " << e.what() << '\n';
        return 1;
    }
}
