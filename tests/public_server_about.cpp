// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "initial_loading_fixture.h"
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
    auto startup=loadCatalogLogin(static_cast<int>(argv.size()),argv.data(),1);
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
        PublicServerAbout page(startup->data,defaults.catalogs(),"en",startup->assets->fonts,false,100);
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
    {
        const auto content=ContentSet::load({base,root/"translation"},&startup->data);
        require(content.sha256()==defaults.sha256(),"About translation changed gameplay identity");
        PublicServerAbout page(startup->data,content.catalogs(),"fr",startup->assets->fonts,false,0);
        PublicServerAboutView view(*renderer,startup->assets->fonts,startup->assets->theme);
        require(page.buttons.get("publicserver_maintitle")->caption=="Page FR","French catalog contribution was bypassed");
        page.update(1000);require(page.text()=="A\u0301","About reveal split a grapheme or changed duration");
        page.update(2000);require(page.text()=="A\u0301V" && !page.takeError(),"Translated About layout/reveal failed");
        key(page,SDLK_RETURN,2001);require(page.takeMenuRequest(),"Translation changed C++ navigation");
        view.draw(page);check(SDL_RenderPresent(renderer.get()));
    }
    for(const auto variant:{"layout","glyph","tooltip-glyph","missing-base"}){
        const auto content=ContentSet::load(std::string_view(variant)=="missing-base"
            ? std::vector<fs::path>{root/variant} : std::vector<fs::path>{base,root/variant},&startup->data);
        PublicServerAbout page(startup->data,content.catalogs(),"fr",startup->assets->fonts,false,0);
        require(page.takeError() && !page.buttons.get("publicserver_ok") && page.messages.visible(),"Invalid About text published controls or lost feedback");
        key(page,SDLK_RETURN,1);require(!page.takeMenuRequest(),"Failed page still navigated");
        page.buttons.activate("onboarding_return");require(page.takeReturnRequest(),"Text preparation failure disabled Return");
    }
    for(const auto variant:{"about-retired-feature","about-retired-target"}){
        bool rejected=false;
        try{ContentSet::load({base,root/variant},&startup->data);}catch(const std::exception &error){
            rejected=std::string_view(error.what()).find(std::string_view(variant)=="about-retired-feature"?"public-server-about-v1":"onboarding.public-server-about")!=std::string_view::npos;
        }
        require(rejected,"Retired About API was accepted");
    }
    {
        ButtonManager controls;
        MessageBox messages(startup->data,controls,startup->assets->fonts,defaults.catalogs(),"en",1024,768);
        controls.enableTooltips(startup->data,startup->assets->fonts,"en",768,true);
        auto sibling=controls.add("onboarding_return",{900,10,100,20});sibling->caption="Foreign";
        const auto title=defaults.catalogs().lookup("en","org.hackerelite.base:ui.action.failed.title");
        const auto text=defaults.catalogs().lookup("en","org.hackerelite.base:ui.action.failed.body");
        messages.show(title,text,0);const auto modal=controls.get("msgbox_title");
        {
            PublicServerControls pageControls(startup->data,defaults.catalogs(),startup->assets->fonts,"en",false,{&controls,&messages});
            pageControls.show(title,text,1);
        }
        require(controls.get("msgbox_title")==modal,"Rejected page dialog claimed another owner's box");
        {
            PublicServerAbout page(startup->data,defaults.catalogs(),"en",startup->assets->fonts,false,0,controls,messages);
            require(page.buttons.get("onboarding_return")==sibling && page.registrations().size()==4,"Embedded About changed shared ownership");
            page.update(2000);require(page.text()==body && !page.takeError(),"Embedded About failed");
        }
        require(controls.get("onboarding_return")==sibling && controls.get("msgbox_title")==modal
            && !controls.get("publicserver_ok"),"About teardown removed foreign controls/dialog or retained rows");
        messages.close();
    }
    {
        PublicServerAbout page(startup->data,defaults.catalogs(),"fr",startup->assets->fonts,false,0);
        PublicServerAboutView view(*renderer,startup->assets->fonts,startup->assets->theme);page.update(2000);
        require(!page.text().empty() && !page.takeError(),"Fallback About failed glyph/layout/reveal checks");view.draw(page);check(SDL_RenderPresent(renderer.get()));
    }
    {
        PublicServerAbout page(startup->data,defaults.catalogs(),"en",startup->assets->fonts,false,0);
        key(page,SDLK_RETURN,1);page.cancel();page.update(5000);
        require(!page.takeMenuRequest() && !page.animating() && page.text().empty(),"Owner cancellation delivered a pending request or caption");
    }
    for(const auto variant:{"default","missing-base"}){
        std::vector<fs::path> paths{base};
        if(std::string_view(variant)=="missing-base")paths[0]=root/variant;
        auto resources=std::make_unique<Resources>();resources->load(root,ResourceVariant::MacOS);
        auto assets=std::make_unique<LoginAssets>(*resources,std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback,Detail::maxResourceBytes)});assets->loadPointerImages(*resources);
        CatalogLoginData candidate{startup->data, std::make_unique<const ContentSet>(ContentSet::load(paths, &startup->data)),
                                   std::move(assets), "en", false, {}, {}, {}, std::move(resources), ResourceVariant::MacOS};
        Frontend menu(*window,*renderer,candidate,Test::initialTime(0));
        release(menu,menu.login()->controls.buttons.get("newgame")->bounds,Test::initialTime(100));
        require(menu.loading() && !menu.about(),"Handoff replaced screen inside the action callback");
        release(menu,{300,370,40,20},Test::initialTime(100));require(menu.loading() && !menu.about(),"Queued input advanced before the update handoff");
        const auto old=menu.loading()->buttons.get("firsttimeloading_text");Test::finishInitialLoading(menu,Test::initialTime(100));
        if(std::string_view(variant)=="default"){
            require(menu.about() && !menu.loading() && !menu.about()->buttons.get("firsttimeloading_text") && !menu.about()->messages.visible() && !menu.failed(),"Selected handoff did not replace loading after update");
            menu.draw(0);check(SDL_RenderPresent(renderer.get()));
            release(menu,menu.about()->buttons.get("publicserver_ok")->bounds,102);require(menu.publicMenu() && !menu.about(),"About did not enter the public-server menu");
            release(menu,menu.publicMenu()->buttons.get("onboarding_return")->bounds,103);require(menu.login() && !menu.publicMenu() && menu.login()->controls.buttons.get("userid_name")->caption.empty(),"About Return did not create fresh login");
        }else{
            require(menu.loading() && !menu.about() && menu.failed() && menu.loading()->buttons.get("firsttimeloading_text")==old && menu.loading()->messages.visible(),"Failed candidate/handoff discarded loading or called default About");
            menu.loading()->messages.close();release(menu,menu.loading()->buttons.get("onboarding_return")->bounds,102);require(menu.login() && !menu.loading(),"Failed destination trapped the player");
        }
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && fs::is_empty(root/"retired"),"About navigation changed profiles");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';
    std::cout<<"C++ About handoff, native presentation/reveal, catalogs and shared lifetime contracts passed\n";
}
}
int main(int argc,char *argv[]){
    try{if(argc!=5)return 2;const auto path=[](const char *v){const std::string_view s(v);return fs::path(std::u8string(s.begin(),s.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]));return 0;}
    catch(const std::exception &error){std::cerr<<"About: "<<error.what()<<'\n';return 1;}
}
