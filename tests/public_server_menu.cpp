// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "initial_loading_fixture.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <iostream>
#include <fstream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool value,const char *why){if(!value)throw std::runtime_error(why);}
void check(bool value){if(!value)throw std::runtime_error(SDL_GetError());}
struct SdlLifetime{~SdlLifetime(){SDL_Quit();}};
std::string utf8(const fs::path &path){const auto value=path.u8string();return {value.begin(),value.end()};}
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &fallback){
    std::vector<std::string> args{"test","--login","macos",utf8(root),utf8(data),utf8(base),"--profiles",utf8(root/"active"),"--retired-profiles",utf8(root/"retired"),"--fallback",utf8(fallback)};
    std::vector<char*> argv;for(auto &arg:args)argv.push_back(arg.data());
    auto startup=loadCatalogLogin(static_cast<int>(argv.size()),argv.data(),1);
    const auto original=Detail::readFile(root/"active/Agent.usr",1024);
    const SdlLifetime sdl;check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite public-server menu",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto &defaults=*startup->content;
    const auto page=[&](const ContentSet &content,std::string locale,std::uint32_t now) {
        return std::make_unique<PublicServerMenu>(startup->data,content.catalogs(),std::move(locale),startup->assets->fonts,false,now,startup->resources.get());
    };
    const auto key=[&](PublicServerMenu &menu,SDL_Keycode code){SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.windowID=SDL_GetWindowID(window.get());event.key.key=code;menu.event(*renderer,event,1001);};
    {
        auto menu=page(defaults,"en",100);
        PublicServerMenuView view(*renderer,startup->assets->fonts,startup->assets->theme,*menu);
        require(!menu->takeError() && menu->animating(),"Default menu failed to start");
        const auto title=menu->buttons.get("publicserver_maintitle"),subtitle=menu->buttons.get("publicserver_subtitle");
        require(title && title->caption=="Uplink" && title->bounds.x==80 && title->bounds.y==60 && title->bounds.w==350 && title->bounds.h==25,"Menu main title changed");
        require(subtitle && subtitle->caption=="Public server Main Menu" && subtitle->bounds.y==80,"Menu subtitle changed");
        auto first=menu->buttons.get("publicserver_icon0"),second=menu->buttons.get("publicserver_option1");
        require(first->bounds.x==-350 && first->bounds.y==120 && first->bounds.w==16 && first->bounds.h==16,"Icon did not begin offscreen");
        require(second->bounds.x==-300 && second->bounds.y==145 && second->bounds.w==300 && second->bounds.h==32,"Label did not begin offscreen");
        require(first->tooltip=="Find out who we are and what we do" && second->caption=="Register as an Agent" && second->tooltip=="Click to register yourself as a new Uplink Agent","Native option strings changed");
        view.draw(*menu);check(SDL_RenderPresent(renderer.get()));
        menu->update(350);require(first->bounds.x==-126 && first->bounds.y==124 && second->bounds.x==-191 && second->bounds.y==147,"Movement lost float-rate truncation or common start time");
        menu->buttons.activate("publicserver_icon1");require(menu->takeRequest()==PublicServerDestination::Membership,"Movement incorrectly guarded navigation");
        menu->update(600);require(first->bounds.x==100 && first->bounds.y==130 && second->bounds.x==-81 && menu->animating(),"First arrival waited for the second row");
        menu->update(1100);require(second->bounds.x==140 && second->bounds.y==155 && !menu->animating(),"Second arrival missed 1000 milliseconds");
        for(auto code:{SDLK_RETURN,SDLK_KP_ENTER,SDLK_ESCAPE})key(*menu,code);
        require(!menu->takeRequest(),"Keyboard invented a menu action");
        for(int i=0;i<2;++i)for(const auto prefix:{"publicserver_icon","publicserver_option"}){
            menu->buttons.activate(std::string(prefix)+std::to_string(i));
            require(menu->takeRequest()==(i==0?PublicServerDestination::About:PublicServerDestination::Membership),"Icon and label disagreed on destination");
        }
        {
            view.draw(*menu);const SDL_Rect region{101,131,1,1};
            std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixel(SDL_RenderReadPixels(renderer.get(),&region),SDL_DestroySurface);check(bool(pixel));
            std::uint8_t r,g,b,a;check(SDL_ReadSurfacePixel(pixel.get(),0,0,&r,&g,&b,&a));
            require(r==40 && g==60 && b==80,"Normal menu icon selected wrong bitmap or blended its RGB");
        }
        for(auto action:{PointerAction::Move,PointerAction::Down,PointerAction::Up}){
            menu->buttons.pointer(action,105,135);view.draw(*menu);
            const SDL_Rect region{101,131,1,1};
            std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixel(SDL_RenderReadPixels(renderer.get(),&region),SDL_DestroySurface);check(bool(pixel));
            std::uint8_t r,g,b,a;check(SDL_ReadSurfacePixel(pixel.get(),0,0,&r,&g,&b,&a));
            const bool pressed=action==PointerAction::Down;
            require(r==(pressed?160:80) && g==(pressed?60:120) && b==(pressed?40:160),"Menu icon selected wrong bitmap or blended its RGB");
        }
        menu->cancel();menu->buttons.activate("publicserver_icon0");menu->update(5000);
        require(!menu->takeRequest() && !menu->animating() && !menu->buttons.get("publicserver_icon0"),"Cancelled menu retained controls/work");
    }
    {
        auto menu=page(defaults,"en",0xffffff00U);menu->update(244);require(menu->buttons.get("publicserver_icon0")->bounds.x==100 && menu->animating(),"Menu movement failed uint32 wrap");
        menu->update(744);require(!menu->animating(),"Wrapped menu movement did not finish");
    }
    {
        const auto content=ContentSet::load({base,root/"menu-translation"},&startup->data);
        require(content.sha256()==defaults.sha256(),"Menu translation changed gameplay identity");
        auto menu=page(content,"fr",0);
        PublicServerMenuView view(*renderer,startup->assets->fonts,startup->assets->theme,*menu);
        if (const auto error=menu->takeError())throw std::runtime_error("French menu preparation: "+*error);
        require(menu->buttons.get("publicserver_maintitle")->caption=="Serveur"
            && menu->buttons.get("publicserver_option0")->caption=="Retour"
            && menu->buttons.get("publicserver_icon0")->tooltip=="Informations","French menu catalogs were bypassed");
        menu->update(500);require(menu->buttons.get("publicserver_icon0")->bounds.x==100 && menu->animating(),"Translation changed first arrival timing");
        menu->update(1000);require(!menu->animating(),"Translation changed second arrival timing");
        menu->buttons.activate("publicserver_option0");require(menu->takeRequest()==PublicServerDestination::About,"Translation changed C++ About routing");
        menu->buttons.activate("publicserver_option1");require(menu->takeRequest()==PublicServerDestination::Membership,"Translation changed C++ membership routing");
        view.draw(*menu);check(SDL_RenderPresent(renderer.get()));
    }
    for(const auto variant:{"menu-layout","menu-glyph","menu-tooltip-glyph","missing-menu-base"}){
        const auto content=ContentSet::load(std::string_view(variant)=="missing-menu-base"
            ? std::vector<fs::path>{root/variant} : std::vector<fs::path>{base,root/variant},&startup->data);
        auto menu=page(content,"fr",0);
        require(menu->takeError() && !menu->buttons.get("publicserver_icon0") && menu->messages.visible(),"Rejected menu text published controls or lost feedback");
        PublicServerMenuView view(*renderer,startup->assets->fonts,startup->assets->theme,*menu);
        view.draw(*menu);check(SDL_RenderPresent(renderer.get()));
        menu->buttons.activate("onboarding_return");require(menu->takeReturnRequest() && !menu->takeRequest(),"Preparation failure disabled Return or navigated");
    }
    for(const auto variant:{"menu-retired-feature","menu-retired-target"}){
        bool rejected=false;
        try{ContentSet::load({base,root/variant},&startup->data);}catch(const std::exception &error){
            rejected=std::string_view(error.what()).find(std::string_view(variant)=="menu-retired-feature"?"public-server-menu-v1":"onboarding.public-server-menu")!=std::string_view::npos;
        }
        require(rejected,"Retired menu API was accepted");
    }
    {
        auto menu=page(defaults,"fr",0);
        PublicServerMenuView view(*renderer,startup->assets->fonts,startup->assets->theme,*menu);menu->update(1000);view.draw(*menu);check(SDL_RenderPresent(renderer.get()));
        require(!menu->takeError(),"Fallback menu layout/draw failed");menu->buttons.activate("publicserver_icon0");menu->cancel();
        require(!menu->takeRequest() && !menu->animating(),"Owner cancellation delivered pending navigation");
    }
    {
        auto previous=page(defaults,"en",0);auto images=previous->images();previous.reset();
        ButtonManager controls;
        MessageBox messages(startup->data,controls,startup->assets->fonts,defaults.catalogs(),"en",1024,768);
        controls.enableTooltips(startup->data,startup->assets->fonts,"en",768,true);
        auto sibling=controls.add("onboarding_return",{900,10,100,20});sibling->caption="Foreign";
        messages.show(defaults.catalogs().lookup("en","hacker-elite:ui.action.failed.title"),
                      defaults.catalogs().lookup("en","hacker-elite:ui.action.failed.body"),0);
        const auto modal=controls.get("msgbox_title");
        {
            PublicServerMenu menu(startup->data,defaults.catalogs(),"en",startup->assets->fonts,false,0,nullptr,controls,messages,images);
            require(menu.images()==images && menu.buttons.get("onboarding_return")==sibling && menu.registrations().size()==6,"Embedded menu changed image/control ownership");
            menu.update(1000);menu.buttons.activate("publicserver_option0");require(menu.takeRequest()==PublicServerDestination::About,"Embedded menu lost C++ routing");
        }
        require(controls.get("onboarding_return")==sibling && controls.get("msgbox_title")==modal && !controls.get("publicserver_icon0"),"Menu teardown removed foreign state or retained rows");
        const auto broken=ContentSet::load({base,root/"menu-glyph"},&startup->data);
        bool rejected=false;
        try{PublicServerMenu menu(startup->data,broken.catalogs(),"fr",startup->assets->fonts,false,0,nullptr,controls,messages,images);}
        catch(const std::exception &){rejected=true;}
        require(rejected && controls.get("onboarding_return")==sibling && controls.get("msgbox_title")==modal && !controls.get("publicserver_option0"),"Rejected embedded menu published controls or changed foreign state");
        messages.close();
    }
    const auto release=[&](Frontend &frontend,SDL_Rect bounds,std::uint32_t now){
        SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_UP;event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(),bounds.x+bounds.w/2.f,bounds.y+bounds.h/2.f,&event.button.x,&event.button.y));
        check(SDL_PushEvent(&event));while(SDL_PollEvent(&event))if(event.type==SDL_EVENT_MOUSE_BUTTON_UP)frontend.event(event,now);
    };
    for(const auto variant:{"default","missing-menu-base","menu-glyph"}){
        std::vector<fs::path> paths{base};
        if(std::string_view(variant)=="missing-menu-base")paths[0]=root/variant;
        else if(std::string_view(variant)!="default")paths.push_back(root/variant);
        auto resources=std::make_unique<Resources>();resources->load(root,ResourceVariant::MacOS);
        auto assets=std::make_unique<LoginAssets>(*resources,std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback,Detail::maxResourceBytes)});assets->loadPointerImages(*resources);
        CatalogLoginData candidate{startup->data,std::make_unique<const ContentSet>(ContentSet::load(paths,&startup->data)),std::move(assets),std::string_view(variant)=="menu-glyph"?"fr":"en",false,{},{},{},std::move(resources),ResourceVariant::MacOS};
        Frontend frontend(*window,*renderer,candidate,Test::initialTime(0));release(frontend,frontend.login()->controls.buttons.get("newgame")->bounds,Test::initialTime(100));Test::finishInitialLoading(frontend,Test::initialTime(100));
        auto old=frontend.about()->buttons.get("publicserver_message");release(frontend,frontend.about()->buttons.get("publicserver_ok")->bounds,102);
        if(std::string_view(variant)=="default"){
            require(frontend.publicMenu() && !frontend.about() && !frontend.failed(),"Menu candidate did not replace About");
            frontend.update(1102);release(frontend,frontend.publicMenu()->buttons.get("publicserver_option0")->bounds,1103);
            require(frontend.about() && !frontend.publicMenu() && frontend.about()->buttons.get("publicserver_message")->caption.empty(),"Menu About navigation retained old caption/movement");
            SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.windowID=SDL_GetWindowID(window.get());event.key.key=SDLK_RETURN;frontend.event(event,1104);
            require(frontend.publicMenu() && frontend.publicMenu()->buttons.get("publicserver_icon0")->bounds.x==-350,"Menu reentry did not restart movement");
            release(frontend,frontend.publicMenu()->buttons.get("onboarding_return")->bounds,1105);require(frontend.login() && !frontend.publicMenu(),"Return during movement did not restore login");
        }else{
            require(frontend.about() && !frontend.publicMenu() && frontend.failed() && frontend.about()->buttons.get("publicserver_message")==old && frontend.about()->messages.visible(),"Rejected menu candidate replaced About");
            frontend.about()->messages.close();release(frontend,frontend.about()->buttons.get("onboarding_return")->bounds,103);require(frontend.login(),"Failed candidate trapped the player");
        }
    }
    for(const auto name:{"menuscreenoption.tif","menuscreenoption_h.tif","menuscreenoption_c.tif"}){
        const auto path=root/"graphics"/name;const auto bytes=Detail::readFile(path,Detail::maxResourceBytes);
        for(bool corrupt:{false,true}){
            fs::remove(path);if(corrupt){std::ofstream out(path);out<<"broken";}
            auto menu=page(defaults,"en",0);require(menu->takeError().has_value() && !menu->buttons.get("publicserver_icon0"),"Missing/corrupt menu art published a partial page");
            std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
        }
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && fs::is_empty(root/"retired"),"Menu navigation changed profiles");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';
    std::cout<<"C++ public-server menu movement, state rendering, catalogs, navigation and lifetime contracts passed\n";
}
}
int main(int argc,char *argv[]){
    try{if(argc!=5)return 2;const auto path=[](const char *value){const std::string_view s(value);return fs::path(std::u8string(s.begin(),s.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]));return 0;}
    catch(const std::exception &error){std::cerr<<"Menu: "<<error.what()<<'\n';return 1;}
}
