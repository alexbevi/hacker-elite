// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "app/remote_computer.h"
#include "game/access_codes.h"
#include "company_world_fixture.h"
#include "game/session_creation.h"
#include "game/initialized_computers.h"
#include "profiles/onboarding_identity.h"
#include "app/progress_tool_panel.h"
#include "resources/detail.h"
#include "sdl_wide_main.h"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
bool firewall = false;
std::string_view rawTitle() { return firewall ? "Firewall_Disable" : "Proxy_Disable"; }
std::string controlPrefix() { return firewall ? "firewalldisable_" : "proxydisable_"; }
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
template<class F> void rejects(F operation, std::string_view reason = {}) {
    try {operation();} catch (const std::exception &error) {
        require(std::string_view(error.what()).find(reason) != std::string_view::npos, "Unexpected Security Disable rejection");
        return;
    }
    throw std::runtime_error("Expected Security Disable rejection");
}
std::string path(const fs::path &p) {const auto value=p.u8string(); return {value.begin(),value.end()};}
struct Commit final : SecurityDisableCommit {
    std::function<void()> operation;
    explicit Commit(std::function<void()> value) : operation(std::move(value)) {}
    void publish() noexcept override {operation();}
};
struct View final : SecurityDisablePresentation {
    bool visible = true;
    SecurityDisableChange last{};
    std::function<void(const SecurityDisableChange &)> preflight;
    std::function<void()> world;
    bool active() const noexcept override {return visible;}
    std::unique_ptr<SecurityDisableCommit> prepare(const SecurityDisableChange &change) override {
        if (preflight) preflight(change);
        return std::make_unique<Commit>([this,change]{last=change;});
    }
    void publishWorld(const SessionState &, const std::function<void()> &publish) override {if(world)world();publish();}
};
struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    GameSession session;
    OnboardingProfile profile;
    fs::path home;
    std::uint32_t now = 0;
    Fixture(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,
        std::string name,float version=1,bool restart=false) : home(root/(name+"-saved")) {
        fs::create_directories(home);
        std::vector<std::string> args{"test","--login","macos",path(root),path(data),path(base),"--profiles",path(home),"--fallback",path(font)};
        if(name=="custom"||name=="ui-custom"||name=="initialized-local-custom"||name=="bad-retirement")args.insert(args.end(),{"--pack",path(root/"custom")});
        if(name=="ui-custom")args.insert(args.end(),{"--pack",path(root/"progress-view")});
        if(name=="custom")args.insert(args.end(),{"--pack",path(root/"long-retirement")});
        if(name=="late-error"||name=="bad-caption"||name=="bad-retirement")args.insert(args.end(),{"--pack",path(root/name)});
        if(name=="initialized-local-trace")args.insert(args.end(),{"--pack",path(root/name)});
        std::vector<char *> argv;for(auto &arg:args)argv.push_back(arg.data());
        shared=loadCatalogLogin(argv.size(),argv.data(),1);
        if(restart)require(shared->onboarding->load("Agent",profile).succeeded(),"Proxy saved profile missing");
        else {
            profile={{"Agent","proxy-task-private-key"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(*shared->content)};
            require(shared->onboarding->create(profile).succeeded()&&shared->onboarding->complete(profile).succeeded(),"Cannot create Proxy profile");
            profile.stage=OnboardingProfile::Stage::GatewayConnected;
        }
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,[&](ScriptCancellation token){
            auto state=createSession(*shared->content,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345),token);
            Test::addCompanyWorld(state);
            if (name.starts_with("initialized-")) {
                state = prepareInitializedComputers(*shared->content, state,
                    [](auto) { return std::vector<std::uint8_t>{'a','l','p','h','a','\n'}; }, true, token);
                if (name == "initialized-local-systems" || name == "initialized-local-trace") {
                    auto &local = state.companyWorld->computers[2];
                    require(local.address == "127.0.0.1", "Local fixture order changed");
                    local.security.systems = {{1,1},{4,1}};
                }
                if (name == "initialized-routed") {
                    state.initializedWorld->roles[InitializedComputerRole::UplinkInternal] = Test::companyInternal;
                    state.codes.push_back({Test::companyInternal,userIdAccessCode("admin","ordinary-private-key")});
                    auto offer=state.missions.front();offer.id=2;
                    state.missionBoard=SessionMissionBoard{3,{{offer,state.date,offer.description,0,10}}};
                }
            }
            state.companyWorld->computers[1].security={2,15,1,{{1,1},{1,3},{4,1},{2,2}}};
            if (firewall) for (auto &computer : state.companyWorld->computers)
                for (auto &system : computer.security.systems) {
                    if (system.type == 1) system.type = 2;
                    else if (system.type == 2) system.type = 1;
                }
            state.links.push_back(Test::companyInternal);
            return state;
        },{},nullptr,shared->resources->reader());
        session.publish(opening,*shared->content);session.state()->bootComplete=true;
        if(!restart)require(session.state()->gateway.files.insert({std::string(rawTitle()),2,2,0,0,version,3},21).has_value(),"Cannot install Security Disable");
    }
    void connect(std::string target=Test::companyInternal) {
        auto change=session.prepareConnection({"127.0.0.1","234.773.0.666",Test::companyPublic,std::move(target)},true,*shared->content);
        session.commitConnection(change);
    }
    void homeConnection() {auto change=session.prepareConnection({"127.0.0.1"},false,*shared->content);session.commitConnection(change);}
    TaskHandle launch() {
        const auto version=session.state()->gateway.files.atMemory(21)->data.version;
        auto value=session.runInstalledSoftware(rawTitle(),version,*shared->content,"en");
        require(bool(value),"Installed Security Disable rejected");return *value;
    }
    void step() {now+=100;session.updateTasks([&]{return now;});}
    void until(TaskHandle task,SecurityDisablePhase phase) {
        for(unsigned i=0;i<1000&&session.securityDisable(task)&&session.securityDisable(task)->phase!=phase;++i)step();
        require(session.securityDisable(task)&&session.securityDisable(task)->phase==phase,"Proxy phase did not finish");
    }
    auto record() {return encodeSessionRecord(*session.state(),*shared->content);}
};
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,bool restart) {
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit{~Quit(){SDL_Quit();}}quit;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Security Disable",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    if(restart) {
        for(const auto name:{"default","custom"}) {
            Fixture f(root,data,base,font,name,1,true);
            const auto &systems=f.session.state()->findComputer(Test::companyInternal)->security.systems;
            require(systems[0].enabled==(std::string_view(name)=="custom")&&systems[1].enabled==(std::string_view(name)=="default"),"Saved partial flags changed");
            require(f.session.tasks()->snapshot().empty()&&!f.session.remotePrincipal()&&!f.session.state()->connected,"Proxy restore retained transient task/access");
            f.connect();require(f.session.security()->progress.tracing,"Reconnect ignored persisted disabled system");
        }
        std::cout<<"Fresh-process flags and reconnect tracing passed without restoring a task\n";return;
    }
    for (const auto name : {"initialized-local", "initialized-local-custom", "initialized-local-systems", "initialized-remote"}) {
        Fixture f(root,data,base,font,name,5);
        const bool remote = std::string_view(name)=="initialized-remote";
        if (remote) f.connect("128.185.0.8");
        const auto task=f.launch(); ButtonManager buttons;
        auto view=makeProgressToolPanel(*renderer, *f.shared, buttons, f.session, task, 0, "hacker-elite:progress-tool-window",
            [](const auto &,const auto &publish){publish();},
            [&](const ContentSet &, TaskWindowAction action) {
                return action == TaskWindowAction::Close && f.session.tasks()->remove(task, TaskRetirement::Closed);
            }, [](std::string_view phase) { return phase == "progress-tools"; });
        const auto original=f.record(); const auto seed=f.session.state()->randomSeed;
        const auto *bank=&f.session.state()->findComputer(remote?"128.185.0.8":"127.0.0.1")->records;
        const auto records=*bank;
        const auto suffix=" "+std::to_string(task.instance);
        buttons.activate(controlPrefix()+"title"+suffix);view->update(1,false);
        f.until(task,SecurityDisablePhase::Success);view->update(f.now+1000,false);view->draw();check(SDL_RenderPresent(renderer.get()));
        require(buttons.get(controlPrefix()+"progress"+suffix)->caption=="Success" && *bank==records &&
                    f.session.state()->randomSeed==seed && !f.session.remotePrincipal(), "Initialized tool changed records/RNG/access or failed its real window");
        if (!remote) require(!f.session.state()->connected && f.session.state()->route==std::vector<std::string>{"127.0.0.1"} &&
                    !f.session.security(), "Local Proxy work invented remote connection/trace state");
        if (std::string_view(name)=="initialized-local-systems")
            require(!f.session.securityComputer()->systems[0].enabled && f.session.securityComputer()->systems[1].enabled,
                    "Local canonical Proxy flag publication failed");
        else if (!remote) require(f.record()==original, "Zero-system local work changed world state");
        if (remote) require(!f.session.securityComputer()->systems[0].enabled && f.session.security()->progress.tracing,
                    "Initialized remote Proxy disable/monitor trace failed");
        buttons.activate(controlPrefix()+"close"+suffix);view->update(f.now+1001,false);
        require(!f.session.securityDisable(task) && buttons.drawing().empty(), "Initialized tool Close retained task/controls");
    }
    {
        Fixture f(root,data,base,font,"initialized-local-trace");
        const auto original=f.record();
        const std::size_t disabled[]{0};
        rejects([&]{f.session.prepareSystemDisable({disabled,false});}, "Local system changes cannot publish remote tracing");
        require(f.record()==original && !f.session.security() && f.session.securityComputer()->systems[0].enabled,
                "Rejected local trace published flags/RNG or invented a remote connection");
    }
    {
        Fixture f(root,data,base,font,"initialized-routed");
        require(remoteComputerKind(*f.shared->content, *f.session.state(),Test::companyInternal)==RemoteComputerKind::Uplink &&
                    !remoteComputerKind(*f.shared->content, *f.session.state(),"128.185.0.8") &&
                    remoteComputerKind(*f.shared->content, *f.session.state(),"128.185.0.4")==RemoteComputerKind::TestMachine,
                "Known role routing fell back to TYPE or old Internal IP");
        Desktop desktop(*renderer,*f.shared,f.session,*f.session.state(),0,Desktop::Entry::Restored);desktop.start(0);
        const auto advance=[&]{for(unsigned i=0;i<20;++i)desktop.update(f.now+=100);};
        const auto click=[&](std::string_view id){
            if (!desktop.buttons().get(id)) throw std::runtime_error("Missing role-routed control: "+std::string(id));
            desktop.buttons().activate(id);desktop.update(++f.now);
            if (const auto error=desktop.takeError()) throw std::runtime_error(*error);
        };
        if (desktop.buttons().get("okbutton 0 0 127.0.0.1")) click("okbutton 0 0 127.0.0.1");
        advance();
        const auto link=std::ranges::find(f.session.state()->links,Test::companyInternal);
        require(link!=f.session.state()->links.end(),"Relocated role has no saved link");
        click("linksscreen_link "+std::to_string(link-f.session.state()->links.begin()));advance();
        click("useridscreen_code 0");advance();click("useridscreen_proceed");advance();
        require(f.session.remotePrincipal() && f.session.missionOfferVisible(2), "Relocated role lost real login/board access");
        const std::string address=Test::companyInternal;
        click("menuscreentext 6 20 "+address);advance();
        require(bool(desktop.buttons().get("menuscreentext 0 40 "+address)), "Help used the legacy address in its control identities");
        desktop.draw();check(SDL_RenderPresent(renderer.get()));
    }
    for(const auto name:{"default","custom"}) {
        Fixture f(root,data,base,font,name);auto &s=f.session;f.connect();
        const auto task=f.launch();auto view=std::make_shared<View>();s.attachSecurityDisable(task,view);
        const auto original=f.record();
        const auto *software=s.state()->gateway.files.atMemory(21);
        auto ignored=s.prepareGatewayFileTarget({software->id,21});
        require(ignored.outcome()==FileTargetOutcome::Ignored && !ignored.bankAfter(),
                "Security disabler did not ignore an unrelated DataBank target");
        s.commitFileTarget(ignored);
        require(!s.tasks()->selected() && s.tasks()->isLastTarget(task) &&
                    *s.securityDisable(task)==SecurityDisableState{} && f.record()==original,
                "Ignored file target changed work/world or retained explicit selection");
        view->visible=false;s.goSecurityDisable(task);f.step();
        require(*s.securityDisable(task)==SecurityDisableState{}&&f.record()==original,"Hidden Proxy task advanced");
        view->visible=true;s.goSecurityDisable(task);
        require(s.securityDisable(task)->required==(std::string_view(name)=="custom"?2:(firewall?160:200)),"Selected analysis cost differs");
        const auto bank=&s.state()->findComputer(Test::companyInternal)->records;
        const auto records=*bank;const auto seed=s.state()->randomSeed;
        f.until(task,SecurityDisablePhase::Disable);
        require(s.security()->progress.tracing==(std::string_view(name)=="default"),"Analysis trace request ignored selected rule");
        const auto outcome=std::string_view(name)=="custom"?SecurityDisablePhase::Success:SecurityDisablePhase::Failed;
        f.until(task,outcome);
        const auto &systems=s.securityComputer()->systems;
        require(systems[0].enabled==(std::string_view(name)=="custom")&&systems[1].enabled==(std::string_view(name)=="default")&&systems[2].enabled&&systems[3].enabled,
            "Partial/default/custom disables differ");
        require(s.state()->randomSeed==seed && &s.state()->findComputer(Test::companyInternal)->records==bank&&*bank==records,"Proxy work changed RNG, records or bank identity");
        const auto completedSecond = f.now / 1000;
        if (std::string_view(name) == "custom") {
            f.now = (completedSecond + 5) * 1000 - 200;
            f.step();
            require(bool(s.securityDisable(task)), "Selected deadline did not extend terminal visibility");
            f.step();
            require(!s.securityDisable(task), "Selected deadline did not retire at its first eligible tick");
        } else {
            f.now = (completedSecond + 2) * 1000;
            f.step();
            require(bool(s.securityDisable(task)), "Terminal task retired at whole-second equality");
            view->visible = false;
            f.now += 10000;
            f.step();
            require(bool(s.securityDisable(task)), "Hidden terminal timer retired the task");
            view->visible = true;
            f.step();
            require(!s.securityDisable(task), "Visible terminal timer did not retire the task");
        }
        f.homeConnection();s.save(*f.shared->sessions,*f.shared->content);
    }
    for(const auto name:{"failure","late-error","stale","bad-retirement"}) {
        Fixture f(root,data,base,font,name);f.connect();const auto task=f.launch();
        auto view=std::make_shared<View>();f.session.attachSecurityDisable(task,view);f.session.goSecurityDisable(task);
        f.until(task,SecurityDisablePhase::Disable);
        while(f.session.securityDisable(task)->completed<f.session.securityDisable(task)->required-1)f.step();
        const auto original=f.record();
        if(std::string_view(name)=="failure")view->preflight=[](const auto &){throw std::runtime_error("Injected presentation failure");};
        if(std::string_view(name)=="stale")view->world=[&]{f.homeConnection();};
        rejects([&]{f.step();});
        if(std::string_view(name)!="stale")require(f.record()==original,"Failed Proxy completion published partial flags/RNG");
        else require(f.session.state()->findComputer(Test::companyInternal)->security.systems[0].enabled,"Stale Proxy completion published flags");
        require(!f.session.securityDisable(task),"Failed Proxy task survived its error");
    }
    {
        Fixture f(root,data,base,font,"restart-go",3);f.connect();const auto task=f.launch();
        auto view=std::make_shared<View>();f.session.attachSecurityDisable(task,view);f.session.goSecurityDisable(task);
        f.until(task,SecurityDisablePhase::Disable);f.step();f.session.goSecurityDisable(task);
        require(f.session.securityDisable(task)->phase==SecurityDisablePhase::Analyze&&f.session.securityDisable(task)->completed==0,"Go did not restart active work");
        view->visible=false;f.homeConnection();f.step();require(bool(f.session.securityDisable(task)),"Hidden endpoint change retired the task");
        view->visible=true;f.step();require(!f.session.securityDisable(task),"Visible endpoint change retained the task");
        f.connect("128.185.0.8");const auto unsupported=f.launch();f.session.attachSecurityDisable(unsupported,view);
        rejects([&]{f.session.goSecurityDisable(unsupported);});require(!f.session.securityDisable(unsupported),"Adapter mutation silently succeeded");
    }
    {
        Fixture f(root,data,base,font,"reset-go");f.connect();const auto task=f.launch();auto view=std::make_shared<View>();
        f.session.attachSecurityDisable(task,view);view->preflight=[&](const auto &){f.session.reset();};
        rejects([&]{f.session.goSecurityDisable(task);});
        require(!f.session.state()&&!f.session.tasks(),"Go preflight reset resumed the retired session/registry");
    }
    {
        Fixture f(root,data,base,font,"reset-work",3);f.connect();const auto task=f.launch();auto view=std::make_shared<View>();
        f.session.attachSecurityDisable(task,view);f.session.goSecurityDisable(task);f.until(task,SecurityDisablePhase::Disable);
        const std::array<std::size_t,1> indices{0};auto disabled=f.session.prepareSystemDisable({indices,false});f.session.commitSecurity(disabled);
        auto reset=f.session.prepareSecurityReset();f.session.commitSecurity(reset);
        require(f.session.securityComputer()->systems[0].enabled,"Reset did not re-enable the captured target");
        f.until(task,SecurityDisablePhase::Success);
        require(!f.session.securityComputer()->systems[0].enabled&&!f.session.securityComputer()->systems[1].enabled,
            "Same-endpoint reset retired Proxy work or published captured old flags");
    }
    for(const auto name:{"ui","ui-strong","ui-custom","bad-caption"}) {
        const bool custom=std::string_view(name)=="ui-custom",strong=std::string_view(name)=="ui-strong";
        Fixture f(root,data,base,font,name,strong?3:1);f.connect();const auto task=f.launch();ButtonManager buttons;
        bool rejectClose = true;
        std::optional<SecurityDisablePhase> phaseAtClose;
        auto view=makeProgressToolPanel(*renderer, *f.shared, buttons, f.session, task, 0, "hacker-elite:progress-tool-window",
            [](const auto &,const auto &publish){publish();},
            [&](const ContentSet &, TaskWindowAction action) {
                if (action != TaskWindowAction::Close) return false;
                if (!rejectClose) return f.session.tasks()->remove(task, TaskRetirement::Closed);
                phaseAtClose = f.session.securityDisable(task)->phase;
                return false;
            }, [](std::string_view phase) { return phase == "progress-tools"; });
        const auto id=[&](const char *suffix){return controlPrefix()+suffix+" "+std::to_string(task.instance);};
        require(buttons.get(id("title"))->bounds.x==(custom?245:265)&&buttons.get(id("progress"))->bounds.w==0&&buttons.get(id("progress"))->caption==(firewall?"Firewall Disable":"Proxy Disable"),"Native initial Proxy controls differ");
        buttons.activate(id("title"));
        buttons.activate(id("close"));
        view->update(1, true);
        view->update(1, false);
        require(!phaseAtClose && f.session.securityDisable(task)->phase == SecurityDisablePhase::Idle,
                "Blocked controls left a pending command");

        const auto queuedClose = buttons.get(id("close"));
        buttons.activate(id("title"));
        buttons.activate(id("close"));
        const std::shared_ptr<const ContentSet> selection(std::shared_ptr<const ContentSet>{}, f.shared->content.get());
        rejects([&] { view->reload(selection, 1); });
        require(buttons.get(id("close")) == queuedClose, "Reload replaced a control with pending input");
        view->update(1, false);
        const auto expected = custom ? SecurityDisablePhase::Analyze : SecurityDisablePhase::Idle;
        require(phaseAtClose == expected, "Close and Go ran in the wrong order");
        require(f.session.securityDisable(task)->phase == SecurityDisablePhase::Analyze,
                "A rejected Close suppressed Go");
        rejectClose = false;
        f.until(task,SecurityDisablePhase::Disable);
        require(buttons.get(id("progress"))->bounds.w==40,"Analysis bar did not retain the first phase's completed width");
        if(std::string_view(name)=="bad-caption") {
            while(f.session.securityDisable(task)->completed<f.session.securityDisable(task)->required-1)f.step();
            const auto original=f.record();rejects([&]{f.step();});
            require(f.record()==original&&!f.session.securityDisable(task),"Caption failure published flags or retained task");continue;
        }
        const auto terminal=strong||custom?SecurityDisablePhase::Success:SecurityDisablePhase::Failed;
        const auto caption=custom?"Work verified":strong?"Success":"Failed";
        f.until(task, terminal);
        // The direct adapter last observed time 1 when Go was pressed.
        const auto revealEnd = custom ? 1 + std::uint32_t(std::string_view(caption).size()) * 25 : f.now + 1000;
        view->update(revealEnd, false);
        view->draw();
        const auto titleBounds = buttons.get(id("title"))->bounds;
        const SDL_Rect sample{titleBounds.x + 3, titleBounds.y + 3, 1, 1};
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(), &sample),
                                                                         SDL_DestroySurface);
        check(bool(pixels));
        Uint8 r = 0, g = 0, b = 0, a = 0;
        check(SDL_ReadSurfacePixel(pixels.get(), 0, 0, &r, &g, &b, &a));
        require(r == (custom ? 90 : 80) && g == (custom ? 40 : 160) && b == (custom ? 160 : 30),
                "Progress tool drew different icon artwork");
        check(SDL_RenderPresent(renderer.get()));
        require(buttons.get(id("title"))->tooltip == (custom ? "Start checked work" :
                    f.shared->content->catalogs().lookup("en", firewall ? "hacker-elite:firewall-disable.ui.go.tooltip" :
                        "hacker-elite:proxy-disable.ui.go.tooltip").message.text), "Progress tool tooltip differs");
        require(buttons.get(id("progress"))->caption==caption&&buttons.get(id("progress"))->bounds.w==(custom?146:120),"Terminal bar/caption differs");
        buttons.pointer(PointerAction::Move,290,427);buttons.pointer(PointerAction::Down,290,427);buttons.pointer(PointerAction::Up,290,427);
        require(buttons.state(buttons.get(id("progress")))==ButtonState::Normal&&buttons.state(buttons.get(id("border")))==ButtonState::Normal,
            "Passive Proxy bar acquired hover or press feedback");
        buttons.activate(id("title"));view->update(f.now+1001,false);
        require(f.session.securityDisable(task)->phase==SecurityDisablePhase::Analyze&&buttons.get(id("progress"))->caption==caption&&buttons.get(id("progress"))->bounds.w==(custom?146:120),"Go cleared native retained presentation");
        buttons.activate(id("close"));view->update(f.now+1002,false);
        require(!f.session.securityDisable(task)&&buttons.drawing().empty()&&!f.session.securityComputer()->systems[custom?1:0].enabled,"Close restored flags or retained controls/task");
    }
    {
        Fixture f(root,data,base,font,"desktop",3);f.connect();
        Desktop desktop(*renderer,*f.shared,f.session,*f.session.state(),0,Desktop::Entry::Restored);desktop.start(0);
        const auto click=[&](const std::string &id) {
            const auto button=desktop.buttons().get(id);require(bool(button),"Desktop Proxy control missing");
            desktop.draw();check(SDL_RenderPresent(renderer.get()));float x,y;
            check(SDL_RenderCoordinatesToWindow(renderer.get(),button->bounds.x+2.f,button->bounds.y+2.f,&x,&y));
            for(const auto type:{SDL_EVENT_MOUSE_MOTION,SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP}) {
                SDL_Event event{};event.type=type;
                if(type==SDL_EVENT_MOUSE_MOTION){event.motion.windowID=SDL_GetWindowID(window.get());event.motion.x=x;event.motion.y=y;}
                else {event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;event.button.x=x;event.button.y=y;}
                desktop.event(event,++f.now);
            }
            desktop.update(f.now+=100);
            if(const auto error=desktop.takeError())throw std::runtime_error(*error);
        };
        if(desktop.buttons().get("okbutton 0 0 127.0.0.1"))click("okbutton 0 0 127.0.0.1");
        click("hud_software");
        for(unsigned i=0;i<6;++i)desktop.update(f.now+=100);
        click("hud_swmenu 3");
        for(unsigned i=0;i<12;++i)desktop.update(f.now+=100);
        std::string program;
        for(const auto &row:desktop.buttons().drawing())
            if(row.button->id().starts_with("hud_software ")&&row.button->caption.starts_with(rawTitle()))program=row.button->id();
        require(!program.empty(),"Installed Security Disable missing from Software menu");click(program);
        const auto task=f.session.tasks()->first(rawTitle());require(bool(task),"Desktop did not construct Proxy task");
        const auto suffix=" "+std::to_string(task.instance);
        click(controlPrefix()+"title"+suffix);
        require(f.session.securityDisable(task)->phase==SecurityDisablePhase::Analyze,"Desktop Go did not start task");
        desktop.draw();check(SDL_RenderPresent(renderer.get()));
        if(const auto capture=std::getenv("HE_SECURITY_DISABLE_CAPTURE")) {
            std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);
            check(bool(pixels));check(SDL_SaveBMP(pixels.get(),capture));
        }
        click(controlPrefix()+"close"+suffix);
        require(!f.session.securityDisable(task)&&!desktop.buttons().get(controlPrefix()+"title"+suffix),"Desktop Close retained task controls");
    }
    std::cout<<"Selected Proxy phases, partial flags, hidden/endpoint/timer lifetime, rollback, controls and saved effects passed\n";
}
}
#if defined(_WIN32)
int wmain(int argc,wchar_t **argv) {
    SDL_SetMainReady();
#else
int main(int argc,char **argv) {
#endif
    try {
        if(argc<5||argc>7)return 2;
        bool restart=false;
        for(int i=5;i<argc;++i) {
            const auto option=std::filesystem::path(argv[i]).string();
            if(option=="--firewall")firewall=true;
            else if(option=="restart")restart=true;
            else return 2;
        }
        run(argv[1],argv[2],argv[3],argv[4],restart);return 0;
    }
    catch(const std::exception &e){std::cerr<<"Proxy task: "<<e.what()<<'\n';return 1;}
}
