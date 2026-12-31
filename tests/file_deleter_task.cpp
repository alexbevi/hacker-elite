// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "inspection_scenario.h"
#include "debug/session_encoding.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>

using namespace HackerElite;
namespace fs = std::filesystem;
namespace {
void require(bool value, const std::string &why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { require(value,SDL_GetError()); }
template <class F> void rejects(F operation) {
    try { operation(); } catch (...) { return; }
    throw std::runtime_error("Expected File Deleter rejection");
}
std::string path(const fs::path &p) { const auto v=p.u8string(); return {v.begin(),v.end()}; }
auto files(const fs::path &root) {
    std::map<fs::path,std::pair<std::vector<std::uint8_t>,fs::file_time_type>> result;
    for (const auto &e:fs::directory_iterator(root)) if (e.is_regular_file())
        result[e.path().filename()]={Detail::readFile(e.path(),maxSessionRecordBytes),e.last_write_time()};
    return result;
}
struct Commit final : FileToolPresentationCommit {
    std::function<void()> operation;
    explicit Commit(std::function<void()> op):operation(std::move(op)) {}
    void publish() noexcept override { operation(); }
};
struct View final : FileDeleterPresentation {
    bool visible=true;
    FileDeleterChange last{};
    std::function<void()> preflight,world;
    bool active() const noexcept override { return visible; }
    std::unique_ptr<FileToolPresentationCommit> prepare(const FileDeleterChange &change) override {
        if (preflight) preflight();
        return std::make_unique<Commit>([this,change] {last=change;});
    }
    void publishWorld(const SessionState &, const std::function<void()> &publish) override {
        if (world) world(); publish();
    }
};
struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    GameSession session;
    OnboardingProfile profile;
    fs::path home;
    std::uint32_t now=0;
    Fixture(const fs::path &root,const fs::path &icu,const fs::path &base,const fs::path &font,
        const fs::path &resources,std::string layout,std::string name,bool resume=false)
        :home(root/(name+"-profiles")) {
        fs::create_directories(home);
        std::vector<std::string> args{"test","--login",std::move(layout),path(resources),path(icu),path(base),
            "--profiles",path(home),"--fallback",path(font)};
        if (name=="custom" || name=="provider-error" || name=="bad-caption" || name=="defrag-custom" ||
            name=="hold-finished" || name=="unguarded-erase" || name=="reject-remote" || name=="bind-empty" ||
            name=="decline-pickup" || name=="ineligible-pickup" ||
            name=="defrag-early" || name=="defrag-overdue" || name=="defrag-defer-full" ||
            name=="defrag-oversize" || name=="defrag-last-fit-close" || name=="defrag-bad-final" || name=="defrag-bad-view" ||
            name.starts_with("defrag-discard-") || name=="defrag-bad-settlement")
            args.insert(args.end(),{"--pack",path(root/name)});
        if (name.starts_with("deleter-window-")) args.insert(args.end(), {"--pack", path(root / "deleter-window")});
        if (name.starts_with("defrag-window-")) args.insert(args.end(), {"--pack", path(root / "defrag-window")});
        if (name == "defrag-window-full") args.insert(args.end(), {"--pack", path(root / "defrag-start-policy")});
        if (name == "defrag-window-close") args.insert(args.end(), {"--pack", path(root / "defrag-close-policy")});
        std::vector<char *> argv; for(auto &arg:args) argv.push_back(arg.data());
        shared=loadCatalogLogin(argv.size(),argv.data(),1);
        if (resume) require(shared->onboarding->load("Agent",profile).succeeded(),"Cannot reopen deletion checkpoint");
        else {
            profile={{"Agent","deletion-private-marker"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(*shared->content)};
            require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),"Cannot create deletion checkpoint");
            profile.stage=OnboardingProfile::Stage::GatewayConnected;
            auto state=createSession(*shared->content,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
            state.bootComplete=true;state.speed=1;shared->sessions->save(state,*shared->content);
        }
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,{});session.publish(opening,*shared->content);
    }
    void connect(bool connected=true) {
        auto change=session.prepareConnection(connected ? std::vector<std::string>{"127.0.0.1","128.185.0.4"} : std::vector<std::string>{"127.0.0.1"},connected,*shared->content);
        session.commitConnection(change);
        if (connected) { auto login=session.prepareAuthentication("admin","rosebud");require(bool(login),"Test authentication rejected");session.commitAuthentication(*login); }
    }
    FileBank &remote() { return *std::ranges::find(session.state()->hosts,"128.185.0.4",&SessionHost::address)->files; }
    void source() { remote()=FileBank(12);require(remote().insert({"Victim",1,6},0).has_value() && remote().insert({"Retained",1,1},8).has_value(),"Cannot create source files"); }
    TaskHandle launch() {
        auto task=session.runInstalledSoftware("File_Deleter",1,*shared->content,"en");require(bool(task),"Installed File Deleter rejected");return *task;
    }
    SessionFileTarget target() { return session.prepareRemoteFileTarget(FileSelection{remote().atMemory(0)->id,0,FileTargetPosition{15,140,14}}); }
    void step() { session.updateTasks([&]{return now+=100;}); }
    auto record() { return encodeSessionRecord(*session.state(),*shared->content); }
};
void run(const fs::path &root,const fs::path &icu,const fs::path &base,const fs::path &font,
    const fs::path &resources,const std::string &layout,const std::string &resume) {
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit {~Quit(){SDL_Quit();}} quit;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("File Deleter",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto memoryPixels=[&](Desktop &desktop) {
        desktop.draw();
        auto pixels=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(pixels));
        Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(pixels.get(),860,245,&r,&g,&b,&a));
        require(b>g+50,"Memory still paints the deleted file as Data");
        check(SDL_ReadSurfacePixel(pixels.get(),860,275,&r,&g,&b,&a));
        require(g>b+15,"Memory omitted the retained neighboring Data");
    };
    if (!resume.empty()) {
        Fixture f(root,icu,base,font,resources,layout,resume,true);
        require(f.record()==Detail::readFile(root/(resume+".expected"),maxSessionRecordBytes) && f.session.tasks()->snapshot().empty() &&
            !f.session.state()->gateway.files.atMemory(0) && f.session.state()->gateway.files.atMemory(3),"Fresh process lost deletion or restored a task");
        const auto before=f.record();const auto disk=files(f.home);
        Desktop desktop(*renderer,*f.shared,f.session,*f.session.state(),0,Desktop::Entry::Restored);desktop.start(0);desktop.update(0);
        desktop.buttons().activate("hud_memory");SDL_Event e{};e.type=SDL_EVENT_USER;desktop.event(e,1);desktop.update(2);
        require(bool(desktop.buttons().get("memory_block 0")),"Restored Memory failed to open");memoryPixels(desktop);
        require(f.record()==before && files(f.home)==disk,"Restored deletion UI wrote or changed the world");
        std::cout<<resume<<" deletion and Memory UI survived a fresh process without a task\n";return;
    }
    {
        Fixture f(root, icu, base, font, resources, layout, "reject-remote");
        f.connect();
        f.source();
        auto &session = f.session;
        auto &local = session.state()->gateway.files;
        require(local.insert({"Local victim", 1, 2}, 0).has_value(), "Missing local target");
        const auto task = f.launch();
        auto view = std::make_shared<View>();
        session.attachFileDeleter(task, view);
        const auto before = f.record();
        auto remote = f.target();
        session.commitFileTarget(remote);
        require(*session.fileDeleter(task) == FileDeleterState{} && !view->last.target &&
                    !session.tasks()->selected() && session.tasks()->isLastTarget(task) && f.record() == before,
                "Ignoring a remote target changed the source or skipped target completion");
        session.tasks()->select(task);
        auto accepted = session.prepareGatewayFileTarget(FileSelection{local.atMemory(0)->id, 0, FileTargetPosition{15, 140, 14}});
        session.commitFileTarget(accepted);
        require(view->last.target && session.fileDeleter(task)->required == 18 && f.record() == before,
                "Replacement did not accept the local target with its selected work cost");
    }
    {
        Fixture f(root, icu, base, font, resources, layout, "bind-empty");
        f.connect();
        f.source();
        auto &session = f.session;
        const auto task = f.launch();
        const auto before = f.record();
        rejects([&] { (void)session.prepareRemoteFileTarget(FileSelection{std::nullopt, 6, {}}); });
        require(!session.fileDeleter(task) && f.record() == before,
                "Invalid binding retained the task or changed the captured bank");
    }
    for (const auto &name : {"default", "custom", "replacement", "disconnect", "stale-target", "dropped-target",
                             "reset-target", "other-selected", "other-route", "saved-preflight", "world-error",
                             "changed-world", "provider-error", "hold-finished", "unguarded-erase", "decline-pickup",
                             "ineligible-pickup", "target-error", "encryption-change", "encryption-preflight"}) {
        Fixture f(root,icu,base,font,resources,layout,name);f.connect();f.source();
        auto &s=f.session;const auto h=f.launch();auto view=std::make_shared<View>();s.attachFileDeleter(h,view);
        if (std::string_view(name)=="encryption-change" || std::string_view(name)=="encryption-preflight")
            f.remote().setEncryption(f.remote().atMemory(0)->id,3);
        const auto before=f.record();auto command=f.target();
        if (std::string_view(name)=="dropped-target") {
            {auto dropped=std::move(command);}
            require(*s.fileDeleter(h)==FileDeleterState{} && s.tasks()->selected()==h && f.record()==before,
                "Dropped target published its binding or consumed selection");continue;
        }
        if (std::string_view(name)=="reset-target") {
            const auto disk=files(f.home);s.reset();rejects([&]{s.commitFileTarget(command);});
            require(!s.fileDeleter(h) && files(f.home)==disk,"Reset retained a target or wrote a file deletion");continue;
        }
        if (std::string_view(name)=="stale-target") {
            f.connect(false);rejects([&]{s.commitFileTarget(command);});
            require(s.fileDeleter(h) && *s.fileDeleter(h)==FileDeleterState{},"Stale target bound a source");continue;
        }
        s.commitFileTarget(command);
        auto expectedSelection = h;
        if (std::string_view(name) == "other-selected" || std::string_view(name) == "ineligible-pickup")
            expectedSelection = f.launch();
        if (std::string_view(name) == "decline-pickup")
            expectedSelection = {};
        require(view->last.target && view->last.target->x==15 && view->last.target->y==155 &&
            s.fileDeleter(h)->required==(std::string_view(name)=="custom" ? 13 : 54) && f.record()==before,"Binding cost/position changed world");
        view->visible=false;f.step();require(s.fileDeleter(h)->phase==FileDeleterPhase::Target,"Hidden task advanced phase");
        view->visible=true;f.step();require(s.fileDeleter(h)->phase==FileDeleterPhase::Deleting && !s.fileDeleter(h)->completed,"First tick consumed work");
        if (std::string_view(name)=="other-route") {
            auto route=s.prepareConnection({"127.0.0.1","128.185.0.8"},true,*f.shared->content);s.commitConnection(route);
        }
        if (std::string_view(name)=="saved-preflight") view->world=[&]{s.save(*f.shared->sessions,*f.shared->content);};
        if (std::string_view(name)=="encryption-change") f.remote().setEncryption(f.remote().atMemory(0)->id,0);
        if (std::string_view(name)=="encryption-preflight") view->world=[&]{f.remote().setEncryption(f.remote().atMemory(0)->id,0);};
        if (std::string_view(name)=="replacement") {
            const auto old=f.remote().atMemory(0)->id;f.remote().erase(old);f.remote().insert({"Victim",1,6},0);
            const auto replaced=f.record();f.step();require(!s.fileDeleter(h) && f.record()==replaced,"Task deleted a replacement");continue;
        }
        if (std::string_view(name)=="disconnect") {
            f.connect(false);const auto disconnected=f.record();f.step();require(!s.fileDeleter(h) && f.record()==disconnected,"Disconnected task deleted data");continue;
        }
        if (std::string_view(name)=="target-error") {
            view->preflight=[] {throw std::runtime_error("Synthetic presentation failure");};
            rejects([&]{f.step();});require(!s.fileDeleter(h) && f.record()==before,"Failed presentation advanced/deleted data");continue;
        }
        if (std::string_view(name)=="world-error") view->world=[] {throw std::runtime_error("Synthetic bank-view failure");};
        if (std::string_view(name)=="changed-world") view->world=[&]{s.state()->age+=1;};
        if (std::string_view(name)=="world-error" || std::string_view(name)=="changed-world" ||
            std::string_view(name)=="provider-error" || std::string_view(name)=="encryption-preflight" ||
            std::string_view(name)=="unguarded-erase" || std::string_view(name) == "ineligible-pickup") {
            rejects([&]{for(unsigned i=0;i<100 && s.fileDeleter(h);++i)f.step();});
            require(!s.fileDeleter(h) && f.remote().atMemory(0) && f.remote().atMemory(8),"Failed publication deleted data or retained its task");
            if (std::string_view(name) == "ineligible-pickup") {
                require(s.tasks()->selected() == expectedSelection && view->last.after.phase == FileDeleterPhase::Deleting,
                        "An invalid pickup displaced selection or published a finished view");
            }
            if (std::string_view(name)=="encryption-preflight") require(f.remote().atMemory(0)->data.encrypted==0,"Stale deletion overwrote a source metadata change");
            if (std::string_view(name)!="changed-world" && std::string_view(name)!="encryption-preflight") require(f.record()==before,"Failed publication changed the world");continue;
        }
        const auto encodes = Debug::sessionRecordEncodes();
        for(unsigned i=0;i<100 && s.fileDeleter(h) && s.fileDeleter(h)->phase!=FileDeleterPhase::Finished;++i)f.step();
        if (std::string_view(name) != "saved-preflight")
            require(Debug::sessionRecordEncodes() == encodes, "Bounded file deletion encoded the session");
        require(s.fileDeleter(h) && s.fileDeleter(h)->phase==FileDeleterPhase::Finished && !f.remote().atMemory(0) && f.remote().atMemory(8) &&
            f.remote().memory().size()==12 && s.tasks()->selected()==expectedSelection,"Deletion lost source identity, bank bounds or last-target selection");
        if (std::string_view(name) == "hold-finished") {
            const auto finished = *s.fileDeleter(h);
            const auto after = f.record();
            f.step();
            require(s.fileDeleter(h) && *s.fileDeleter(h) == finished && f.record() == after,
                    "Replacement did not retain Finished state and the completed bank");
        } else {
            f.step();
            require(*s.fileDeleter(h) == FileDeleterState{}, "Finished task did not reset on its next tick");
            if (std::string_view(name) == "decline-pickup")
                require(!s.tasks()->selected() && !view->last.pickup, "Replacement requested pickup during reset");
        }
    }
    for (const auto &name : {"default","custom","bad-caption","close","late-target"}) {
        // Separate UI checkpoints from the headless fixtures above.
        if (std::string_view(name)!="bad-caption") fs::remove_all(root/(std::string(name)+"-profiles"));
        Fixture f(root,icu,base,font,resources,layout,name);
        auto &s=f.session;require(s.state()->gateway.files.insert({"Local victim",1,3},0).has_value() &&
            s.state()->gateway.files.insert({"Retained",1,1},3).has_value(),"Cannot place local deletion files");
        s.save(*f.shared->sessions,*f.shared->content);
        const auto disk=files(f.home);
        {
            Desktop desktop(*renderer,*f.shared,s,*s.state(),0,Desktop::Entry::Restored);desktop.start(0);
            std::uint32_t now=0;
            const auto advance=[&](unsigned ms){desktop.update(now+=ms);desktop.draw();check(SDL_RenderPresent(renderer.get()));};
            const auto click=[&](std::string_view id){auto b=desktop.buttons().get(id);require(bool(b),"Missing "+std::string(id)+": "+desktop.takeError().value_or("none"));
                float x,y;check(SDL_RenderCoordinatesToWindow(renderer.get(),b->bounds.x+1.f,b->bounds.y+1.f,&x,&y));
                SDL_Event e{};e.type=SDL_EVENT_MOUSE_MOTION;e.motion.windowID=SDL_GetWindowID(window.get());e.motion.x=x;e.motion.y=y;desktop.event(e,++now);
                e={};e.type=SDL_EVENT_MOUSE_BUTTON_UP;e.button.windowID=SDL_GetWindowID(window.get());e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;desktop.event(e,++now);};
            advance(0);click("hud_software");advance(600);click("hud_swmenu 1");advance(500);click("hud_software 1");
            const auto h=s.tasks()->first("File_Deleter");require(bool(h),"HUD failed to launch File Deleter");
            const auto progress="filedeleter_progress "+std::to_string(h.instance);
            require(desktop.buttons().get(progress)->caption=="Select target","Initial deletion caption differs");
            click("hud_memory");advance(1);
            if(std::string_view(name)=="late-target") now+=5000;
            click("memory_block 0");
            if(std::string_view(name)=="late-target") {
                const auto title=desktop.buttons().get("filedeleter_title "+std::to_string(h.instance));
                const auto y=title->bounds.y;s.state()->speed=0;advance(500);
                require(title->bounds.y>y && title->bounds.y<248,"Target movement used an old frame time instead of its input time");
                const auto bar = desktop.buttons().get(progress);
                const auto close = desktop.buttons().get("filedeleter_close " + std::to_string(h.instance));
                require(bar && close && bar->bounds.y == title->bounds.y + 1 && close->bounds.y == title->bounds.y + 1,
                        "Default Deleter lost its moved progress or close inset");
                s.state()->speed=1;
            }
            const auto before=f.record();
            if(std::string_view(name)=="close") {
                SDL_Event drop{};drop.type=SDL_EVENT_MOUSE_BUTTON_UP;drop.button.windowID=SDL_GetWindowID(window.get());drop.button.button=SDL_BUTTON_RIGHT;desktop.event(drop,++now);
                click("filedeleter_close "+std::to_string(h.instance));advance(1000);
                require(!s.fileDeleter(h) && f.record()==before && !desktop.buttons().get(progress),"Close did not cancel pending deletion");continue;
            }
            for(unsigned i=0;i<100 && s.fileDeleter(h) && s.fileDeleter(h)->phase!=FileDeleterPhase::Finished;++i) advance(100);
            if(std::string_view(name)=="bad-caption") {
                require(!s.fileDeleter(h) && f.record()==before && desktop.takeError() && !desktop.buttons().get(progress),"Failed finished caption published deletion");continue;
            }
            require(s.fileDeleter(h) && s.fileDeleter(h)->phase==FileDeleterPhase::Finished &&
                !s.state()->gateway.files.atMemory(0) && s.state()->gateway.files.atMemory(3) &&
                desktop.buttons().get(progress) && !desktop.messages().visible(),"Live Memory deletion failed");
            memoryPixels(desktop);
            auto pixels=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(pixels));
            check(SDL_SaveBMP(pixels.get(),path(fs::temp_directory_path()/(std::string("hacker-elite-deletion-")+name+".bmp")).c_str()));
            advance(100);require(*s.fileDeleter(h)==FileDeleterState{},"UI reset did not retain task");
            SDL_Event drop{};drop.type=SDL_EVENT_MOUSE_BUTTON_UP;drop.button.windowID=SDL_GetWindowID(window.get());drop.button.button=SDL_BUTTON_RIGHT;desktop.event(drop,++now);
            click("filedeleter_close "+std::to_string(h.instance));
            require(!s.fileDeleter(h) && !desktop.buttons().get(progress) && files(f.home)==disk,"Close retained task or implicitly saved deletion");
        }
        s.save(*f.shared->sessions,*f.shared->content);const auto record=f.record();
        std::ofstream output(root/(std::string(name)+".expected"),std::ios::binary);output.write(reinterpret_cast<const char *>(record.data()),record.size());
    }
    for (const bool cancel : {false, true}) {
        Fixture f(root, icu, base, font, resources, layout, cancel ? "deleter-window-cancel" : "deleter-window-finish");
        f.shared->developmentPacks = {base, root / "deleter-window"};
        auto &session = f.session;
        auto &state = *session.state();
        require(state.gateway.files.insert({"Fixture target", 1, 3}, 0).has_value() &&
                    state.gateway.files.insert({"Fixture neighbor", 1, 1}, 3).has_value(),
                "Cannot prepare the replacement window's Memory targets");
        const auto before = state.gateway.files;
        const auto disk = files(f.home);
        const auto task = f.launch();
        session.tasks()->deselect();
        Desktop desktop(*renderer, *f.shared, session, state, 0, Desktop::Entry::Restored);
        desktop.start(0);
        desktop.update(0);
        const Test::InspectionScenario scenario(*renderer, *window, root, "file_deleter.lua");
        using enum ScriptKind;
        scenario(cancel ? "cancel" : "finish", desktop, *f.shared, 0, {
            {"selected", {}, Boolean, [&](auto) { return session.tasks()->selected() == task; }},
            {"deleting", {}, Boolean, [&](auto) {
                const auto *work = session.fileDeleter(task);
                return work && work->phase == FileDeleterPhase::Deleting;
            }},
            {"finished", {}, Boolean, [&](auto) {
                const auto *work = session.fileDeleter(task);
                return work && work->phase == FileDeleterPhase::Finished;
            }},
        });
        require(!session.fileDeleter(task) && !desktop.takeError() && files(f.home) == disk,
                "Replacement File Deleter window retained the task, raised an error or saved implicitly");
        if (cancel) {
            require(state.gateway.files == before, "Replacement close deleted the pending target");
        } else {
            auto expected = before;
            expected.erase(expected.atMemory(0)->id);
            require(state.gateway.files == expected, "Replacement window changed more than its selected file");
        }
    }
    for (const auto name : {"remote-ui","remote-preflight"}) {
        Fixture f(root,icu,base,font,resources,layout,name);f.source();
        f.session.state()->codes.push_back({"128.185.0.4","CODE:'rosebud'"});
        const bool failure=std::string_view(name)=="remote-preflight";
        if (failure) {
            f.remote()=FileBank(17);f.remote().insert({"Victim",1,1},0);
            for(int i=2;i<15;++i)f.remote().insert({"Retained"+std::to_string(i),1,1},i);
            f.remote().insert({"\xf4\x8f\xbf\xbf",1,1},15);
        }
        auto &s=f.session;
        Desktop desktop(*renderer,*f.shared,s,*s.state(),0,Desktop::Entry::Restored);desktop.start(0);
        std::uint32_t now=0;
        const auto advance=[&](unsigned ms){desktop.update(now+=ms);desktop.draw();check(SDL_RenderPresent(renderer.get()));};
        const auto click=[&](std::string_view id){auto b=desktop.buttons().get(id);require(bool(b),"Missing remote "+std::string(id)+": "+desktop.takeError().value_or("none"));
            float x,y;check(SDL_RenderCoordinatesToWindow(renderer.get(),b->bounds.x+1.f,b->bounds.y+1.f,&x,&y));
            SDL_Event e{};e.type=SDL_EVENT_MOUSE_MOTION;e.motion.windowID=SDL_GetWindowID(window.get());e.motion.x=x;e.motion.y=y;desktop.event(e,++now);
            e={};e.type=SDL_EVENT_MOUSE_BUTTON_UP;e.button.windowID=SDL_GetWindowID(window.get());e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;desktop.event(e,++now);};
        click("okbutton 0 0 127.0.0.1");advance(1000);
        const auto link=std::ranges::find(s.state()->links,"128.185.0.4");
        click("linksscreen_link "+std::to_string(link-s.state()->links.begin()));
        for(unsigned i=0;i<15 && desktop.buttons().get("dialler.number");++i)advance(110);
        advance(1000);click("messagescreen_click 1 128.185.0.4");advance(1000);
        click("useridscreen_code 0");advance(5000);click("useridscreen_proceed");advance(1500);
        click("menuscreentext 0 4 128.185.0.4");advance(1000);
        click("hud_software");advance(600);click("hud_swmenu 1");advance(500);click("hud_software 1");
        const auto h=s.tasks()->first("File_Deleter");require(bool(h),"Remote HUD launch failed");
        const auto row=desktop.buttons().get("fileserverscreen_file 0");
        click("fileserverscreen_file 0");const auto before=f.record();
        for(unsigned i=0;i<100 && s.fileDeleter(h) && s.fileDeleter(h)->phase!=FileDeleterPhase::Finished;++i)advance(100);
        if (failure) advance(1);
        if (failure) require(!s.fileDeleter(h) && f.record()==before && desktop.messages().visible() &&
            desktop.buttons().contains(row),"Failed File Server row preflight published deletion or replaced its rows");
        else require(s.fileDeleter(h) && s.fileDeleter(h)->phase==FileDeleterPhase::Finished &&
            !f.remote().atMemory(0) && f.remote().atMemory(8) &&
            desktop.buttons().get("fileserverscreen_file 0")->caption.starts_with("Free space"),"Remote deletion did not publish its File Server rows");
    }
    const Test::InspectionScenario defrag(*renderer, *window, root, "defrag.lua");
    for (const std::string name : {"defrag-full", "defrag-close", "defrag-stale", "defrag-custom",
                                   "defrag-window-full", "defrag-window-close", "defrag-early", "defrag-overdue",
                                   "defrag-release-order",
                                   "defrag-defer-full", "defrag-oversize", "defrag-last-fit-close", "defrag-bad-final",
                                   "defrag-discard-full", "defrag-discard-close", "defrag-bad-settlement", "defrag-bad-view"}) {
        Fixture f(root, icu, base, font, resources, layout, name);
        const bool replacement = name.starts_with("defrag-window-");
        if (replacement) f.shared->developmentPacks = {base, root / "defrag-window"};
        if (name == "defrag-window-full") f.shared->developmentPacks.push_back(root / "defrag-start-policy");
        auto &session = f.session;
        auto &gateway = session.state()->gateway;
        gateway.memory = 9;
        gateway.files = FileBank(9);
        const auto tool = gateway.files.insert({"Defrag", 2, 1, 0, 0, 1.f, 1}, 7);
        const auto second = gateway.files.insert({"Second", 1, 2, 1, 0, 1.f}, 4);
        const bool lastFit = name == "defrag-last-fit-close";
        const auto first = gateway.files.insert({"First", 1, lastFit ? 1 : 2, 0, 2, 1.f},
                                                name == "defrag-oversize" ? 0 : 1);
        const auto metadata = gateway.files.insert({"Zero size", 1, 0}, 0);
        require(tool && second && first && metadata && !gateway.files.findPlacement({"Large", 1, 4}),
                "Invalid fragmented gateway fixture");
        const auto original = gateway.files;
        Desktop desktop(*renderer, *f.shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        auto now = defrag("launch", desktop, *f.shared, 0);
        const auto task = session.tasks()->first("Defrag");
        require(bool(task), "Software launcher did not start installed Defrag");
        if (name == "defrag-full") {
            now = defrag("paused_start", desktop, *f.shared, now, {
                {"set_speed", {ScriptKind::Integer}, ScriptKind::Nil, [&](auto args) -> ScriptValue {
                    session.state()->speed = Test::Scenario::number(args[0]);
                    return {};
                }},
            });
        }
        if (name == "defrag-release-order") {
            defrag("close_priority", desktop, *f.shared, now);
            require(!session.hasDefragTask(task) && gateway.files == original,
                    "Closing without a scan changed the live file bank or retained the task");
            continue;
        }
        if (name == "defrag-window-full") {
            now = defrag("deny_start_and_reload", desktop, *f.shared, now);
            now = defrag("start_after_queued_close", desktop, *f.shared, now);
        } else {
            now = defrag(replacement || name == "defrag-bad-view" ? "start" : "start_default", desktop, *f.shared, now);
        }
        require(gateway.files == original, "Starting compaction changed live files");
        if (name == "defrag-stale") {
            require(gateway.files.insert({"New file", 1, 1}, 0).has_value(), "Cannot mutate compaction fixture");
            const auto changed = gateway.files;
            defrag("close_window", desktop, *f.shared, now);
            require(gateway.files == changed && !session.hasDefragTask(task) && desktop.takeError(),
                    "Stale compaction overwrote newer file edits");
            continue;
        }
        if (name == "defrag-overdue" || name == "defrag-oversize" || name == "defrag-bad-final" || name == "defrag-bad-settlement" ||
            name == "defrag-bad-view") {
            for (int i = 0; i < 120 && session.hasDefragTask(task); ++i)
                desktop.update(now += 100);
            const auto error = desktop.takeError();
            const auto expected = name == "defrag-bad-view" ? "Unknown file tool work caption recipe" :
                                  name == "defrag-overdue" ? "Invalid gateway compaction completion" :
                                  name == "defrag-oversize" ? "Invalid gateway compaction placement" :
                                  name == "defrag-bad-settlement" ? "Invalid gateway compaction settlement" :
                                                               "Invalid gateway compaction final placement";
            require(!session.hasDefragTask(task) && gateway.files == original && error &&
                        error->find(expected) != std::string::npos,
                    "Invalid compaction continued or published its private bank");
            continue;
        }
        if (replacement || name.ends_with("-close")) {
            now = defrag(replacement ? "partial_replacement" : "partial_default", desktop, *f.shared, now);
            require(gateway.files == original, "Compaction published in-transit files");
            if (name == "defrag-window-close") {
                now = defrag("keep_running", desktop, *f.shared, now, {
                    {"original_bank", {}, ScriptKind::Boolean, [&](auto) { return gateway.files == original; }},
                });
            }
            if (replacement) now = defrag("reload", desktop, *f.shared, now);
        }
        if (name.ends_with("-close")) {
            session.save(*f.shared->sessions, *f.shared->content);
            const auto inProgress = f.shared->sessions->load(f.profile, *f.shared->content);
            require(inProgress && inProgress->state.gateway.files == original,
                    "Save exposed a private compaction layout");
            defrag("close_window", desktop, *f.shared, now);
        } else {
            const auto finish = replacement ? "finish_replacement" : name == "defrag-early" ? "finish_early" : "finish_default";
            defrag(finish, desktop, *f.shared, now);
        }
        require(!session.hasDefragTask(task) && gateway.files.entries() == original.entries() &&
                    gateway.files.nextId() == original.nextId() && gateway.files.formatted() == original.formatted(),
                "Compaction changed file IDs, metadata, format or lifetime");
        const bool full = name.ends_with("-full");
        const auto *placedFirst = gateway.files.atMemory(lastFit ? 8 : 0);
        const auto *placedSecond = gateway.files.atMemory(full ? 2 : 4);
        const auto *placedTool = gateway.files.atMemory(full ? 4 : 7);
        if (name.starts_with("defrag-discard-")) {
            require(gateway.files == original && !desktop.takeError(), "Defrag did not discard its private layout");
        } else require(placedFirst && placedFirst->id == *first && placedSecond && placedSecond->id == *second &&
                    placedTool && placedTool->id == *tool &&
                    gateway.files.findPlacement({"Large", 1, 4}).has_value() == (full || lastFit),
                "Compaction did not produce the expected stable partial or full layout");
        session.save(*f.shared->sessions, *f.shared->content);
        const auto restored = f.shared->sessions->load(f.profile, *f.shared->content);
        require(restored && restored->state.gateway.files == gateway.files,
                "Save reload changed the compacted layout or file identities");
    }
    std::cout<<"Checked Deleter publication and guards, and Defrag launch, placement and save reload\n";
}
}
int main(int argc,char **argv) {
    try {require(argc==7 || argc==8,"Expected root, ICU, base, font, resources, layout and optional resume");
        const auto p=[](const char *s){const std::string_view v(s);return fs::path(std::u8string(v.begin(),v.end()));};
        run(p(argv[1]),p(argv[2]),p(argv[3]),p(argv[4]),p(argv[5]),argv[6],argc==8?argv[7]:"");return 0;
    } catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
