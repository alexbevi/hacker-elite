// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "financial_world_fixture.h"
#include "file_bank_fixture.h"
#include "fixtures/mainframe_native.h"
#include "game/company_world.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr auto phone = "10.20.30.42";
std::string stage;
void require(bool ok, std::string why) { if (!ok) throw std::runtime_error(stage + ": " + why); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error(stage + ": expected rejection");
}
struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    GameSession session;
    fs::path home;
    std::string address, name;
    std::uint32_t now = 0;
    bool custom;
    bool lan() const { return name.starts_with("lan-"); }
    Fixture(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
            std::string mode, bool restore = false) : home(root / (mode + "-profiles")), name(mode), custom(mode == "custom" || mode == "lan-custom") {
        stage = mode; fs::create_directory(home);
        std::vector<std::string> args{"test","--login","macos",root.string(),data.string(),base.string(),
            "--profiles",home.string(),"--fallback",font.string()};
        if (custom || mode.starts_with("bad-") || mode == "review-error") args.insert(args.end(),{"--pack",(root/mode).string()});
        std::vector<char*> argv; for (auto &value:args) argv.push_back(value.data());
        shared = loadCatalogLogin(argv.size(),argv.data(),1);
        OnboardingProfile profile{{"Agent","mainframe-private-marker"},{3,true},OnboardingProfile::Stage::GatewaySelected,
            captureOnboardingIdentity(*shared->content)};
        if (restore) require(shared->onboarding->load("Agent",profile).succeeded(),"Profile restore failed");
        else {
            require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),"Profile creation failed");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
        }
        auto make = [&](ScriptCancellation token) {
            auto state = createSession(*shared->content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(42),token);
            Test::addFinancialWorld(state);
            state.companyWorld->companies[0].administrator = "Speaker";
            state.companyWorld->companies[0].managingDirector = "Speaker";
            state.population->people[0].name = "Speaker";
            CompanyWorldSource source{[] { return Image{594,315,std::vector<std::uint8_t>(594*315*4,255)}; },
                [](std::string_view key) { require(key=="data/wordlist.txt","Unexpected factory resource");
                    const std::string words="alpha beta gamma"; return std::vector<std::uint8_t>(words.begin(),words.end()); }};
            auto created = prepareCentralMainframe(*shared->content,state,"Fixture Company",source,token);
            state = std::move(created.state); address = std::move(created.address);
            auto &target = *std::ranges::find(state.companyWorld->computers,address,&SessionComputer::address);
            if (mode == "unknown") target.highSecurity.reset();
            if (lan()) {
                target.security.type = 0x40;
                target.externallyOpen = true;
                target.layout = ComputerLayout::LanRouter;
                target.passwordChallenge = SessionPasswordChallenge{"lan-fixture-password", 500};
                target.lanTopology = LanTopology{{
                    {3, LanNodeKind::Router, 0, 0, 2},
                    {7, LanNodeKind::Hub, 100, 0, 2},
                    {15, LanNodeKind::MainServer, 200, 0, 2}
                }, {{3, 7, 3}, {7, 15, 3}}};
                state.gateway.upgrades.push_back("HUD_LANView");
            }
            // Gate journeys start after system disabling; the entry guard retains Monitor.
            for (auto &system : target.security.systems) system.enabled = mode == "partial" && system.type == 4;
            target.records.append({{"Name","reader"},{"Password","read-code"},{"Security","3"}});
            target.records.append({{"Name","limited"},{"Password","limited-code"},{"Security","4"}});
            if (mode.starts_with("bad-") || mode == "partial" || mode == "review-error")
                for (auto &row:*target.highSecurity) row.security = mode=="partial" && row.kind==SecurityChallengeKind::Voice ? 10 : 1;
            auto host = *state.findHost(Test::companyPublic); host.address = phone; host.location={300,100};
            state.companyWorld->companies.push_back({"Speaker",{},{},0,0,0,0,false,"Unlisted","Unlisted"});
            state.companyWorld->computers.push_back({phone,"Speaker phone","Speaker",{32,0,1,{}},0,true,true,{}});
            state.hosts.push_back(std::move(host)); state.links.push_back(address); state.links.push_back(phone);
            state.population->people[0].phone = phone;
            state.highSecurityHacks=0; state.gateway.memory=128; Test::resizeBank(state.gateway.files,128);
            for (const auto &file:std::array{FileData{"Voice_Analyser",2,5,0,0,2,10},
                FileData{"Password_Breaker",2,2,0,0,1,4}, FileData{std::string(phone)+" sample",1,1,0,0,1,0}})
                require(state.gateway.files.insert(file).has_value(),"Cannot install tools/sample");
            return state;
        };
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,make,{},nullptr,shared->resources->reader());
        session.publish(opening,*shared->content); session.state()->bootComplete=true; session.state()->speed=0;
        if (address.empty()) for (const auto &target:session.state()->companyWorld->computers)
            if (lan() ? target.layout == ComputerLayout::LanRouter : target.security.type == 4) address = target.address;
        require(!address.empty() && (mode == "unknown" ? !session.state()->findComputer(address)->highSecurity :
            session.state()->findComputer(address)->highSecurity && session.state()->findComputer(address)->highSecurity->size()==2),"Mainframe birth/restore missing");
    }
    auto record() const { return encodeSessionRecord(*session.state(),*shared->content); }
    std::int32_t level(SecurityChallengeKind kind) const {
        const auto &rows=*session.state()->findComputer(address)->highSecurity;
        return std::ranges::find(rows,kind,&SessionSecurityChallenge::kind)->security;
    }
};
struct Tour {
    Fixture &f; SDL_Renderer &renderer; Desktop desktop;
    Tour(Fixture &fixture,SDL_Renderer &r):f(fixture),renderer(r),desktop(r,*f.shared,f.session,*f.session.state(),0,Desktop::Entry::Restored) {
        desktop.start(0);click("okbutton 0 0 127.0.0.1");frames(10);
    }
    void frame(bool checkError=true,unsigned delta=110) {
        desktop.update(f.now+=delta);
        if(checkError) if(auto error=desktop.takeError()) throw std::runtime_error(stage+": "+*error);
    }
    void frames(unsigned count) { while(count--)frame(); }
    std::shared_ptr<Button> button(std::string id) {
        const auto b=desktop.buttons().get(id);require(bool(b),"Missing control "+id);return b;
    }
    void click(std::string id) {
        const auto b=button(id);float x,y;
        require(SDL_RenderCoordinatesToWindow(&renderer,b->bounds.x+1.f,b->bounds.y+1.f,&x,&y),"Pointer conversion failed");
        for(const auto type:{SDL_EVENT_MOUSE_MOTION,SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP}) {
            SDL_Event event{};event.type=type;
            if(type==SDL_EVENT_MOUSE_MOTION) {
                event.motion.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));event.motion.x=x;event.motion.y=y;
            } else {
                event.button.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));event.button.button=SDL_BUTTON_LEFT;
                event.button.x=x;event.button.y=y;
            }
            desktop.event(event,++f.now);
        }
    }
    void dial(std::string_view firstControl) {
        f.session.state()->speed=1;
        f.session.state()->route={"127.0.0.1",Test::companyPublic,f.address};
        click("worldmap_smallmap");
        click("worldmap_connect");
        for(unsigned i=0;i<100 && !desktop.buttons().get(firstControl);++i) {
            frame();
        }
        require(bool(desktop.buttons().get(firstControl)), "Dial did not show its entry screen");
        f.session.state()->speed=0;frames(10);
    }
    void connect() { dial("highsecurity_proceed"); }
    void row(SecurityChallengeKind kind) {
        const auto &rows=*f.session.state()->findComputer(f.address)->highSecurity;
        click("highsecurity_systemtitle "+std::to_string(std::ranges::find(rows,kind,&SessionSecurityChallenge::kind)-rows.begin()));frames(10);
    }
    void password(std::string user="admin") {
        row(SecurityChallengeKind::Password);
        require(button("useridscreen_maintitle")->caption=="Fixture Company","UserID title differs");
        const auto *record=f.session.state()->findComputer(f.address)->records.first("Name",user);
        button("useridscreen_name")->caption=user;button("useridscreen_code")->caption=*record->field("Password");
        click("useridscreen_proceed");frames(10);
        require(desktop.buttons().get("highsecurity_proceed") && !f.session.remotePrincipal() && f.level(SecurityChallengeKind::Password)==(user=="admin"?1:3),"Password skipped parent scope");
    }
    TaskHandle launch(std::string_view title, unsigned category) {
        click("hud_software"); frames(6); click("hud_swmenu " + std::to_string(category)); frames(6);
        std::string id;
        for (const auto &row : desktop.buttons().drawing())
            if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with(title))
                id = row.button->id();
        require(!id.empty(), "Software not found in launcher");
        click(id); frames(2);
        const auto task = f.session.tasks()->first(title);
        require(bool(task), "Software did not launch");
        return task;
    }
    void voice() {
        f.session.state()->speed=1;
        const auto task=launch("Voice_Analyser", 10);const auto suffix=" "+std::to_string(task.instance);
        click("hud_memory");frames(6);click("analyser_title"+suffix);
        const auto &bank=f.session.state()->gateway.files;int slot=-1;
        for(std::size_t i=0;i<bank.entries().size();++i)if(bank.entries()[i]&&bank.entries()[i]->data.title==std::string(phone)+" sample")slot=bank.memoryIndex(i);
        require(slot>=0&&slot<48,"Sample not visible");click("memory_block "+std::to_string(slot));
        for(unsigned i=0;i<500&&f.session.voiceAnalyser(task)->phase!=VoiceAnalyserPhase::Ready;++i)frame();
        require(f.session.voiceAnalyser(task)->phase==VoiceAnalyserPhase::Ready,"Sample did not load");
        click("memory_title");frames(12);row(SecurityChallengeKind::Voice);
        require(button("voicescreen_maintitle")->caption == (f.lan() ? "Main Server" : "Fixture Company"),"Voice title differs");
        click("analyser_play"+suffix);const auto limit=SDL_GetTicks()+10000;
        while(f.session.voiceAnalyser(task)->phase==VoiceAnalyserPhase::Playing&&SDL_GetTicks()<limit){SDL_Delay(10);frame();}
        require(button("voicescreen_access")->caption=="Access granted","Voice playback rejected captured administrator");
        click("voicescreen_access");frames(10);
        f.session.state()->speed=0;
        require(!f.session.remotePrincipal()&&f.level(SecurityChallengeKind::Voice)==(f.custom?2:1),"Voice skipped parent scope or replacement");
    }
    std::string menu(unsigned row) {return "menuscreentext "+std::to_string(row)+" "+std::to_string(Test::MainframeNative::options.at(row).page)+" "+f.address;}
    void command(std::string value,unsigned framesCount=80) {
        auto field=button("console_typehere");field->caption+=value;
        SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));event.key.key=SDLK_RETURN;
        desktop.event(event,++f.now);while(framesCount--)frame(true,1001);
    }
};
void journey(Fixture &f,SDL_Renderer &renderer,bool restore) {
    Tour t(f,renderer);t.connect();
    const auto &requirements=*f.session.state()->findComputer(f.address)->highSecurity;
    for(unsigned i=0;i<requirements.size();++i)
        require(t.button("highsecurity_systemtitle "+std::to_string(i))->caption ==
            (requirements[i].kind==SecurityChallengeKind::Password ? Test::MainframeNative::password : Test::MainframeNative::voice),"Native parent caption differs");
    require(t.button("highsecurity_maintitle")->caption=="Fixture Company"&&!f.session.remoteIdentity(),"Entry title or authority differs");
    rejects([&]{f.session.prepareAuthentication("admin",*f.session.state()->findComputer(f.address)->records.first("Name","admin")->field("Password"));});
    t.click("highsecurity_proceed");t.frames(2);require(!f.session.remotePrincipal(),"Incomplete parent granted access");
    t.password(f.name=="reader"?"reader":"admin");t.voice();
    const auto score=*f.session.state()->highSecurityHacks;
    t.click("highsecurity_proceed");t.frames(10);
    const auto level=f.name=="reader"?3:f.custom?2:1;
    require(f.session.remotePrincipal()&&f.session.remotePrincipal()->name=="Valid"&&f.session.remotePrincipal()->security==level&&
        f.session.state()->highSecurityHacks==score+1&&f.level(SecurityChallengeKind::Password)==10&&f.level(SecurityChallengeKind::Voice)==10,"Final parent did not aggregate, reset and count once");
    require(t.button("menuscreen_subtitle")->caption==Test::MainframeNative::subtitle,"Native menu subtitle differs");
    for(unsigned i=0;i<Test::MainframeNative::options.size();++i)
        require(t.button(t.menu(i))->caption==Test::MainframeNative::options[i].label,"Native menu option differs");
    require(f.session.permitsRemote(RemoteOperation::ListFiles)==(level<=Test::MainframeNative::options[0].security)&&
        f.session.permitsRemote(RemoteOperation::ReadLogs)==(level<=Test::MainframeNative::options[1].security)&&
        f.session.permitsRemote(RemoteOperation::OpenConsole)==(level<=Test::MainframeNative::options[2].security)&&!f.session.permitsRemote(RemoteOperation::ReadRecords),"Mainframe permission thresholds differ");
    t.click(t.menu(0));t.frames(10);require(t.button("fileserverscreen_maintitle")->caption=="Fixture Company","Files title differs");
    t.click("fileserverscreen_click 3 "+f.address);t.frames(10);require(bool(t.desktop.buttons().get(t.menu(0))),"Files did not return to main menu");
    if(level==1) {
        t.click(t.menu(1));t.frames(10);require(t.button("logscreen_maintitle")->caption=="Fixture Company","Logs title differs");
        t.click("logscreen_close");t.frames(10);t.click(t.menu(2));t.frames(10);
        t.command("cd usr",10);t.command("delete");
        require(f.session.state()->findHost(f.address)->files->formatted(),"Mainframe console did not format files");
        t.command("exit",10);require(bool(t.desktop.buttons().get(t.menu(2))),"Console did not return to mainframe menu");
    } else {
        const auto before=f.record();t.click(t.menu(2));t.frames(2);
        require(!t.desktop.buttons().get("console_title")&&f.record()==before,"Dimmed console invoked a denied operation");
    }
    f.session.save(*f.shared->sessions,*f.shared->content);
    OnboardingProfile profile;require(f.shared->onboarding->load("Agent",profile).succeeded(),"Saved profile missing");
    const auto saved=f.shared->sessions->load(profile,*f.shared->content);
    require(saved&&saved->state.sameWorld(*f.session.state()),"Saved mainframe changed world/RNG");
    if(level==1) {
        t.click(t.menu(2));t.frames(10);t.command("cd sys",10);t.command("delete");t.command("shutdown");
        require(!f.session.state()->findComputer(f.address)->running,"Mainframe shutdown did not stop the base computer");
    } else { t.click("worldmap_connect");t.frames(10); }
    require(!f.session.remotePrincipal()&&!f.session.state()->connected,"Disconnect kept authority");
    if(!restore)std::cout<<f.name<<" mainframe gate/menu/files/logs/console/save passed\n";
}
void lanJourney(Fixture &f, SDL_Renderer &renderer, const fs::path &root, bool restore) {
    Tour t(f, renderer);
    auto &game = f.session;
    const auto capture = [&](std::string_view name) {
        if (restore || f.custom) return;
        t.desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer, nullptr),
            SDL_DestroySurface);
        require(pixels && SDL_SaveBMP(pixels.get(), (root / name).string().c_str()), "LAN capture failed");
    };
    const auto dial = [&] {
        t.dial("hud_lanview");
        game.state()->speed = 1;
        require(game.currentLanNode() && game.currentLanNode()->id == 3 && !game.remoteIdentity() &&
                !t.desktop.buttons().get("highsecurity_proceed"), "Public dial bypassed the router");
    };
    const auto enter = [&] {
        t.click("hud_lanview");
        t.click("lansystem 15");
        t.click("lan_connect");
        require(!game.atLanMainServer() && !t.button("lan_main_server_ok")->bounds.w,
                "A discovered node skipped the staged links");
        t.click("lansystem 7");
        t.click("lansystem 15");
        t.click("lan_connect");
        require(game.atLanMainServer() && t.button("lan_main_server_ok")->bounds.w > 0 &&
                !game.remotePrincipal() && !t.desktop.buttons().get("highsecurity_proceed"),
                "Path did not show the unauthenticated LAN welcome");
        capture("lan-main-server-entry.bmp");
        t.click("lan_main_server_ok");
        require(t.button("highsecurity_maintitle")->caption == "Authentication Server" &&
                t.button("highsecurity_systemtitle 0")->caption == "UserID / password verification" &&
                t.button("highsecurity_systemtitle 1")->caption == "Voice Print Analysis",
                "LAN parent or its challenge order differs");
    };
    dial();
    const auto physical = game.lanConnectionEpoch();
    require(!game.enterLanNode(std::array<std::uint32_t, 2>{3, 15}), "Unlinked path changed LAN authority");
    rejects([&] { game.preparePasswordAuthentication("lan-fixture-password", {}); });
    enter();
    capture("lan-main-server-parent.bmp");
    t.click("highsecurity_proceed");
    require(!game.remoteIdentity(), "An incomplete LAN parent granted access");
    t.row(SecurityChallengeKind::Password);
    require(t.button("passwordscreen_maintitle")->caption == "Main Server" &&
            !t.desktop.buttons().get("useridscreen_name"), "LAN password used a UserID screen");
    const auto oldField = t.button("passwordscreen_password");
    const auto breaker = t.launch("Password_Breaker", 4);
    t.click("passwordbreaker " + std::to_string(breaker.instance));
    t.click("passwordscreen_password");
    const auto *task = game.passwordBreaker(breaker);
    require(task && task->targeted && task->progress.nominal == 500 && !game.remoteIdentity(),
            "LAN Password Breaker did not bind the captured PasswordScreen");
    t.click("hud_lanview");
    t.click("lan_cancel");
    require(game.currentLanNode()->id == 3 && game.lanConnectionEpoch() == physical &&
            !t.desktop.buttons().contains(oldField) && !game.remoteIdentity(), "Leaving the node retained its PasswordScreen");
    t.frames(6);
    require(!game.passwordBreaker(breaker), "Leaving the node retained its Password Breaker target");
    enter();
    t.row(SecurityChallengeKind::Password);
    t.button("passwordscreen_password")->caption = "wrong";
    t.frames(2);
    require(t.desktop.buttons().get("passwordscreen_password") && !game.remoteIdentity(),
            "Wrong LAN password retired the child or granted access");
    t.button("passwordscreen_password")->caption = "lan-fixture-password";
    t.frames(5);
    require(t.desktop.buttons().get("highsecurity_proceed") && f.level(SecurityChallengeKind::Password) == 1 &&
            !game.remotePrincipal() && !game.permitsRemote(RemoteOperation::ListFiles),
            "LAN password bypassed the parent");
    t.click("highsecurity_proceed");
    require(!game.remotePrincipal(), "Password alone unlocked the LAN main server");
    t.voice();
    const auto score = game.state()->highSecurityHacks.value();
    t.click("highsecurity_proceed");
    t.frames(10);
    require(game.remotePrincipal() && game.remotePrincipal()->name == "Valid" &&
            game.remotePrincipal()->security == (f.custom ? 2 : 1) && game.state()->highSecurityHacks == score + 1 &&
            f.level(SecurityChallengeKind::Password) == 10 && f.level(SecurityChallengeKind::Voice) == 10 &&
            t.button("menuscreen_subtitle")->caption == "Main Menu", "LAN parent did not commit its native grant and reset");
    require(game.permitsRemote(RemoteOperation::ListFiles) && !game.permitsRemote(RemoteOperation::ReadRecords) &&
            game.permitsRemote(RemoteOperation::ReadLogs) == !f.custom &&
            game.permitsRemote(RemoteOperation::OpenConsole) == !f.custom, "LAN menu thresholds differ");
    capture("lan-main-server-menu.bmp");
    t.click(t.menu(0)); t.frames(10);
    require(t.button("fileserverscreen_maintitle")->caption == "Main Server" &&
            t.button("fileserverscreen_subtitle")->caption == "File server", "LAN file authority did not open Files");
    t.click("fileserverscreen_click 3 " + f.address); t.frames(10);
    require(t.desktop.buttons().get(t.menu(0)) != nullptr, "LAN Files did not return to the main server menu");
    if (f.custom) {
        t.click(t.menu(1)); t.frames(2);
        require(!t.desktop.buttons().get("logscreen_maintitle"), "Read-only LAN access opened Logs");
        t.click("hud_lanview");
        t.click("lansystem 7"); t.click("lan_connect");
        require(game.currentLanNode()->id == 7 && game.lanConnectionEpoch() == physical && !game.remoteIdentity() &&
                !t.desktop.buttons().get(t.menu(0)) && !game.permitsRemote(RemoteOperation::ListFiles),
                "A hub inherited the main-server menu or authority");
        t.click("worldmap_connect"); t.frames(10);
    } else {
        t.click(t.menu(1)); t.frames(10);
        require(t.button("logscreen_maintitle")->caption == "Log Server" &&
                t.button("logscreen_subtitle")->caption == "Access Logs", "LAN administrator could not open Logs");
        t.click("logscreen_close"); t.frames(10);
        t.click(t.menu(2)); t.frames(10);
        t.command("exit", 10);
        require(t.desktop.buttons().get(t.menu(2)) != nullptr, "LAN Console did not return to the main-server menu");
        t.click(t.menu(2)); t.frames(10);
        t.command("cd sys", 10); t.command("delete"); t.command("shutdown");
        require(game.state()->findComputer(f.address)->running, "LAN kernel failure destroyed the physical computer");
    }
    require(!game.state()->connected && !game.remoteIdentity() && !game.currentLanNode() &&
            !t.desktop.buttons().get("hud_lanview"), "LAN disconnect retained node or page authority");
    if (!restore) {
        game.save(*f.shared->sessions, *f.shared->content);
        std::cout << f.name << " staged entry, password/voice scope, menu permissions and disconnect passed\n";
    }
}

