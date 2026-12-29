// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "debug/log.h"
#include "debug/session_encoding.h"
#include "game/session_creation.h"
#include "inspection_scenario.h"
#include "ui/file_tool_window.h"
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
    throw std::runtime_error("Expected Decrypter rejection");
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
struct View final : DecrypterPresentation {
    bool visible=true;
    DecrypterChange last{};
    std::function<void()> preflight,world;
    bool active() const noexcept override { return visible; }
    std::unique_ptr<FileToolPresentationCommit> prepare(const DecrypterChange &change) override {
        if (preflight) preflight();
        return std::make_unique<Commit>([this,change] {last=change;});
    }
    void publishFileBank(std::optional<std::string_view>, const FileBank &, const std::function<void()> &publish) override {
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
        if (name == "custom" || name == "late-error" || name == "bad-caption" ||
            name == "decline-pickup" || name == "unguarded-finish")
            args.insert(args.end(), {"--pack", path(root / name)});
        std::vector<char *> argv; for(auto &arg:args) argv.push_back(arg.data());
        shared=loadCatalogLogin(argv.size(),argv.data(),1);
        if (resume) require(shared->onboarding->load("Agent",profile).succeeded(),"Cannot reopen decryption checkpoint");
        else {
            profile={{"Agent","decryption-private-marker"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(*shared->content)};
            require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),"Cannot create decryption checkpoint");
            profile.stage=OnboardingProfile::Stage::GatewayConnected;
            auto state=createSession(*shared->content,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
            state.bootComplete=true;state.speed=1;shared->sessions->save(state,*shared->content);
        }
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,{});session.publish(opening,*shared->content);
        const float version=(name=="weak" || name=="custom") ? 1.f : 3.f;
        if (!resume) require(session.state()->gateway.files.insert({"Decrypter",2,2,0,0,version,4},21).has_value(),"Cannot install Decrypter");
    }
    void connect(bool connected=true) {
        auto change=session.prepareConnection(connected ? std::vector<std::string>{"127.0.0.1","128.185.0.4"} : std::vector<std::string>{"127.0.0.1"},connected,*shared->content);
        session.commitConnection(change);
        if (connected) { auto login=session.prepareAuthentication("admin","rosebud");require(bool(login),"Test authentication rejected");session.commitAuthentication(*login); }
    }
    FileBank &remote() { return *std::ranges::find(session.state()->hosts,"128.185.0.4",&SessionHost::address)->files; }
    void source() { remote()=FileBank(12);require(remote().insert({"Victim",1,6,3},0).has_value() && remote().insert({"Retained",1,1},8).has_value(),"Cannot create source files"); }
    TaskHandle launch() {
        auto task=session.runInstalledSoftware("Decrypter",session.state()->gateway.files.atMemory(21)->data.version,*shared->content,"en");require(bool(task),"Installed Decrypter rejected");return *task;
    }
    SessionFileTarget target() { return session.prepareRemoteFileTarget(FileSelection{remote().atMemory(0)->id,0,FileTargetPosition{15,140,14}}); }
    void step() { session.updateTasks([&]{return now+=100;}); }
    auto record() { return encodeSessionRecord(*session.state(),*shared->content); }
};
void run(const fs::path &root,const fs::path &icu,const fs::path &base,const fs::path &font,
    const fs::path &resources,const std::string &layout,const std::string &resume) {
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit {~Quit(){SDL_Quit();}} quit;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Decrypter",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    if (!resume.empty()) {
        Fixture f(root,icu,base,font,resources,layout,resume,true);
        require(f.record()==Detail::readFile(root/(resume+".expected"),maxSessionRecordBytes) &&
            f.session.tasks()->snapshot().empty() && !f.session.state()->gateway.files.atMemory(0)->data.encrypted,
            "Fresh process lost encryption state or restored a task");
        const auto before=f.record();const auto disk=files(f.home);
        Desktop desktop(*renderer,*f.shared,f.session,*f.session.state(),0,Desktop::Entry::Restored);desktop.start(0);desktop.update(0);
        desktop.buttons().activate("hud_memory");SDL_Event event{};event.type=SDL_EVENT_USER;desktop.event(event,1);desktop.update(2);desktop.draw();
        require(desktop.buttons().get("memory_block 0") && f.record()==before && files(f.home)==disk,
            "Restored Memory wrote or changed the decryption checkpoint");
        std::cout<<resume<<" encryption state and Memory survived a fresh process\n";return;
    }
    for (const auto name : {"default","custom","weak","plain","missing","replacement","disconnect","other-route",
                           "other-selected","dropped-target","stale-target","reset-target","world-error",
                           "changed-world","changed-source","changed-bank","saved-preflight","late-error","caption-error",
                           "live-level","cancel-preflight","decline-pickup","unguarded-finish"}) {
        Fixture f(root,icu,base,font,resources,layout,name);f.connect();f.source();
        auto &s=f.session;const auto h=f.launch();auto view=std::make_shared<View>();s.attachDecrypter(h,view);
        if (std::string_view(name)=="plain") f.remote().setEncryption(f.remote().atMemory(0)->id,0);
        const auto before=f.record();const auto source=*f.remote().atMemory(0);const auto bank=f.remote();
        auto command=f.target();
        if (std::string_view(name)=="dropped-target") {
            {auto dropped=std::move(command);}
            require(*s.decrypter(h)==DecrypterState{} && s.tasks()->selected()==h && f.record()==before,"Dropped target bound data");continue;
        }
        if (std::string_view(name)=="reset-target") {
            s.reset();rejects([&]{s.commitFileTarget(command);});require(!s.decrypter(h),"Reset retained task");continue;
        }
        if (std::string_view(name)=="stale-target") {
            f.connect(false);rejects([&]{s.commitFileTarget(command);});require(*s.decrypter(h)==DecrypterState{},"Stale target bound data");continue;
        }
        s.commitFileTarget(command);
        auto expectedSelection = h;
        if (std::string_view(name) == "other-selected") expectedSelection = f.launch();
        if (std::string_view(name) == "decline-pickup") expectedSelection = {};
        require(view->last.target && view->last.target->x==15 && view->last.target->y==155 &&
            s.decrypter(h)->required==(std::string_view(name)=="custom" ? 18 : std::string_view(name)=="late-error" ? 90 : 540) && f.record()==before,
            std::string(name)+" binding differs: required="+std::to_string(s.decrypter(h)->required));
        view->visible=false;f.step();require(s.decrypter(h)->phase==DecrypterPhase::Target,"Hidden task advanced");
        view->visible=true;f.step();require(s.decrypter(h)->phase==DecrypterPhase::Decrypting && !s.decrypter(h)->completed,"First tick spent work");
        if (std::string_view(name) == "default") {
            const auto working = *s.decrypter(h);
            s.tasks()->select(h);
            auto repeated = f.target();
            s.commitFileTarget(repeated);
            require(*s.decrypter(h) == working, "Repeated target changed active decryption");
        }
        if (std::string_view(name)=="other-route") {
            auto route=s.prepareConnection({"127.0.0.1","128.185.0.8"},true,*f.shared->content);s.commitConnection(route);
        }
        if (std::string_view(name)=="missing" || std::string_view(name)=="replacement") {
            f.remote().erase(source.id);
            if (std::string_view(name)=="replacement") f.remote().insert(source.data,0);
            const auto changed=f.record();f.step();
            require(s.decrypter(h)->phase==DecrypterPhase::Finished && s.decrypter(h)->outcome==DecryptionOutcome::Failed &&
                view->last.sourceMissing && f.record()==changed,"Missing/replacement source inherited decryption");
            f.step();require(*s.decrypter(h)==DecrypterState{},"Missing source did not reset");continue;
        }
        if (std::string_view(name)=="disconnect") {
            f.connect(false);const auto changed=f.record();f.step();require(!s.decrypter(h) && f.record()==changed,"Disconnect published decryption");continue;
        }
        if (std::string_view(name)=="caption-error") view->preflight=[]{throw std::runtime_error("Synthetic caption failure");};
        if (std::string_view(name)=="world-error") view->world=[]{throw std::runtime_error("Synthetic bank-view failure");};
        const auto age = s.state()->age;
        auto *const bankAddress = &f.remote();
        if (std::string_view(name)=="changed-world") view->world=[&]{++s.state()->age;};
        if (std::string_view(name)=="changed-bank")
            view->world=[&]{require(f.remote().setEncryption(f.remote().atMemory(8)->id, 4), "Could not change another file");};
        if (std::string_view(name)=="changed-source") view->world=[&]{f.remote().setEncryption(source.id,7);};
        if (std::string_view(name)=="saved-preflight") view->world=[&]{s.save(*f.shared->sessions,*f.shared->content);};
        if (std::string_view(name)=="cancel-preflight") view->world=[&]{s.tasks()->remove(h);};
        if (std::string_view(name)=="live-level") {
            // A second task may transform the same identity between dispatches.
            f.remote().setEncryption(source.id,7);
        }
        if (std::string_view(name)=="world-error" || std::string_view(name)=="changed-bank" ||
            std::string_view(name)=="changed-source" || std::string_view(name)=="caption-error" ||
            std::string_view(name)=="late-error" || std::string_view(name)=="cancel-preflight" ||
            std::string_view(name) == "unguarded-finish") {
            rejects([&]{for(unsigned i=0;i<200 && s.decrypter(h);++i)f.step();});
            require(!s.decrypter(h) && f.remote().atMemory(0)->data.encrypted==
                (std::string_view(name)=="changed-source" ? 7 : 3),"Failed publication changed encryption or retained task");
            if (std::string_view(name) == "changed-bank")
                require(f.remote().atMemory(8)->data.encrypted == 4, "Stale Decrypter lost a change to the same bank");
            if (std::string_view(name)!="changed-source" && std::string_view(name)!="changed-bank")
                require(f.record()==before,"Failed publication changed world");
            continue;
        }
        const auto encodes = Debug::sessionRecordEncodes();
        for(unsigned i=0;i<200 && s.decrypter(h)->phase!=DecrypterPhase::Finished;++i)f.step();
        if (std::string_view(name) != "saved-preflight")
            require(Debug::sessionRecordEncodes() == encodes, "Decrypter work encoded a session record");
        const bool weak=std::string_view(name)=="weak" || std::string_view(name)=="live-level";
        require(s.decrypter(h)->phase==DecrypterPhase::Finished && s.decrypter(h)->outcome==
            (weak ? DecryptionOutcome::Failed : DecryptionOutcome::Decrypted) && s.tasks()->selected()==expectedSelection,
            "Decryption outcome or last-target selection differs");
        auto expected=bank;expected.setEncryption(source.id,std::string_view(name)=="live-level" ? 7 : weak ? 3 : 0);
        require(&f.remote() == bankAddress && f.remote() == expected,
                "Decryption changed bank address, identity, placement or unrelated metadata");
        if (std::string_view(name) == "changed-world")
            require(s.state()->age == age + 1, "Decryption discarded an unrelated world change");
        if (weak) require(s.decrypter(h)->completed==540 && (std::string_view(name)=="live-level" || f.record()==before),"Weak tool failed early or changed the world");
        view->visible=false;f.step();require(s.decrypter(h)->phase==DecrypterPhase::Finished,"Hidden terminal task reset");
        view->visible=true;f.step();require(*s.decrypter(h)==DecrypterState{},"Terminal task did not clear fields on next visible tick");
        if (std::string_view(name) == "decline-pickup")
            require(!s.tasks()->selected() && !view->last.pickup, "Replacement picked up the task during reset");
    }
    for(const auto name : {"default","custom","bad-caption","close","missing-ui"}) {
        fs::remove_all(root/(std::string(name)+"-profiles"));
        Fixture f(root,icu,base,font,resources,layout,name);auto &s=f.session;
        const bool reload = std::string_view(name) == "default";
        if (reload) f.shared->developmentPacks = {base, root / "decrypter-view"};
        require(s.state()->gateway.files.insert({"Local encrypted",1,3,3},0).has_value(),"Cannot place local source");
        const auto expectedId=s.state()->gateway.files.atMemory(0)->id;
        const auto disk=files(f.home);
        {
            Desktop desktop(*renderer,*f.shared,s,*s.state(),0,Desktop::Entry::Restored);desktop.start(0);
            std::uint32_t now=0;
            const auto advance=[&](unsigned ms){desktop.update(now+=ms);desktop.draw();check(SDL_RenderPresent(renderer.get()));};
            const auto click=[&](std::string_view id){auto b=desktop.buttons().get(id);require(bool(b),"Missing "+std::string(id)+": "+desktop.takeError().value_or("none"));
                float x,y;check(SDL_RenderCoordinatesToWindow(renderer.get(),b->bounds.x+1.f,b->bounds.y+1.f,&x,&y));
                SDL_Event e{};e.type=SDL_EVENT_MOUSE_MOTION;e.motion.windowID=SDL_GetWindowID(window.get());e.motion.x=x;e.motion.y=y;desktop.event(e,++now);
                e={};e.type=SDL_EVENT_MOUSE_BUTTON_UP;e.button.windowID=SDL_GetWindowID(window.get());e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;desktop.event(e,++now);};
            advance(0);
            click("hud_software");advance(600);click("hud_swmenu 4");advance(500);
            std::string program;
            for (const auto &row : desktop.buttons().drawing())
                if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with("Decrypter")) program=row.button->id();
            require(!program.empty(),"Decrypter missing from launcher");click(program);
            const auto h=s.tasks()->first("Decrypter");require(bool(h),"HUD failed to launch Decrypter");
            const auto progress="decrypter_progress "+std::to_string(h.instance);
            require(desktop.buttons().get(progress) && desktop.buttons().get(progress)->caption=="Select target","Initial Decrypter caption differs");
            click("hud_memory");advance(1);
            click("memory_block 0");const auto before=f.record();
            if (std::string_view(name)=="close") {
                SDL_Event drop{};drop.type=SDL_EVENT_MOUSE_BUTTON_UP;drop.button.windowID=SDL_GetWindowID(window.get());drop.button.button=SDL_BUTTON_RIGHT;desktop.event(drop,++now);
                click("decrypter_close "+std::to_string(h.instance));advance(1000);
                require(!s.decrypter(h) && !desktop.buttons().get(progress) && f.record()==before,"Close failed to cancel decryption");continue;
            }
            if (reload) {
                using enum ScriptKind;
                const Test::InspectionScenario view(*renderer, *window, root, "decrypter_window.lua");
                now = view("reload", desktop, *f.shared, now, {
                    {"instance", {}, String, [&](auto) { return std::to_string(h.instance); }},
                    {"completed", {}, Integer, [&](auto) {
                        const auto *work = s.decrypter(h);
                        return std::int64_t(work ? work->completed : -1);
                    }},
                    {"set_speed", {Integer}, Nil, [&](auto a) -> ScriptValue {
                        s.state()->speed = Test::Scenario::number(a[0]);
                        return {};
                    }},
                    {"progress_width", {Integer}, Integer, [&](auto a) {
                        const auto *work = s.decrypter(h);
                        require(bool(work), "Decrypter lost its work state");
                        return std::int64_t(fileTaskProgressWidth(work->required, work->completed, Test::Scenario::number(a[0])));
                    }},
                });
            }
            if (std::string_view(name) == "missing-ui") {
                advance(100);
                advance(100);
                require(desktop.buttons().get(progress)->bounds.w < 120, "Missing-source check did not reach partial width");
                s.state()->gateway.files.erase(expectedId);
                advance(100);
                require(s.decrypter(h)->phase == DecrypterPhase::Finished && desktop.buttons().get(progress)->bounds.w == 120,
                    "Missing source did not restore the full bar");
                advance(1000);
                require(*s.decrypter(h) == DecrypterState{} && desktop.buttons().get(progress)->caption == "Failed" &&
                    desktop.buttons().get(progress)->bounds.w == 120, "Reset replaced the missing-source presentation");
                continue;
            }
            float widthBeforeFinish = 0;
            for (unsigned i = 0; i < 200 && s.decrypter(h) && s.decrypter(h)->phase != DecrypterPhase::Finished; ++i) {
                widthBeforeFinish = desktop.buttons().get(progress)->bounds.w;
                advance(100);
            }
            if (std::string_view(name)=="bad-caption") {
                require(!s.decrypter(h) && !desktop.buttons().get(progress) && f.record()==before && desktop.takeError(),"Failed terminal caption published encryption");continue;
            }
            require(s.decrypter(h) && s.decrypter(h)->phase==DecrypterPhase::Finished &&
                s.state()->gateway.files.atMemory(0)->id==expectedId && !s.state()->gateway.files.atMemory(0)->data.encrypted,
                "Live Memory did not publish decryption");
            const float finishedWidth = desktop.buttons().get(progress)->bounds.w;
            if (reload)
                require(finishedWidth == widthBeforeFinish && finishedWidth > 0 && finishedWidth < 150,
                    "Replacement view did not retain partial width on completion");
            advance(1000);
            require(*s.decrypter(h)==DecrypterState{} && desktop.buttons().get(progress)->caption==(reload ? "Work ready" : "Finished") &&
                desktop.buttons().get(progress)->bounds.w == finishedWidth,
                "Reset replaced the selected terminal caption or width");
            auto pixels=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(pixels));
            check(SDL_SaveBMP(pixels.get(),path(fs::temp_directory_path()/(std::string("hacker-elite-decryption-")+name+".bmp")).c_str()));
            require(files(f.home)==disk,"Task implicitly saved encryption state");
        }
        s.save(*f.shared->sessions,*f.shared->content);const auto record=f.record();
        std::ofstream output(root/(std::string(name)+".expected"),std::ios::binary);output.write(reinterpret_cast<const char *>(record.data()),record.size());
    }
    {
        Fixture f(root,icu,base,font,resources,layout,"remote-ui");f.source();
        f.session.state()->codes.push_back({"128.185.0.4","CODE:'rosebud'"});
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
        click("hud_software");advance(600);click("hud_swmenu 4");advance(500);std::string program;
        for(const auto &row:desktop.buttons().drawing())
            if(row.button->id().starts_with("hud_software ") && row.button->caption.starts_with("Decrypter"))program=row.button->id();
        require(!program.empty(),"Remote Decrypter menu missing");click(program);
        const auto h=s.tasks()->first("Decrypter");require(bool(h),"Remote HUD launch failed");
        const auto row=desktop.buttons().get("fileserverscreen_file 0");
        require(row && row->caption.find("Level 3")!=std::string::npos,"Encrypted File Server row omitted its level");
        click("fileserverscreen_file 0");const auto before=f.record();
        for(unsigned i=0;i<100 && s.decrypter(h) && s.decrypter(h)->phase!=DecrypterPhase::Finished;++i)advance(100);
        require(s.decrypter(h) && s.decrypter(h)->phase==DecrypterPhase::Finished &&
            !f.remote().atMemory(0)->data.encrypted && f.remote().atMemory(8) &&
            desktop.buttons().get("fileserverscreen_file 0")->caption.find("Level 3")==std::string::npos &&
            desktop.buttons().get("fileserverscreen_file 0")!=row,"Remote decryption did not publish File Server rows");
    }
    require(fileTaskProgressWidth(90,96)==128 && fileTaskProgressWidth(0,0)==INT32_MIN &&
        fileTaskProgressWidth(1,INT32_MAX)==INT32_MIN,"Native overshoot/indefinite width differs");
    std::cout<<"Checked Decrypter phases, live levels, identity, rollback and Memory rendering\n";
}
}
int main(int argc,char **argv) {
    try {require(argc==7 || argc==8,"Expected root, ICU, base, font, resources, layout and optional resume");
        if (argc == 7) Debug::configure({2, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Tasks)});
        const auto p=[](const char *s){const std::string_view v(s);return fs::path(std::u8string(v.begin(),v.end()));};
        run(p(argv[1]),p(argv[2]),p(argv[3]),p(argv[4]),p(argv[5]),argv[6],argc==8?argv[7]:"");return 0;
    } catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
