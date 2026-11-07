// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "initial_loading_fixture.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <array>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool value,const char *why) { if(!value)throw std::runtime_error(why); }
void check(bool value) { if(!value)throw std::runtime_error(SDL_GetError()); }
struct SdlLifetime { ~SdlLifetime(){SDL_Quit();} };
std::string utf8(const fs::path &p) { const auto value=p.u8string();return {value.begin(),value.end()}; }
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &fallback) {
    std::vector<std::string> args{"test","--login","macos",utf8(root),utf8(data),utf8(base),"--profiles",utf8(root/"active"),"--fallback",utf8(fallback)};
    std::vector<char*> argv;for(auto &arg:args)argv.push_back(arg.data());
    auto shared=loadCatalogLogin(static_cast<int>(argv.size()),argv.data(),1,true);
    const auto original=Detail::readFile(root/"active/Agent.usr",1024);
    const SdlLifetime sdl;check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite gateway explanation",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto page=[&](const ContentSet &content,std::string locale,const Resources *resources) {
        return std::make_unique<GatewayExplanation>(shared->data,content,std::move(locale),shared->assets->fonts,false,resources,100);
    };
    const auto key=[&](GatewayExplanation &screen,SDL_Keycode code,SDL_WindowID id=0) {
        SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.windowID=id?id:SDL_GetWindowID(window.get());event.key.key=code;screen.event(*renderer,event,101);
    };
    const auto &defaults=*shared->content;
    {
        auto screen=page(defaults,"en",shared->resources.get());
        const auto title=screen->buttons.get("gateway_maintitle"),subtitle=screen->buttons.get("gateway_subtitle"),body=screen->buttons.get("gateway_explanation"),done=screen->buttons.get("gateway_done");
        require(!screen->takeError() && screen->text().size()==601 && screen->text().starts_with("Registration is now taking place.\n\n")
            && screen->text().ends_with("cost 300 credits a month.") && !screen->animating(),"Native explanation was not immediate and complete");
        require(title && title->caption=="Uplink Registration" && title->bounds.x==80 && title->bounds.y==60 && title->bounds.w==350 && title->bounds.h==25,"Explanation title changed");
        require(subtitle && subtitle->caption=="Your Gateway computer" && subtitle->bounds.y==80 && subtitle->bounds.h==20,"Explanation subtitle changed");
        require(body && body->caption==screen->text() && body->bounds.x==100 && body->bounds.y==130 && body->bounds.w==380 && body->bounds.h==270,"Explanation body rectangle changed");
        require(done && done->caption=="Done" && done->tooltip=="Click here when finished" && done->bounds.x==270 && done->bounds.y==380 && done->bounds.w==100 && done->bounds.h==20,"Done presentation changed");
        const auto server=screen->buttons.get("start_target");require(server && server->bounds.x==490 && server->bounds.y==320 && server->bounds.w==100 && server->bounds.h==100,"Retained server geometry changed");
        GatewayExplanationView view(*renderer,shared->assets->fonts,shared->assets->theme,*screen);view.draw(*screen);
        std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(pixels));
        Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(pixels.get(),500,330,&r,&g,&b,&a));
        // NONE copies source alpha into RGBA targets; RGB-only windows report 255.
        const Uint8 expectedAlpha=SDL_ISPIXELFORMAT_ALPHA(pixels->format)?216:255;
        if(std::array{r,g,b,a}!=std::array<Uint8,4>{180,90,30,expectedAlpha})throw std::runtime_error("Server pixel RGBA="+std::to_string(r)+","+std::to_string(g)+","+std::to_string(b)+","+std::to_string(a)
            +"; surface="+std::to_string(pixels->w)+"x"+std::to_string(pixels->h)+"; format="+SDL_GetPixelFormatName(pixels->format));
        const auto background=shared->assets->theme.color("Background").rgb();unsigned ink=0;
        for(int y=140;y<370;++y)for(int x=110;x<470;++x){check(SDL_ReadSurfacePixel(pixels.get(),x,y,&r,&g,&b,&a));if(r!=background.r || g!=background.g || b!=background.b)++ink;}
        require(ink>0,"Explanation text disappeared under the server scissor");check(SDL_RenderPresent(renderer.get()));
        screen->buttons.pointer(PointerAction::Move,110,140);screen->buttons.pointer(PointerAction::Up,110,140);require(!screen->buttons.highlighted() && !screen->takeConnectionRequest(),"Passive body handled input");
        key(*screen,SDLK_ESCAPE);key(*screen,SDLK_RETURN,SDL_GetWindowID(window.get())+1);require(!screen->takeConnectionRequest(),"Escape or foreign-window Enter navigated");
        key(*screen,SDLK_RETURN);require(screen->takeConnectionRequest() && !screen->takeConnectionRequest(),"Enter did not publish one connection intent");
        key(*screen,SDLK_KP_ENTER);require(screen->takeConnectionRequest(),"Keypad Enter did not use Done");
        unsigned invoked=0;done->on(PointerAction::Up,[&](Button &){++invoked;});key(*screen,SDLK_RETURN);require(invoked==1 && !screen->takeConnectionRequest(),"Enter bypassed the retained Done callback");
        // Accepted CPU/image uploads survive removal of their loose source file.
        const auto image=root/"graphics/start/publicaccessserver.tif",parked=root/"parked-server.tif";fs::rename(image,parked);view.draw(*screen);check(SDL_RenderPresent(renderer.get()));fs::rename(parked,image);
    }
    {
        const auto content=ContentSet::load({base,root/"explanation-translation"},&shared->data);
        require(content.sha256()==defaults.sha256(),"Explanation translation changed gameplay identity");
        auto screen=page(content,"fr",shared->resources.get());
        require(!screen->takeError() && screen->buttons.get("gateway_maintitle")->caption=="Page FR"
            && screen->text()=="A\u0301V" && screen->buttons.get("gateway_done")->caption=="Continuer"
            && screen->buttons.get("gateway_done")->tooltip=="Connexion" && screen->buttons.get("start_target") && !screen->animating(),
            "Translation bypassed fixed immediate presentation or removed server art");
        key(*screen,SDLK_RETURN);require(screen->takeConnectionRequest(),"Translation changed C++ Done intent");
        GatewayExplanationView view(*renderer,shared->assets->fonts,shared->assets->theme,*screen);view.draw(*screen);check(SDL_RenderPresent(renderer.get()));
    }
    for(const auto variant:{"layout","glyph","tooltip-glyph","missing-base"}) {
        const auto path=root/(std::string("explanation-")+variant);
        const auto content=ContentSet::load(std::string_view(variant)=="missing-base"
            ? std::vector<fs::path>{path} : std::vector<fs::path>{base,path},&shared->data);
        auto screen=page(content,"fr",shared->resources.get());
        require(screen->takeError() && !screen->buttons.get("gateway_done") && !screen->buttons.get("gateway_explanation")
            && !screen->buttons.get("start_target") && screen->messages.visible(),"Failed preparation published a partial explanation or lost feedback");
        key(*screen,SDLK_RETURN);require(!screen->takeConnectionRequest(),"Failed page accepted Done");
        GatewayExplanationView view(*renderer,shared->assets->fonts,shared->assets->theme,*screen);view.draw(*screen);check(SDL_RenderPresent(renderer.get()));
        screen->buttons.activate("onboarding_return");require(screen->takeReturnRequest(),"Text failure disabled Return");
    }
    for(const auto variant:{"feature","target"}) {
        bool rejected=false;
        try{ContentSet::load({base,root/(std::string("explanation-retired-")+variant)},&shared->data);}catch(const std::exception &failure){
            rejected=std::string_view(failure.what()).find(std::string_view(variant)=="feature"?"gateway-explanation-v1":"onboarding.gateway-explanation")!=std::string_view::npos;
        }
        require(rejected,"Retired gateway explanation API was accepted");
    }
    {
        auto screen=page(defaults,"en-xa",shared->resources.get());
        require(!screen->takeError() && screen->text().starts_with("\xe2\x9f\xa6"),"Pseudo explanation failed layout");
        GatewayExplanationView view(*renderer,shared->assets->fonts,shared->assets->theme,*screen);view.draw(*screen);check(SDL_RenderPresent(renderer.get()));
        key(*screen,SDLK_RETURN);screen->cancel();screen->update(10000);
        require(!screen->takeConnectionRequest() && !screen->animating() && !screen->buttons.get("gateway_done"),"Cancellation retained intent or controls");
        auto missing=page(defaults,"en",nullptr);
        require(missing->takeError() && !missing->buttons.get("gateway_done") && !missing->buttons.get("start_target"),"Explanation bypassed resource validation");
        missing->buttons.activate("onboarding_return");require(missing->takeReturnRequest(),"Resource failure disabled Return");
    }
    const auto click=[&](Frontend &frontend,SDL_Rect bounds,std::uint32_t now) {
        SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_UP;event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(),bounds.x+bounds.w/2.f,bounds.y+bounds.h/2.f,&event.button.x,&event.button.y));check(SDL_PushEvent(&event));
        while(SDL_PollEvent(&event))if(event.type==SDL_EVENT_MOUSE_BUTTON_UP)frontend.event(event,now);
    };
    const auto reachMap=[&](Frontend &frontend) {
        click(frontend,frontend.login()->controls.buttons.get("newgame")->bounds,Test::initialTime(100));Test::finishInitialLoading(frontend,Test::initialTime(100));
        require(frontend.about()!=nullptr,"Loading did not reach About");click(frontend,frontend.about()->buttons.get("publicserver_ok")->bounds,102);frontend.update(1102);
        click(frontend,frontend.publicMenu()->buttons.get("publicserver_option1")->bounds,1103);click(frontend,frontend.membership()->buttons.get("publicserver_continue")->bounds,1104);
        auto input=frontend.registration()->input();require(input->replace("registration_name","Draft") && input->replace("registration_password","pw") && input->replace("registration_password2","pw"),"Could not fill registration");
        click(frontend,frontend.registration()->buttons.get("registration_done")->bounds,1105);require(frontend.gateway()!=nullptr,"Registration did not prepare map");
    };
    shared->content=std::make_unique<const ContentSet>(ContentSet::load({base},&shared->data));
    {
        Frontend frontend(*window,*renderer,*shared,Test::initialTime(0));reachMap(frontend);
        const auto image=root/"graphics/start/publicaccessserver.tif",parked=root/"parked-server.tif";fs::rename(image,parked);
        click(frontend,frontend.gateway()->buttons.get("nearestgateway_location 3")->bounds,1106);
        require(frontend.gateway() && !frontend.explanation() && frontend.onboardingProfile() && frontend.failed() && frontend.gateway()->messages.visible(),"Failed destination discarded the published choice or map");
        const auto bytes=Detail::readFile(root/"active/Draft.usr",256*1024);fs::rename(parked,image);
        std::weak_ptr<Button> oldMap=frontend.gateway()->buttons.get("nearestgateway_largemap");
        click(frontend,frontend.gateway()->buttons.get("msgbox_yes")->bounds,1107);
        require(frontend.explanation() && !frontend.gateway() && oldMap.expired() && Detail::readFile(root/"active/Draft.usr",256*1024)==bytes,"Retry rewrote the checkpoint or failed to replace map ownership");
        const auto done=frontend.explanation()->buttons.get("gateway_done");
        const auto gateway=root/"graphics/start/gateway.tif",parkedGateway=root/"parked-gateway.tif";fs::rename(gateway,parkedGateway);
        click(frontend,done->bounds,1108);
        require(frontend.explanation() && !frontend.connection() && frontend.explanation()->buttons.get("gateway_done")==done
            && frontend.explanation()->messages.visible() && Detail::readFile(root/"active/Draft.usr",256*1024)==bytes,
            "Failed connection preparation discarded explanation or changed the checkpoint");
        fs::rename(parkedGateway,gateway);click(frontend,frontend.explanation()->buttons.get("msgbox_close")->bounds,1109);
        click(frontend,done->bounds,1110);
        require(frontend.connection() && !frontend.explanation() && frontend.connection()->text().empty()
            && frontend.onboardingProfile()->stage==OnboardingProfile::Stage::GatewaySelected && !fs::exists(root/"active/Draft.tmp"),"Connection handoff fabricated completion or initial status");
        click(frontend,frontend.connection()->buttons.get("onboarding_return")->bounds,1112);
        require(frontend.login() && !frontend.explanation() && !frontend.onboardingProfile() && !frontend.registrationDraft() && Detail::readFile(root/"active/Draft.usr",256*1024)==bytes,"Return lost the record or retained live onboarding");fs::remove(root/"active/Draft.usr");
    }
    {
        shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/"explanation-failed-start"},&shared->data));
        Frontend frontend(*window,*renderer,*shared,Test::initialTime(0));reachMap(frontend);click(frontend,frontend.gateway()->buttons.get("nearestgateway_location 0")->bounds,1106);
        require(frontend.gateway() && !frontend.explanation() && frontend.onboardingProfile(),"Invalid page discarded checkpoint or replaced map");
        click(frontend,frontend.gateway()->buttons.get("msgbox_no")->bounds,1107);require(frontend.login() && !frontend.onboardingProfile(),"Declining destination retry did not return to login");fs::remove(root/"active/Draft.usr");
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && shared->profiles->list().entries.size()==1,"Explanation changed unrelated profile bytes");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';
    std::cout<<"C++ explanation catalogs, input, artwork, retry and checkpoint ownership passed\n";
}
}
int main(int argc,char **argv) {
    try { if(argc!=5)throw std::invalid_argument("Expected ROOT DATA BASE FALLBACK");const auto path=[](const char *value){const std::string_view s(value);return fs::path(std::u8string(s.begin(),s.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]));return 0; }
    catch(const std::exception &failure){std::cerr<<failure.what()<<'\n';return 1;}
}
