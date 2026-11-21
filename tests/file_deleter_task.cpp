// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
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
struct Commit final : FileDeleterPresentationCommit {
    std::function<void()> operation;
    explicit Commit(std::function<void()> op):operation(std::move(op)) {}
    void publish() noexcept override { operation(); }
};
struct View final : FileDeleterPresentation {
    bool visible=true;
    FileDeleterChange last{};
    std::function<void()> preflight,world;
    bool active() const noexcept override { return visible; }
    std::unique_ptr<FileDeleterPresentationCommit> prepare(const FileDeleterChange &change) override {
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
        if (name=="custom" || name=="provider-error" || name=="bad-caption") args.insert(args.end(),{"--pack",path(root/name)});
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
    for (const auto &name : {"default","custom","replacement","disconnect","stale-target","dropped-target","reset-target","other-selected","other-route","saved-preflight","world-error","changed-world","provider-error","target-error","encryption-change","encryption-preflight"}) {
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
        const auto expectedSelection=std::string_view(name)=="other-selected" ? f.launch() : h;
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
            std::string_view(name)=="provider-error" || std::string_view(name)=="encryption-preflight") {
            rejects([&]{for(unsigned i=0;i<100 && s.fileDeleter(h);++i)f.step();});
            require(!s.fileDeleter(h) && f.remote().atMemory(0) && f.remote().atMemory(8),"Failed publication deleted data or retained its task");
            if (std::string_view(name)=="encryption-preflight") require(f.remote().atMemory(0)->data.encrypted==0,"Stale deletion overwrote a source metadata change");
            if (std::string_view(name)!="changed-world" && std::string_view(name)!="encryption-preflight") require(f.record()==before,"Failed publication changed the world");continue;
        }
        const auto encodes = Debug::sessionRecordEncodes();
        for(unsigned i=0;i<100 && s.fileDeleter(h) && s.fileDeleter(h)->phase!=FileDeleterPhase::Finished;++i)f.step();
        if (std::string_view(name) != "saved-preflight")
            require(Debug::sessionRecordEncodes() == encodes, "Bounded file deletion encoded the session");
        require(s.fileDeleter(h) && s.fileDeleter(h)->phase==FileDeleterPhase::Finished && !f.remote().atMemory(0) && f.remote().atMemory(8) &&
            f.remote().memory().size()==12 && s.tasks()->selected()==expectedSelection,"Deletion lost source identity, bank bounds or last-target selection");
        f.step();require(*s.fileDeleter(h)==FileDeleterState{},"Finished task did not reset on its next tick");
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
    std::cout<<"Checked Deleter binding, hidden/source/disconnect guards, publication and Memory/File Server UI passed\n";
}
}
int main(int argc,char **argv) {
    try {require(argc==7 || argc==8,"Expected root, ICU, base, font, resources, layout and optional resume");
        const auto p=[](const char *s){const std::string_view v(s);return fs::path(std::u8string(v.begin(),v.end()));};
        run(p(argv[1]),p(argv[2]),p(argv[3]),p(argv[4]),p(argv[5]),argv[6],argc==8?argv[7]:"");return 0;
    } catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
