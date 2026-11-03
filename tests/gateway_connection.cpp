// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <array>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool value,const char *why){if(!value)throw std::runtime_error(why);}
void check(bool value){if(!value)throw std::runtime_error(SDL_GetError());}
struct SdlLifetime{~SdlLifetime(){SDL_Quit();}};
std::string utf8(const fs::path &p){const auto s=p.u8string();return {s.begin(),s.end()};}
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &fallback){
    std::vector<std::string> args{"test","--login","macos",utf8(root),utf8(data),utf8(base),"--profiles",utf8(root/"active"),"--fallback",utf8(fallback)};
    std::vector<char*> argv;for(auto &arg:args)argv.push_back(arg.data());auto shared=loadCatalogLogin(static_cast<int>(argv.size()),argv.data(),1,true);
    const auto original=Detail::readFile(root/"active/Agent.usr",1024);
    const SdlLifetime sdl;check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite gateway connection",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto &defaults=*shared->content;
    const auto page=[&](const ContentSet &content,std::string locale="en",std::uint32_t start=0,ScriptCancellation token={},bool assets=true){
        return std::make_unique<LoadingSequence>(shared->data,content,std::move(locale),shared->assets->fonts,false,start,std::move(token),assets?shared->resources.get():nullptr,shared->resourceVariant,LoadingSequenceKind::Gateway);
    };
    const auto x=[](LoadingSequence &screen,const char *id){auto button=screen.buttons.get(std::string("loading.")+id);require(bool(button),"Expected scene control is missing");return button->bounds.x;};
    {
        auto screen=page(defaults);require(!screen->takeError() && screen->text().empty() && screen->buttons.get("gatewayconnecting_text") && !screen->buttons.get("firsttimeloading_text"),"Script34 entry did not retain a blank status");
        require(x(*screen,"start_target")==490 && x(*screen,"start_localhost")==230 && x(*screen,"start_key")==330 && x(*screen,"start_lock")==450 && x(*screen,"start_locklink")==482,"Native initial connection geometry changed");
        LoadingSequenceView view(*renderer,shared->assets->fonts,shared->assets->theme,screen.get());
        // All required images, including the future gateway, are retained/uploaded.
        const auto image=root/"graphics/start/gateway.tif",parked=root/"parked-gateway.tif";fs::rename(image,parked);
        screen->update(800);require(screen->buttons.get("loading.start_link")!=nullptr,"Disconnect dispatched at deadline equality");
        screen->update(801);require(!screen->buttons.get("loading.start_link") && screen->text().empty(),"Script34 did not remove the central link");
        screen->update(1401);require(x(*screen,"start_target")==490,"Departure dispatched at deadline equality");
        screen->update(1402);require(x(*screen,"start_target")==490,"Departure was backdated");
        screen->update(1652);require(x(*screen,"start_target")==590 && x(*screen,"start_lock")==550 && x(*screen,"start_locklink")==582,"Departure midpoint changed");
        screen->update(1902);require(x(*screen,"start_target")==690,"Departure did not snap at duration equality");
        screen->update(2002);require(screen->text()=="Establishing connection to your GATEWAY computer...","Native caption did not complete after 600 ms");
        screen->update(2402);require(screen->buttons.get("loading.start_target")!=nullptr,"Arrival dispatched at deadline equality");
        screen->update(2403);require(!screen->buttons.get("loading.start_target") && x(*screen,"start_target2")==706,"Server was not replaced at arrival");
        screen->update(2653);require(x(*screen,"start_target2")==606 && x(*screen,"start_lock")==550,"Arrival midpoint changed");
        screen->update(2903);require(x(*screen,"start_target2")==506 && x(*screen,"start_locklink")==482,"Arrival final geometry changed");
        view.draw(*screen);std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(pixels));
        Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(pixels.get(),508,355,&r,&g,&b,&a));require(std::array{r,g,b}==std::array<Uint8,3>{77,128,255},"Arriving gateway obscured the lock link instead of going behind it");check(SDL_RenderPresent(renderer.get()));
        screen->update(3403);require(!screen->takeGatewayDiallerRequest(),"Dialler request dispatched at deadline equality");
        screen->update(3404);require(screen->takeGatewayDiallerRequest() && !screen->takeGatewayDiallerRequest() && !screen->takePublicServerRequest(),"Arrival did not publish one scoped dialler request");
        screen->update(100000);require(!screen->takeGatewayDiallerRequest(),"Gateway sequence repeated its terminal request");fs::rename(parked,image);
    }
    {
        auto screen=page(defaults);screen->update(801);screen->update(1402);screen->update(1502);
        require(x(*screen,"start_target")==530 && x(*screen,"start_lock")==490,"Partial departure sample changed");
        screen->update(2403);require(x(*screen,"start_target")==530,"Repeated departure backdated movement");
        screen->update(2903);require(x(*screen,"start_target")==690 && x(*screen,"start_locklink")==722,"Repeated departure lost the native current-lock offset");
        screen->update(3404);require(x(*screen,"start_target2")==706,"Repeated departure did not reach arrival");
    }
    {
        auto screen=page(defaults);screen->update(801);screen->update(1402);screen->update(1777);require(x(*screen,"start_target")==640,"Exact-640 setup was not reached");
        screen->update(2403);require(x(*screen,"start_target")==690 && !screen->animating() && !screen->takeError(),"Native exact-640 branch rescheduled or stopped accepted movement");
        screen->update(100000);require(!screen->buttons.get("loading.start_target2") && !screen->takeGatewayDiallerRequest(),"Exact-640 branch fabricated a follow-up");
    }
    {
        auto screen=page(defaults);screen->update(10000);require(!screen->buttons.get("loading.start_link") && x(*screen,"start_target")==490,"Late update skipped multiple phases");
        screen->update(10001);require(x(*screen,"start_target")==490,"Late work started in the past");
        const std::uint32_t start=0xfffffff0u;auto wrapped=page(defaults,"en",start);wrapped->update(start+800);require(wrapped->buttons.get("loading.start_link")!=nullptr,"Wrapped timer fired at equality");wrapped->update(start+801);require(!wrapped->buttons.get("loading.start_link"),"Wrapped timer failed to dispatch");
    }
    for(const auto variant:{"custom","silent","rollback","ordering","replace","missing","foreign","bounds","field","path","surface","wrong-type","limit","duplicate","loop","wrong-result"}){
        const auto content=ContentSet::load({base,root/("connection-"+std::string(variant))},&shared->data);auto screen=page(content,"fr",0,{},std::string_view(variant)!="silent");
        if(std::string_view(variant)=="custom"){
            fs::remove_all(root/"connection-custom/scripts");screen->update(1);screen->update(4);require(!screen->takeError() && screen->text()=="Reprise" && screen->takeGatewayDiallerRequest(),"Selected caption/VM state or frozen source failed");
        }else if(std::string_view(variant)=="silent"){
            screen->update(10000);require(!screen->takeError() && screen->text().empty() && !screen->buttons.get("loading.start_target") && !screen->takeGatewayDiallerRequest(),"Suppressed custom rule called default movement");
        }else if(std::string_view(variant)=="ordering"){
            LoadingSequenceView view(*renderer,shared->assets->fonts,shared->assets->theme,screen.get());view.draw(*screen);
            std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(pixels));Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(pixels.get(),21,20,&r,&g,&b,&a));require(std::array{r,g,b}==std::array<Uint8,3>{77,128,255},"Custom scene send-to-back did not preserve layer order");check(SDL_RenderPresent(renderer.get()));
        }else if(std::string_view(variant)=="replace"){
            std::weak_ptr<Button> old=screen->buttons.get("loading.accepted");screen->update(1);require(old.expired() && screen->buttons.get("loading.accepted")->bounds.x==30 && !screen->takeError(),"Remove/recreate retained an old control or old geometry");
        }else if(std::string_view(variant)=="rollback"){
            const auto accepted=screen->buttons.get("loading.accepted");screen->update(1);require(screen->takeError().has_value() && screen->buttons.get("loading.accepted")==accepted && !screen->buttons.get("loading.discard") && !screen->takeGatewayDiallerRequest(),"Failed transaction removed accepted controls or committed a request");
        }else require(screen->takeError().has_value() && !screen->buttons.get("loading.start_target") && !screen->takeGatewayDiallerRequest(),"Rejected provider published partial scene or default fallback");
        screen->buttons.activate("onboarding_return");require(screen->takeReturnRequest(),"Failure disabled engine Return");
    }
    for(const auto variant:{"module","missing-feature"}){
        const auto content=ContentSet::load({base,root/("connection-"+std::string(variant))},&shared->data);bool rejected=false;try{auto screen=page(content);}catch(const std::exception &){rejected=true;}require(rejected,"Invalid connection provider initialized");
    }
    {
        auto token=std::make_shared<std::atomic_bool>(false);auto screen=page(defaults,"en-xa",0,token);screen->update(801);screen->update(1402);screen->update(1502);
        LoadingSequenceView view(*renderer,shared->assets->fonts,shared->assets->theme,screen.get());view.draw(*screen);check(SDL_RenderPresent(renderer.get()));
        const auto before=x(*screen,"start_target");screen->buttons.activate("onboarding_return");token->store(true);screen->update(3000);require(x(*screen,"start_target")==before && !screen->takeReturnRequest(),"Cancellation advanced accepted movement or delivered Return");screen->cancel();require(!screen->takeReturnRequest() && !screen->takeGatewayDiallerRequest() && !screen->animating() && !screen->buttons.get("loading.start_target"),"Cancelled sequence retained controls, animation or requests");
    }
    const auto click=[&](Frontend &frontend,SDL_Rect rect,std::uint32_t now){SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_UP;event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;check(SDL_RenderCoordinatesToWindow(renderer.get(),rect.x+rect.w/2.f,rect.y+rect.h/2.f,&event.button.x,&event.button.y));check(SDL_PushEvent(&event));while(SDL_PollEvent(&event))if(event.type==SDL_EVENT_MOUSE_BUTTON_UP)frontend.event(event,now);};
    shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/"handoff"},&shared->data));
    {
        Frontend frontend(*window,*renderer,*shared,0);click(frontend,frontend.login()->controls.buttons.get("newgame")->bounds,100);frontend.update(101);click(frontend,frontend.about()->buttons.get("publicserver_ok")->bounds,102);frontend.update(1102);click(frontend,frontend.publicMenu()->buttons.get("publicserver_option1")->bounds,1103);click(frontend,frontend.membership()->buttons.get("publicserver_continue")->bounds,1104);
        auto input=frontend.registration()->input();require(input->replace("registration_name","Draft") && input->replace("registration_password","pw") && input->replace("registration_password2","pw"),"Could not fill registration");click(frontend,frontend.registration()->buttons.get("registration_done")->bounds,1105);click(frontend,frontend.gateway()->buttons.get("nearestgateway_location 0")->bounds,1106);
        const auto bytes=Detail::readFile(root/"active/Draft.usr",256*1024);const auto image=root/"graphics/start/gateway.tif",parked=root/"parked-gateway.tif";fs::rename(image,parked);
        const auto old=frontend.explanation()->buttons.get("gateway_done");click(frontend,old->bounds,1107);require(frontend.explanation() && !frontend.connection() && frontend.explanation()->buttons.get("gateway_done")==old && frontend.explanation()->messages.visible(),"Missing future gateway art discarded explanation");
        fs::rename(parked,image);click(frontend,frontend.explanation()->buttons.get("msgbox_close")->bounds,1108);click(frontend,old->bounds,1109);require(frontend.connection() && !frontend.explanation() && frontend.onboardingProfile(),"Done retry failed to open a prepared connection scene");
        for(const auto t:{1910u,2511u,3011u,3512u,4012u,4513u})frontend.update(t);
        require(frontend.connection()->messages.visible() && frontend.onboardingProfile()->stage==OnboardingProfile::Stage::GatewaySelected && !fs::exists(root/"active/Draft.tmp") && Detail::readFile(root/"active/Draft.usr",256*1024)==bytes,"Dialler boundary fabricated completion or rewrote checkpoint");
        click(frontend,frontend.connection()->buttons.get("msgbox_close")->bounds,4514);click(frontend,frontend.connection()->buttons.get("onboarding_return")->bounds,4515);require(frontend.login() && !frontend.connection() && !frontend.onboardingProfile(),"Return retained gateway connection ownership");fs::remove(root/"active/Draft.usr");
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && shared->profiles->list().entries.size()==1,"Connection changed unrelated profile storage");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n'<<"Gateway connection clocks, native branches, scene transactions and handoff passed\n";
}
}
int main(int argc,char **argv){try{if(argc!=5)throw std::invalid_argument("Expected ROOT DATA BASE FALLBACK");const auto path=[](const char *s){const std::string_view v(s);return fs::path(std::u8string(v.begin(),v.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]));return 0;}catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}}
