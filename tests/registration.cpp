// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <fstream>
#include <cstdlib>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool value,const char *why){if(!value)throw std::runtime_error(why);}
void check(bool value){if(!value)throw std::runtime_error(SDL_GetError());}
struct SdlLifetime{~SdlLifetime(){SDL_Quit();}};
std::string utf8(const fs::path &path){const auto value=path.u8string();return {value.begin(),value.end()};}
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &fallback){
    std::vector<std::string> args{"test","--login","macos",utf8(root),utf8(data),utf8(base),"--profiles",utf8(root/"active"),"--fallback",utf8(fallback)};
    std::vector<char*> argv;for(auto &arg:args)argv.push_back(arg.data());
    auto shared=loadCatalogLogin(static_cast<int>(argv.size()),argv.data(),1,true);
    const auto original=Detail::readFile(root/"active/Agent.usr",1024);
    const SdlLifetime sdl;check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite registration",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto restore=[&]{shared->content=std::make_unique<const ContentSet>(ContentSet::load({base},&shared->data));};restore();
    const auto page=[&](bool already=false,ScriptCancellation token={}){return std::make_unique<RegistrationScreen>(*window,*renderer,*shared,already,100,std::move(token));};
    const auto fill=[&](RegistrationScreen &screen,std::string name,std::string password,std::string confirm){
        require(screen.input() && screen.input()->replace("registration_name",std::move(name))
            && screen.input()->replace("registration_password",std::move(password)) && screen.input()->replace("registration_password2",std::move(confirm)),"Could not set registration fields");
    };
    const auto submit=[&](RegistrationScreen &screen,SDL_Keycode code=SDLK_RETURN,SDL_WindowID id=0){
        SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.windowID=id?id:SDL_GetWindowID(window.get());event.key.key=code;screen.event(event,101);
    };
    const auto message=[&](RegistrationScreen &screen,const char *id){
        screen.update(100000);
        if (!screen.messages.visible() || screen.messages.text()!=shared->content->catalogs().lookup(shared->locale,std::string("org.hackerelite.base:registration.error.")+id).message.text)
            throw std::runtime_error(std::string("Wrong validation message: ")+id+"; received: "+std::string(screen.messages.text()));
        require(!screen.takeRegistration() && !screen.takeError(),"Rejected input committed a draft or failed its provider");screen.messages.close();
    };
    {
        auto screen=page();require(!screen->takeError() && screen->input() && !screen->buttons.highlighted(),"Registration failed start or assigned focus");
        require(screen->buttons.get("registration_name")->caption=="Fill this in" && screen->buttons.get("registration_password")->caption.empty(),"Initial field values changed");
        require(screen->buttons.get("registration_done")->bounds.y==400 && screen->buttons.get("registration_done")->tooltip=="Click here when finished","Done geometry/tooltip changed");
        require(screen->buttons.get("registration_password2")->bounds.y==200 && screen->buttons.get("registration_password_label")->caption=="Enter your password","Field presentation changed");
        screen->draw(0);
        {
            std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(image));
            const auto background=shared->assets->theme.color("Background").rgb();bool ink=false;
            for(int y=140;y<160;++y)for(int x=270;x<440;++x) {
                Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(image.get(),x,y,&r,&g,&b,&a));
                ink=ink || r!=background.r || g!=background.g || b!=background.b;
            }
            require(ink,"Registration placeholder was clipped out of its field");
        }
        if (const auto directory=std::getenv("HACKER_ELITE_CAPTURE_DIR")) {
            std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);
            check(bool(image));check(SDL_SaveBMP(image.get(),(fs::path(directory)/"registration.bmp").string().c_str()));
        }
        check(SDL_RenderPresent(renderer.get()));
        submit(*screen,SDLK_RETURN,SDL_GetWindowID(window.get())+1);require(!screen->messages.visible(),"Foreign-window Enter submitted");
        submit(*screen);message(*screen,"username");
        for(const char invalid:std::string(":/\\?.,\"<>|*")) {fill(*screen,std::string("Name")+invalid,"","");submit(*screen);message(*screen,"characters");}
        for(const auto name:{"admin","readwrite","readonly"}) {fill(*screen,name,"","");submit(*screen);message(*screen,"reserved");}
        fill(*screen,"Admin","","");submit(*screen);message(*screen,"password");
        fill(*screen,"Admin","one","two");submit(*screen);message(*screen,"mismatch");
        for(const auto name:{"","NUL","COM1","End "}) {fill(*screen,name,"pw","pw");submit(*screen);message(*screen,"invalid-name");}
        fill(*screen,"aGeNt","pw","pw");submit(*screen);message(*screen,"duplicate");
        const std::string name(63,'N'),password(32,'p');fill(*screen,name+":ignored",password+"a",password+"b");submit(*screen,SDLK_KP_ENTER);
        require(screen->takeRegistration()==AgentRegistration{name,password},"Submission did not bound before validation/comparison");
        require(screen->buttons.get("registration_name")->caption==name+":ignored","Submission rewrote displayed name");
        fill(*screen,"Fill this in","","");submit(*screen);message(*screen,"registered");
        screen->buttons.activate("onboarding_return");require(screen->takeReturnRequest(),"Return stopped working");
    }
    {
        auto screen=page();fill(*screen,std::string(62,'a')+"e\u0301","pw","pw");submit(*screen);
        require(screen->takeRegistration()==AgentRegistration{std::string(62,'a'),"pw"},"UTF-8 submission split a grapheme");
    }
    {
        auto screen=page();fill(*screen,"NEWAGENT","pw","pw");submit(*screen);
        require(screen->takeRegistration()==AgentRegistration{"NEWAGENT","pw"},"NEWAGENT was not accepted as a name");
        submit(*screen);message(*screen,"registered");
    }
    for(const auto suffix:{".usr.backup",".tmp",".state0",".state1"}) {
        const auto path=root/"active"/(std::string("Reserved")+suffix);std::ofstream(path)<<"reserved";
        require(shared->profiles->checkNewAgent("RESERVED")==NewAgentStatus::Duplicate,"Sidecar or roster prefix did not reserve a name");fs::remove(path);
    }
    {
        const auto existing=root/"active"/fs::path(u8"Éclair.tmp"), alias=root/"active"/fs::path(u8"éclair.tmp");
        std::ofstream(existing)<<"reserved";
        const auto expected=fs::exists(alias)?NewAgentStatus::Duplicate:NewAgentStatus::Available;
        require(shared->profiles->checkNewAgent("éclair")==expected,"Preflight ignored the host filesystem's Unicode aliases");fs::remove(existing);
    }
    fs::create_directory(root/"active/Directory.usr");require(shared->profiles->checkNewAgent("directory")==NewAgentStatus::Duplicate,"Directory reservation was ignored");fs::remove(root/"active/Directory.usr");
    {
        fs::rename(root/"active",root/"hidden");auto screen=page();fill(*screen,"Fresh","pw","pw");submit(*screen);message(*screen,"io");fs::rename(root/"hidden",root/"active");
        auto directory=std::move(shared->profiles);shared->profiles.reset();auto missing=page();fill(*missing,"Fresh","pw","pw");submit(*missing);message(*missing,"io");shared->profiles=std::move(directory);
    }
    for(const auto variant:{"custom","accept","failed-action","duplicate-effect","unsafe","oversize","wrong-result","loop","silent","partial","failed-start","long","re-present"}) {
        shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/(std::string("registration-")+variant)},&shared->data));
        if(std::string_view(variant)=="custom")fs::remove_all(root/"registration-custom/scripts");
        shared->locale=std::string_view(variant)=="custom"?"fr":"en";
        auto screen=page();const auto mode=std::string_view(variant);
        if(mode=="silent")require(!screen->input() && !screen->takeError() && !screen->buttons.get("registration_done"),"Suppression called default presentation");
        else if(mode=="partial" || mode=="failed-start" || mode=="long")require(screen->takeError().has_value() && !screen->input() && !screen->buttons.get("registration_done"),"Rejected start published a partial form");
        else {
            fill(*screen,"Fill this in","","");const auto old=screen->buttons.get("registration_name");submit(*screen);
            if(mode=="custom") {screen->update(10000);require(screen->messages.text()=="Reply" && screen->buttons.get("msgbox_title")->caption=="Page FR" && !screen->takeRegistration() && !screen->takeError(),"Custom submission called the default validation");}
            else if(mode=="accept") {
                require(screen->takeRegistration()==AgentRegistration{"Custom","secret"},"Custom draft was not selected");
                submit(*screen);require(screen->takeError().has_value() && !screen->takeRegistration(),"Custom provider bypassed one-accept integrity guard");
            } else require(screen->takeError().has_value() && !screen->takeRegistration() && screen->buttons.get("registration_name")==old && old->caption=="Fill this in","Failed custom action published effects or changed fields");
        }
        screen->draw(0);check(SDL_RenderPresent(renderer.get()));screen->buttons.activate("onboarding_return");require(screen->takeReturnRequest(),"Custom failure disabled Return");
    }
    for(const auto variant:{"module","missing-feature"}){
        shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/(std::string("registration-")+variant)},&shared->data));bool rejected=false;
        try{auto screen=page();}catch(const std::exception &){rejected=true;}require(rejected,"Invalid provider initialized");
    }
    restore();
    {
        auto token=std::make_shared<std::atomic_bool>(false);auto screen=page(false,token);fill(*screen,"Cancel","pw","pw");submit(*screen);token->store(true);screen->update(10000);require(!screen->takeRegistration(),"Cancellation delivered pending draft");screen->cancel();require(!screen->input() && !screen->buttons.get("registration_done"),"Cancelled form kept live fields");
    }
    shared->locale="en-xa";{auto screen=page();require(!screen->takeError() && screen->input(),"Pseudo form did not fit");submit(*screen);message(*screen,"username");screen->draw(0);check(SDL_RenderPresent(renderer.get()));}shared->locale="en";
    const auto click=[&](Frontend &frontend,SDL_Rect bounds,std::uint32_t now){
        SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_UP;event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;check(SDL_RenderCoordinatesToWindow(renderer.get(),bounds.x+bounds.w/2.f,bounds.y+bounds.h/2.f,&event.button.x,&event.button.y));check(SDL_PushEvent(&event));
        while(SDL_PollEvent(&event))if(event.type==SDL_EVENT_MOUSE_BUTTON_UP)frontend.event(event,now);
    };
    const auto reach=[&](Frontend &frontend){
        click(frontend,frontend.login()->controls.buttons.get("newgame")->bounds,100);frontend.update(101);
    };
    // The dedicated loading fixture bypasses timed diagrams, preserving real page composition.
    shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/"handoff"},&shared->data));
    {
        Frontend frontend(*window,*renderer,*shared,0);reach(frontend);
        require(frontend.about()!=nullptr,"Handoff fixture did not reach About");
        click(frontend,frontend.about()->buttons.get("publicserver_ok")->bounds,101);frontend.update(1101);
        click(frontend,frontend.publicMenu()->buttons.get("publicserver_option1")->bounds,102);
        click(frontend,frontend.membership()->buttons.get("publicserver_continue")->bounds,103);
        require(frontend.registration() && !frontend.membership(),"Membership did not publish registration");
        fill(*frontend.registration(),"Draft","pw","pw");click(frontend,frontend.registration()->buttons.get("registration_done")->bounds,104);
        require(frontend.registrationDraft()==AgentRegistration{"Draft","pw"} && frontend.gateway() && !frontend.registration(),"Frontend did not transfer the accepted draft to gateway selection");
        click(frontend,frontend.gateway()->buttons.get("nearestgateway_location 0")->bounds,105);
        require(frontend.gateway()->messages.visible() && frontend.onboardingProfile(),"Gateway publication did not commit its checkpoint");
        click(frontend,frontend.gateway()->buttons.get("msgbox_close")->bounds,106);
        click(frontend,frontend.gateway()->buttons.get("onboarding_return")->bounds,107);require(frontend.login() && !frontend.registrationDraft(),"Return retained the registration draft");
        require(!frontend.failed(),"Default registration reported a provider failure");
        OnboardingProfile saved;require(shared->onboarding->load("Draft",saved).succeeded(),"Registration/gateway flow did not publish a readable record");
        fs::remove(root/"active/Draft.usr");
    }
    for(const auto variant:{"module","missing-feature","partial","failed-start","long"}) {
        shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/"handoff",root/(std::string("registration-")+variant)},&shared->data));
        Frontend frontend(*window,*renderer,*shared,0);reach(frontend);
        click(frontend,frontend.about()->buttons.get("publicserver_ok")->bounds,101);frontend.update(1101);
        click(frontend,frontend.publicMenu()->buttons.get("publicserver_option1")->bounds,102);
        const auto old=frontend.membership()->buttons.get("publicserver_continue");click(frontend,old->bounds,103);
        require(frontend.membership() && !frontend.registration() && frontend.failed() && frontend.membership()->buttons.get("publicserver_continue")==old && frontend.membership()->messages.visible(),"Rejected registration candidate replaced membership");
        click(frontend,frontend.membership()->buttons.get("msgbox_close")->bounds,104);
        click(frontend,frontend.membership()->buttons.get("onboarding_return")->bounds,105);require(frontend.login(),"Rejected candidate trapped the player");
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && shared->profiles->list().entries.size()==1,"Registration wrote or changed profiles");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';
    std::cout<<"Registration contracts passed\n";
}
}
int main(int argc,char **argv){try{if(argc!=5)throw std::invalid_argument("Expected ROOT DATA BASE FALLBACK");const auto path=[](const char *value){const std::string_view s(value);return fs::path(std::u8string(s.begin(),s.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]));return 0;}catch(const std::exception &failure){std::cerr<<failure.what()<<'\n';return 1;}}
