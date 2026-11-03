// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool value,const char *why){if(!value)throw std::runtime_error(why);}
void check(bool value){if(!value)throw std::runtime_error(SDL_GetError());}
struct SdlLifetime{~SdlLifetime(){SDL_Quit();}};
std::string utf8(const fs::path &p){const auto s=p.u8string();return {s.begin(),s.end()};}
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &fallback){
    std::vector<std::string> args{"test","--login","macos",utf8(root),utf8(data),utf8(base),"--profiles",utf8(root/"active"),"--retired-profiles",utf8(root/"retired"),"--fallback",utf8(fallback)};
    std::vector<char*> argv;for(auto &arg:args)argv.push_back(arg.data());
    auto startup=loadCatalogLogin(static_cast<int>(argv.size()),argv.data(),1,true);
    const auto original=Detail::readFile(root/"active/Agent.usr",1024);
    const SdlLifetime sdl;check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite About",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto key=[&](PublicServerAbout &page,SDL_Keycode code,std::uint32_t now,SDL_WindowID id=0){
        SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.windowID=id?id:SDL_GetWindowID(window.get());event.key.key=code;page.event(*renderer,event,now);
    };
    const auto release=[&](Frontend &menu,SDL_Rect bounds,std::uint32_t now){
        SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_UP;event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(),bounds.x+bounds.w/2.f,bounds.y+bounds.h/2.f,&event.button.x,&event.button.y));check(SDL_PushEvent(&event));
        bool delivered=false;while(SDL_PollEvent(&event))if(event.type==SDL_EVENT_MOUSE_BUTTON_UP){menu.event(event,now);delivered=true;}
        require(delivered,"Queued release did not reach frontend");
    };
    const auto &defaults=*startup->content;
    const auto body=defaults.catalogs().lookup("en","org.hackerelite.base:public-server.about.body").message.text;
    {
        PublicServerAbout page(startup->data,defaults,"en",startup->assets->fonts,false,100);
        PublicServerAboutView view(*renderer,startup->assets->fonts,startup->assets->theme);
        require(page.text().empty() && page.animating(),"About did not start with an empty animated message");
        auto title=page.buttons.get("publicserver_maintitle"), subtitle=page.buttons.get("publicserver_subtitle"), message=page.buttons.get("publicserver_message"), ok=page.buttons.get("publicserver_ok");
        require(title && title->caption=="Uplink" && title->bounds.x==80 && title->bounds.y==60 && title->bounds.w==350 && title->bounds.h==25,"Native main heading changed");
        require(subtitle && subtitle->caption=="About us" && subtitle->bounds.y==80 && subtitle->bounds.h==20,"Native subtitle changed");
        require(message && message->bounds.x==50 && message->bounds.y==120 && message->bounds.w==400 && message->bounds.h==245,"Native message geometry changed");
        require(ok && ok->caption=="OK" && ok->tooltip=="OK" && ok->bounds.x==300 && ok->bounds.y==370 && ok->bounds.w==40 && ok->bounds.h==20,"Native OK geometry/caption changed");
        key(page,SDLK_RETURN,101,SDL_GetWindowID(window.get())+1);key(page,SDLK_ESCAPE,101);require(!page.takeMenuRequest(),"Foreign-window input or Escape navigated");
        key(page,SDLK_RETURN,101);require(page.takeMenuRequest() && page.animating(),"Return waited for caption completion");
        page.update(1100);require(!page.text().empty() && body.starts_with(page.text()) && page.text()!=body,"About did not reveal an intermediate prefix");
        page.update(2100);require(page.text()==body && !page.animating() && !page.takeError(),"About did not complete at 2000 ms");
        view.draw(page);check(SDL_RenderPresent(renderer.get()));
        page.buttons.pointer(PointerAction::Down,310,380);page.buttons.pointer(PointerAction::Up,310,380);require(page.takeMenuRequest(),"OK lost release-position navigation");
        key(page,SDLK_KP_ENTER,2101);require(page.takeMenuRequest(),"Keypad Enter lost native navigation");
        page.cancel();key(page,SDLK_RETURN,2102);page.update(5000);require(!page.takeMenuRequest() && !page.animating() && !page.buttons.get("publicserver_message"),"Cancelled page retained work/input");
    }
    for(const auto variant:{"custom","silent","late-present","failed-start","failed-action","foreign","layout","glyph","tooltip-glyph","duration","duplicate","wrong-result","loop","forbidden"}){
        const auto content=ContentSet::load({base,root/variant},&startup->data);
        if(std::string_view(variant)=="custom")fs::remove_all(root/variant/"scripts");
        PublicServerAbout page(startup->data,content,"fr",startup->assets->fonts,false,0);
        PublicServerAboutView view(*renderer,startup->assets->fonts,startup->assets->theme);
        if(std::string_view(variant)=="custom"){
            require(page.buttons.get("publicserver_maintitle")->caption=="Page FR","Custom French catalog was not selected");
            page.update(1);require(page.text()=="A\u0301","About reveal split a grapheme");
            page.update(2);require(page.text()=="A\u0301V" && !page.takeError(),"Custom source/catalog/reveal failed");
            key(page,SDLK_RETURN,3);require(page.messages.visible() && !page.takeMenuRequest(),"Custom action fell back to default navigation");
            page.messages.update(10000);require(page.messages.text()=="Reply","Custom message used wrong catalog");page.messages.close();
            key(page,SDLK_RETURN,4);require(page.takeMenuRequest() && !page.takeError(),"Healthy VM state did not survive actions");
        }else if(std::string_view(variant)=="silent"){
            page.update(10000);key(page,SDLK_RETURN,10001);require(!page.buttons.get("publicserver_ok") && page.text().empty() && !page.takeMenuRequest() && !page.takeError(),"Suppression ran default page/action");
        }else if(std::string_view(variant)=="late-present"){
            require(!page.buttons.get("publicserver_ok"),"Suppressed start unexpectedly presented controls");
            key(page,SDLK_RETURN,1);page.update(3);require(page.text()=="A\u0301V" && page.buttons.get("publicserver_ok"),"Action could not present a previously suppressed page");
            page.buttons.activate("publicserver_ok");require(page.takeMenuRequest() && !page.takeError(),"Late-created OK lost its selected callback");
        }else if(std::string_view(variant)=="failed-action"){
            page.update(2);const auto old=page.text();key(page,SDLK_RETURN,3);
            require(page.takeError().has_value() && !page.takeMenuRequest() && page.text()==old && page.messages.visible(),"Failed action published menu request or erased accepted text");
        }else require(page.takeError().has_value() && !page.buttons.get("publicserver_ok") && page.messages.visible(),"Bad About script published page effects");
        view.draw(page);check(SDL_RenderPresent(renderer.get()));
        page.buttons.activate("onboarding_return");require(page.takeReturnRequest(),"Custom failure disabled engine Return");
    }
    for(const auto variant:{"module","missing-feature"}){
        const auto content=ContentSet::load({base,root/variant},&startup->data);bool rejected=false;
        try{PublicServerAbout page(startup->data,content,"en",startup->assets->fonts,false,0);}catch(const std::exception &){rejected=true;}
        require(rejected,"Invalid About provider initialized");
    }
    {
        PublicServerAbout page(startup->data,defaults,"en-xa",startup->assets->fonts,false,0);
        PublicServerAboutView view(*renderer,startup->assets->fonts,startup->assets->theme);page.update(2000);
        require(page.text().starts_with("⟦") && !page.takeError(),"Pseudo About failed glyph/layout/reveal checks");view.draw(page);check(SDL_RenderPresent(renderer.get()));
    }
    {
        auto cancellation=std::make_shared<std::atomic_bool>(false);
        PublicServerAbout page(startup->data,defaults,"en",startup->assets->fonts,false,0,cancellation);
        key(page,SDLK_RETURN,1);cancellation->store(true);page.update(5000);
        require(!page.takeMenuRequest() && !page.animating() && page.text().empty(),"Owner cancellation delivered a pending request or caption");
    }
    for(const auto variant:{"default","module","failed-start","missing-feature","handoff-failed","handoff-duplicate"}){
        std::vector<fs::path> paths{base,root/(std::string_view(variant).starts_with("handoff-")?variant:"handoff")};
        if(std::string_view(variant)!="default" && !std::string_view(variant).starts_with("handoff-"))paths.push_back(root/variant);
        Resources resources;resources.load(root,ResourceVariant::MacOS);
        auto assets=std::make_unique<LoginAssets>(resources,std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback,Detail::maxResourceBytes)});assets->loadPointerImages(resources);
        CatalogLoginData candidate{startup->data,std::make_unique<const ContentSet>(ContentSet::load(paths,&startup->data)),std::move(assets),"en",false,{},{},{},{}};
        Frontend menu(*window,*renderer,candidate,0);
        release(menu,menu.login()->controls.buttons.get("newgame")->bounds,100);
        require(menu.loading() && !menu.about(),"Handoff replaced screen inside the action callback");
        release(menu,{300,370,40,20},100);require(menu.loading() && !menu.about(),"Queued input advanced before the update handoff");
        const auto old=menu.loading()->buttons.get("firsttimeloading_text");menu.update(101);
        if(std::string_view(variant)=="default"){
            require(menu.about() && !menu.loading() && !menu.about()->buttons.get("firsttimeloading_text") && !menu.about()->messages.visible() && !menu.failed(),"Selected handoff did not replace loading after update");
            menu.draw(0);check(SDL_RenderPresent(renderer.get()));
            release(menu,menu.about()->buttons.get("publicserver_ok")->bounds,102);require(menu.about()->messages.visible(),"Pending menu destination was silent");
            menu.about()->messages.update(10000);require(menu.about()->messages.text()=="The public-server menu is not implemented yet.","Unavailable route reported fake success");menu.about()->messages.close();
            release(menu,menu.about()->buttons.get("onboarding_return")->bounds,103);require(menu.login() && !menu.about() && menu.login()->controls.buttons.get("userid_name")->caption.empty(),"About Return did not create fresh login");
        }else{
            require(menu.loading() && !menu.about() && menu.failed() && menu.loading()->buttons.get("firsttimeloading_text")==old && menu.loading()->messages.visible(),"Failed candidate/handoff discarded loading or called default About");
            menu.loading()->messages.close();release(menu,menu.loading()->buttons.get("onboarding_return")->bounds,102);require(menu.login() && !menu.loading(),"Failed destination trapped the player");
        }
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && fs::is_empty(root/"retired"),"About navigation changed profiles");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';
    std::cout<<"About handoff, native presentation/reveal, selected navigation, locale/failure/cancellation contracts passed\n";
}
}
int main(int argc,char *argv[]){
    try{if(argc!=5)return 2;const auto path=[](const char *v){const std::string_view s(v);return fs::path(std::u8string(s.begin(),s.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]));return 0;}
    catch(const std::exception &error){std::cerr<<"About: "<<error.what()<<'\n';return 1;}
}
