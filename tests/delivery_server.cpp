// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "app/remote_view.h"
#include "game/company_world.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "debug/log.h"
#include "content/sha256.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool ok, const char *why) { if (!ok) throw std::runtime_error(why); }
void check(bool ok) { if (!ok) throw std::runtime_error(SDL_GetError()); }
std::string utf8(const fs::path &path) { const auto value=path.u8string();return {value.begin(),value.end()}; }
auto disk(const fs::path &root) {
    std::map<fs::path,std::pair<std::vector<std::uint8_t>,fs::file_time_type>> result;
    for(const auto &entry:fs::recursive_directory_iterator(root))if(entry.is_regular_file())
        result[entry.path().lexically_relative(root)]={Detail::readFile(entry.path(),maxSessionRecordBytes),entry.last_write_time()};
    return result;
}
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font) {
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit {~Quit(){SDL_Quit();}} quit;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Delivery file server",1024,768,0),SDL_DestroyWindow);
    check(bool(window));std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
    check(bool(renderer));check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    for(const std::string scenario:{"default","wide","custom-log","denied","bad-files","log-error","missing-bank","legacy","stale"}) {
        std::cout<<"Checking delivery server "<<scenario<<std::endl;
        const auto home=root/(scenario+"-profiles");fs::create_directory(home);
        std::vector<std::string> args{"test","--login","macos",utf8(root),utf8(data),utf8(base),"--profiles",utf8(home),
            "--fallback",utf8(font),"--pack",utf8(root/"companies"),"--pack",utf8(root/"ordinary-administrators")};
        if(scenario=="custom-log"||scenario=="denied"||scenario=="bad-files"||scenario=="log-error")
            args.insert(args.end(),{"--pack",utf8(root/("delivery-"+scenario))});
        std::vector<char*> argv;for(auto &a:args)argv.push_back(a.data());
        auto shared=loadCatalogLogin(int(argv.size()),argv.data(),1);
        OnboardingProfile profile{{"Agent","delivery-private-player"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded()&&shared->onboarding->complete(profile).succeeded(),"Cannot prepare delivery profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        CompanyWorldSource source{[]{return Image{594,315,std::vector<std::uint8_t>(594*315*4,255)};},
            [](std::string_view key)->std::vector<std::uint8_t>{
                require(key=="data/wordlist.txt","Unexpected delivery source");constexpr std::string_view words="alpha beta gamma\n";return {words.begin(),words.end()};}};
        std::string address;GameSession session;
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,[&](ScriptCancellation token){
            auto state=createSession(*shared->content,profile,source.mask(),SessionRandom(12345),token);
            state.population.emplace();state.financial.emplace();
            state=prepareCompanyWorld(*shared->content,state,source,token);
            auto created=prepareFileServer(*shared->content,state,"Example {Labs}",source,token);address=created.address;state=std::move(created.state);
            auto computer=std::ranges::find(state.companyWorld->computers,address,&SessionComputer::address);
            computer->addAccount({"tempuser","delivery-private-code",scenario=="wide"?99:3});
            if(scenario=="legacy")computer->layout.reset();
            auto host=std::ranges::find(state.hosts,address,&SessionHost::address);
            require(host->files->insert({"Delivery evidence",1,2}).has_value(),"Cannot stage delivery data");
            state.links.push_back(address);state.codes.push_back({address,"NAME:'tempuser', CODE:'delivery-private-code'"});
            return state;
        },{},&source,shared->resources->reader());
        session.publish(opening,*shared->content);session.state()->bootComplete=true;
        if(scenario=="missing-bank")std::ranges::find(session.state()->hosts,address,&SessionHost::address)->files.reset();
        auto desktop=std::make_unique<Desktop>(*renderer,*shared,session,*session.state(),0,Desktop::Entry::Restored);desktop->start(0);
        std::uint32_t now=0;
        const auto fingerprint=[&]{const auto bytes=encodeSessionRecord(*session.state(),*shared->content);
            std::cout<<ContentDetail::sha256(std::string(bytes.begin(),bytes.end()))<<'\n';};
        const auto button=[&](std::string_view id){auto b=desktop->buttons().get(id);if(!b)throw std::runtime_error(scenario+": missing "+std::string(id)+": "+desktop->takeError().value_or("no error"));return b;};
        const auto advance=[&](unsigned elapsed){desktop->update(now+=elapsed);desktop->draw();check(SDL_RenderPresent(renderer.get()));};
        const auto click=[&](std::string_view id){const auto b=button(id);SDL_Event e{};e.type=SDL_EVENT_MOUSE_MOTION;e.motion.windowID=SDL_GetWindowID(window.get());
            check(SDL_RenderCoordinatesToWindow(renderer.get(),b->bounds.x+1.f,b->bounds.y+1.f,&e.motion.x,&e.motion.y));desktop->event(e,++now);
            e={};e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;e.button.windowID=SDL_GetWindowID(window.get());e.button.button=SDL_BUTTON_LEFT;
            check(SDL_RenderCoordinatesToWindow(renderer.get(),b->bounds.x+1.f,b->bounds.y+1.f,&e.button.x,&e.button.y));desktop->event(e,++now);e.type=SDL_EVENT_MOUSE_BUTTON_UP;desktop->event(e,++now);};
        const auto type=[&](const char *value){SDL_Event e{};e.type=SDL_EVENT_TEXT_INPUT;e.text.windowID=SDL_GetWindowID(window.get());e.text.text=value;desktop->event(e,++now);};
        const auto connect=[&]{const auto row=std::ranges::find(session.state()->links,address);click("linksscreen_link "+std::to_string(row-session.state()->links.begin()));
            for(unsigned i=0;i<30&&desktop->buttons().get("dialler.number");++i)advance(110);advance(1000);};
        click("okbutton 0 0 127.0.0.1");advance(1000);connect();
        if(scenario=="legacy") {
            require(!session.state()->connected&&!session.remotePrincipal()&&desktop->messages().visible(),"Unknown type-0 layout invented a delivery route");fingerprint();continue;
        }
        require(session.state()->connected&&button("useridscreen_maintitle")->caption=="Example {Labs}"&&
            button("useridscreen_subtitle")->caption=="File Server"&&!session.remotePrincipal(),"Delivery entry bypassed UserID or used the wrong title");
        const auto connected=encodeSessionRecord(*session.state(),*shared->content);
        const auto filesBefore=disk(home);
        click("useridscreen_name");type("invalid");click("useridscreen_code");type("bad");click("useridscreen_proceed");advance(1000);
        require(!session.remotePrincipal()&&encodeSessionRecord(*session.state(),*shared->content)==connected&&
            button("useridscreen_message")->caption=="Invalid Name or Code","Denied delivery credentials changed evidence");
        click("useridscreen_code 0");
        advance(2000);
        require(!session.remotePrincipal(),"Known code granted access before Proceed");
        if(scenario=="stale") {
            auto auth=session.prepareAuthentication("tempuser","delivery-private-code");require(bool(auth),"Cannot prepare stale delivery login");
            std::ranges::find(session.state()->companyWorld->computers,address,&SessionComputer::address)->layout.reset();
            bool stalePreview=false,staleCommit=false;
            try{(void)session.permitsRemote(*auth,RemoteOperation::ListFiles);}catch(const std::exception&){stalePreview=true;}
            try{session.commitAuthentication(*auth);}catch(const std::exception&){staleCommit=true;}
            require(stalePreview&&staleCommit,"Changed layout retained a pending permission or grant");
            ButtonManager buttons;MessageBox messages(shared->data,buttons,shared->assets->fonts,shared->content->catalogs(),"en",1024,768);
            const auto operation = RemoteOperation::ListFiles;
            bool rejected = false;
            try {
                RemoteView page(*renderer, ViewSource(*shared, *shared->content), buttons, messages, session, now,
                                operation, RemoteView::lookup(*shared->content, operation), nullptr, {}, {}, &*auth);
            } catch (const std::exception &) {
                rejected = true;
            }
            require(rejected&&!session.remotePrincipal()&&!buttons.get("fileserverscreen_file 0"),"Stale layout published a pending file page or grant");fingerprint();continue;
        }
        click("useridscreen_proceed");advance(1000);
        if(scenario=="denied"||scenario=="bad-files"||scenario=="log-error"||scenario=="missing-bank") {
            require(!session.remotePrincipal()&&desktop->messages().visible()&&desktop->buttons().get("useridscreen_name")&&
                !desktop->buttons().get("fileserverscreen_file 0")&&encodeSessionRecord(*session.state(),*shared->content)==connected&&
                disk(home)==filesBefore,"Failed delivery preflight published authority, logs, storage or a page");fingerprint();continue;
        }
        require(session.remotePrincipal()&&session.remotePrincipal()->security==(scenario=="wide"?99:3)&&
            session.permitsRemote(RemoteOperation::ListFiles)&&!session.permitsRemote(RemoteOperation::ReadLogs)&&
            !session.permitsRemote(RemoteOperation::ReadRecords)&&!session.permitsRemote(RemoteOperation::AdministerHost)&&
            button("fileserverscreen_maintitle")->caption=="Example {Labs}"&&button("fileserverscreen_subtitle")->caption=="File Server"&&
            !desktop->buttons().get("menuscreen_maintitle"),"Dedicated UserID did not open the actual bank directly");
        const auto &logs=session.state()->findComputer(address)->logs->entries();
        require(logs.size()>=3&&logs[logs.size()-2].visible->data[0]=="User [tempuser] logged on (level "+std::to_string(scenario=="wide"?99:3)+")"&&
            logs.back().visible->data[0]=="Accessed fileserver"&&logs.back().visible==logs.back().original&&
            logs.back().visible->type==(scenario=="custom-log"?42:1)&&logs.back().visible->suspicious==0,
            "Delivery entry lost ordered login/file-server paired evidence");
        const auto page=button("fileserverscreen_file 0");const auto entered=encodeSessionRecord(*session.state(),*shared->content);
        click("fileserverscreen_click -1 "+address);SDL_Event escape{};escape.type=SDL_EVENT_KEY_DOWN;escape.key.key=SDLK_ESCAPE;
        escape.key.windowID=SDL_GetWindowID(window.get());desktop->event(escape,++now);advance(1000);
        require(desktop->buttons().get("fileserverscreen_file 0")==page&&session.remotePrincipal()&&
            encodeSessionRecord(*session.state(),*shared->content)==entered,"Close/Escape invented a file-server return page");
        if(scenario=="wide") {
            std::ranges::find(session.state()->companyWorld->computers,address,&SessionComputer::address)->layout.reset();
            require(!session.remotePrincipal()&&!session.permitsRemote(RemoteOperation::ListFiles),"Changed layout retained live file authority");
        }
        if(scenario=="default") {
            if(const auto capture=std::getenv("HE_DELIVERY_SERVER_CAPTURE")) {
                desktop->draw();std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> surface(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);
                check(bool(surface));check(SDL_SaveBMP(surface.get(),capture));
            }
            const auto launch=[&]{click("hud_software");advance(600);click("hud_swmenu 1");advance(500);click("hud_software 0");
                auto task=session.tasks()->first("File_Copier");require(bool(task),"Cannot launch File Copier");return task;};
            const auto until=[&](TaskHandle task){for(unsigned i=0;i<1000&&session.fileCopier(task)->phase!=FileCopierPhase::Destination;++i)advance(100);
                require(session.fileCopier(task)->phase==FileCopierPhase::Destination,"Delivery transfer did not complete its work");};
            const auto before=*session.state()->findHost(address)->files;
            auto task=launch();click("fileserverscreen_file 0");until(task);click("hud_memory");advance(1000);
            const FileData evidence{"Delivery evidence",1,2};const auto slot=session.state()->gateway.files.findPlacement(evidence);
            require(slot&&*slot<48,"No visible gateway placement");click("memory_block "+std::to_string(*slot));click("hud_memory");advance(500);
            require(session.state()->gateway.files.atMemory(*slot)->data==evidence&&*session.state()->findHost(address)->files==before,"Download changed the delivery bank");
            SDL_Event drop{};drop.type=SDL_EVENT_MOUSE_BUTTON_UP;drop.button.windowID=SDL_GetWindowID(window.get());drop.button.button=SDL_BUTTON_RIGHT;desktop->event(drop,++now);
            click("filecopier_close "+std::to_string(task.instance));
            task=launch();click("hud_memory");advance(1000);click("memory_block "+std::to_string(*slot));until(task);click("hud_memory");advance(500);
            click("fileserverscreen_file 1");auto expected=before;require(expected.insert(evidence).has_value(),"Cannot prepare uploaded evidence");
            require(*session.state()->findHost(address)->files==expected&&session.state()->gateway.files.atMemory(*slot)->data==evidence,"Upload changed its source or lost file metadata");
            click("worldmap_connect");require(!session.state()->connected&&!session.remotePrincipal(),"Disconnect retained delivery authority");
            session.save(*shared->sessions,*shared->content);const auto saved=disk(home);desktop.reset();
            auto restore=prepareSession(*shared->sessions,*shared->content,profile,{}, {},nullptr,shared->resources->reader());session.publish(restore,*shared->content);
            require(*session.state()->findHost(address)->files==expected&&session.state()->findComputer(address)->layout==ComputerLayout::FileServer&&
                !session.remotePrincipal()&&session.tasks()->snapshot().empty()&&disk(home)==saved,"Restore lost delivery layout/data or retained authority/tasks");
        }
        fingerprint();
    }
}
}
int main(int argc,char **argv) {
    try{if(argc!=5&&argc!=6)return 2;if(argc==6)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        run(argv[1],argv[2],argv[3],argv[4]);return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