void entryGuards(Fixture &f) {
    auto &game=f.session;const auto before=f.record();
    auto direct=game.prepareMainframeConnection({"127.0.0.1",f.address},*f.shared->content);
    require(direct.outcome()==ConnectionOutcome::Private&&f.record()==before,"Private direct connection was admitted or published early");
    auto pending=game.prepareMainframeConnection({"127.0.0.1",Test::companyPublic,f.address},*f.shared->content);
    require(pending.connected()&&pending.state()&&f.record()==before,"Parent entry published before preflight");
    ++game.state()->account.balance;rejects([&]{game.commitConnection(pending);});--game.state()->account.balance;
    require(f.record()==before&&!game.remoteIdentity(),"Stale parent entry changed world");
    auto accepted=game.prepareMainframeConnection({"127.0.0.1",Test::companyPublic,f.address},*f.shared->content);game.commitConnection(accepted);
    require(game.security()->progress.tracing&&!game.remoteIdentity()&&f.level(SecurityChallengeKind::Voice)==10,"Entry did not trace captured partial requirements");
    rejects([&]{game.commitConnection(accepted);});
}
void unknownRequirements(Fixture &f) {
    const auto before=f.record();
    rejects([&]{f.session.prepareMainframeConnection({"127.0.0.1",Test::companyPublic,f.address},*f.shared->content);});
    require(f.record()==before,"Unknown requirements changed during entry");
    auto connection=f.session.prepareConnection({"127.0.0.1",Test::companyPublic,f.address},true,*f.shared->content);
    f.session.commitConnection(connection);
    const auto *account=f.session.state()->findComputer(f.address)->records.first("Name","admin");
    rejects([&]{f.session.prepareAuthentication("admin",*account->field("Password"));});
    require(!f.session.remotePrincipal(),"Unknown parent facts granted account authority");
}
void failure(Fixture &f,SDL_Renderer &renderer) {
    Tour t(f,renderer);
    if(f.name=="bad-entry"||f.name=="review-error") {
        f.session.state()->speed=1;f.session.state()->route={"127.0.0.1",Test::companyPublic,f.address};auto before=*f.session.state();
        const auto old=t.button("linksscreen_link 0");t.click("worldmap_smallmap");t.click("worldmap_connect");bool failed=false;
        for(unsigned i=0;i<100&&!failed;++i){t.frame(false);failed=t.desktop.takeError().has_value();}
        before.date=f.session.state()->date;before.worldNextUpdate=f.session.state()->worldNextUpdate;
        require(failed&&f.session.state()->sameWorld(before)&&!f.session.remoteIdentity()&&t.desktop.buttons().contains(old)&&!t.desktop.buttons().get("highsecurity_proceed"),"Failed entry published route/logs/trace or replaced controls");
    } else {
        t.connect();const auto before=f.record();const auto old=t.button("highsecurity_proceed");t.click("highsecurity_proceed");
        require(t.desktop.takeError().has_value()&&f.record()==before&&!f.session.remotePrincipal()&&t.desktop.buttons().contains(old),"Failed final menu changed requirements, score or authority");
    }
}
} // namespace
int main(int argc,char **argv) {
    try {
        if(argc!=6)return 2;
        require(SDL_Init(SDL_INIT_VIDEO),"SDL initialization failed");struct Quit{~Quit(){SDL_Quit();}}quit;
        std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Mainframe",1024,768,SDL_WINDOW_HIDDEN),SDL_DestroyWindow);
        require(bool(window),"Window missing");std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
        require(bool(renderer),"Renderer missing");const bool restore=std::string_view(argv[5])=="restore";
        const std::string_view mode = argv[5];
        if (mode.starts_with("lan")) {
            for (const auto name : {"lan-default", "lan-custom"}) {
                Fixture f(argv[3], argv[1], argv[2], argv[4], name, mode == "lan-restore");
                lanJourney(f, *renderer, argv[3], mode == "lan-restore");
            }
            return 0;
        }
        if(restore){Fixture f(argv[3],argv[1],argv[2],argv[4],"default",true);require(!f.session.remoteIdentity(),"Restore retained authority");journey(f,*renderer,true);return 0;}
        for(const auto name:{"default","custom","reader"}){Fixture f(argv[3],argv[1],argv[2],argv[4],name);journey(f,*renderer,false);}
        {Fixture f(argv[3],argv[1],argv[2],argv[4],"partial");entryGuards(f);}
        {Fixture f(argv[3],argv[1],argv[2],argv[4],"unknown");unknownRequirements(f);}
        for(const auto name:{"bad-entry","bad-final","review-error"}){Fixture f(argv[3],argv[1],argv[2],argv[4],name);failure(f,*renderer);}
        return 0;
    }catch(const std::exception &why){std::cerr<<stage<<": "<<why.what()<<'\n';return 1;}
}
