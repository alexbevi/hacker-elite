// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <fstream>
#include <iostream>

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
    auto startup=loadCatalogLogin(static_cast<int>(argv.size()),argv.data(),1,true);
    const auto original=Detail::readFile(root/"active/Agent.usr",1024);
    const SdlLifetime sdl;check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite membership",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto &defaults=*startup->content;
    const auto page=[&](const ContentSet &content,std::string locale,ScriptCancellation token={}){
        return std::make_unique<PublicServerMembership>(startup->data,content,std::move(locale),startup->assets->fonts,false,100,std::move(token));
    };
    const auto key=[&](PublicServerMembership &member,SDL_Keycode code,SDL_WindowID id=0){
        SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.windowID=id?id:SDL_GetWindowID(window.get());event.key.key=code;member.event(*renderer,event,101);
    };
    {
        auto member=page(defaults,"en");
        PublicServerMembershipView view(*renderer,startup->assets->fonts,startup->assets->theme);
        const auto body=defaults.catalogs().lookup("en","org.hackerelite.base:public-server.membership.body").message.text;
        require(member->text()==body && body.size()==579 && body.find("3000 credits")!=std::string::npos && !member->animating() && !member->takeError(),"Membership did not show its complete native text immediately");
        const auto title=member->buttons.get("publicserver_maintitle"),subtitle=member->buttons.get("publicserver_subtitle"),message=member->buttons.get("publicserver_membership");
        const auto cancel=member->buttons.get("publicserver_cancel"),next=member->buttons.get("publicserver_continue");
        require(title && title->caption=="Uplink" && title->bounds.x==80 && title->bounds.y==60 && title->bounds.w==350 && title->bounds.h==25,"Membership main heading changed");
        require(subtitle && subtitle->caption=="Registration" && subtitle->bounds.x==80 && subtitle->bounds.y==80 && subtitle->bounds.h==20,"Membership subtitle changed");
        require(message && message->bounds.x==100 && message->bounds.y==110 && message->bounds.w==380 && message->bounds.h==270,"Membership text rectangle changed");
        require(cancel && cancel->caption=="Cancel" && cancel->tooltip=="Cancel registration" && cancel->bounds.x==160 && cancel->bounds.y==380 && cancel->bounds.w==100 && cancel->bounds.h==20,"Native Cancel presentation changed");
        require(next && next->caption=="Continue" && next->tooltip=="Continue registration" && next->bounds.x==270 && next->bounds.y==380 && next->bounds.w==100 && next->bounds.h==20,"Native Continue presentation changed");
        member->buttons.pointer(PointerAction::Move,110,120);member->buttons.pointer(PointerAction::Up,110,120);
        require(!member->buttons.highlighted() && !member->takeRequest(),"Passive membership body handled pointer input");
        key(*member,SDLK_ESCAPE);key(*member,SDLK_RETURN,SDL_GetWindowID(window.get())+1);require(!member->takeRequest(),"Escape or foreign-window key navigated");
        key(*member,SDLK_RETURN);require(member->takeRequest()==MembershipDestination::Registration,"Return did not invoke Continue");
        key(*member,SDLK_KP_ENTER);require(member->takeRequest()==MembershipDestination::Registration,"Keypad Enter did not invoke Continue");
        member->buttons.pointer(PointerAction::Up,170,390);require(member->takeRequest()==MembershipDestination::Menu,"Cancel lost release-position navigation");
        member->buttons.pointer(PointerAction::Up,280,390);require(member->takeRequest()==MembershipDestination::Registration,"Continue lost release-position navigation");
        member->buttons.pointer(PointerAction::Down,170,390);
        Button *invoked=nullptr;next->on(PointerAction::Up,[&](Button &button){invoked=&button;});key(*member,SDLK_RETURN);
        require(invoked==next.get() && member->buttons.state(cancel)==ButtonState::Pressed && !member->takeRequest(),"Return bypassed the retained callback or synthesized a pointer event");
        view.draw(*member);check(SDL_RenderPresent(renderer.get()));
        member->cancel();key(*member,SDLK_RETURN);member->update(10000);require(!member->takeRequest() && !member->animating() && !member->buttons.get("publicserver_continue"),"Cancelled membership retained work/input");
    }
    for(const auto variant:{"custom","silent","failed-start","failed-action","foreign","layout","glyph","tooltip-glyph","duplicate","wrong-result","wrong-type","loop","forbidden","start-request","re-present"}){
        const auto content=ContentSet::load({base,root/("membership-"+std::string(variant))},&startup->data);
        if(std::string_view(variant)=="custom")fs::remove_all(root/("membership-"+std::string(variant))/"scripts");
        auto member=page(content,"fr");PublicServerMembershipView view(*renderer,startup->assets->fonts,startup->assets->theme);
        if(std::string_view(variant)=="custom"){
            require(member->buttons.get("publicserver_maintitle")->caption=="Page FR" && member->text()=="A\u0301V" && !member->animating(),"Custom locale/body was not immediately selected");
            key(*member,SDLK_RETURN);require(member->messages.visible() && !member->takeRequest(),"Custom Continue called default navigation");
            member->messages.update(10000);require(member->messages.text()=="Reply","Custom message escaped its catalog");member->messages.close();
            key(*member,SDLK_RETURN);require(member->takeRequest()==MembershipDestination::Menu,"Selected Continue lost source snapshot/VM state");
            member->buttons.activate("publicserver_cancel");require(member->takeRequest()==MembershipDestination::Registration,"Selected Cancel received wrong action");
        }else if(std::string_view(variant)=="silent"){
            key(*member,SDLK_RETURN);member->update(10000);require(member->text().empty() && !member->buttons.get("publicserver_continue") && !member->takeRequest() && !member->takeError(),"Suppressed page or Return called default policy");
        }else if(std::string_view(variant)=="start-request"){
            require(member->takeRequest()==MembershipDestination::Registration && member->text().empty(),"Start intent lost or ran default presentation");
        }else if(std::string_view(variant)=="re-present"){
            key(*member,SDLK_RETURN);require(member->text()=="Reply" && !member->takeRequest(),"Action did not publish an immediate replacement");
            key(*member,SDLK_RETURN);require(member->takeRequest()==MembershipDestination::Registration,"Republished Continue lost its callback");
        }else if(std::string_view(variant)=="failed-action"){
            const auto old=member->buttons.get("publicserver_membership");const auto text=member->text();key(*member,SDLK_RETURN);
            require(member->takeError().has_value() && !member->takeRequest() && old==member->buttons.get("publicserver_membership") && member->text()==text && member->messages.visible(),"Failed action committed registration or erased accepted page");
        }else require(member->takeError().has_value() && member->text().empty() && !member->buttons.get("publicserver_continue") && member->messages.visible(),"Rejected start published membership controls");
        view.draw(*member);check(SDL_RenderPresent(renderer.get()));member->buttons.activate("onboarding_return");require(member->takeReturnRequest(),"Failure disabled engine Return");
    }
    for(const auto variant:{"module","missing-feature"}){
        const auto content=ContentSet::load({base,root/("membership-"+std::string(variant))},&startup->data);bool rejected=false;
        try{auto member=page(content,"en");}catch(const std::exception &){rejected=true;}
        require(rejected,"Invalid membership provider initialized");
    }
    {
        auto token=std::make_shared<std::atomic_bool>(false);auto member=page(defaults,"en-xa",token);
        PublicServerMembershipView view(*renderer,startup->assets->fonts,startup->assets->theme);require(member->text().starts_with("⟦") && !member->takeError(),"Pseudo membership failed layout");view.draw(*member);check(SDL_RenderPresent(renderer.get()));
        key(*member,SDLK_RETURN);token->store(true);member->update(10000);require(!member->takeRequest() && !member->animating(),"Owner cancellation delivered a pending request");
    }
    const auto release=[&](Frontend &frontend,SDL_Rect bounds,std::uint32_t now){
        SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_UP;event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(),bounds.x+bounds.w/2.f,bounds.y+bounds.h/2.f,&event.button.x,&event.button.y));check(SDL_PushEvent(&event));
        while(SDL_PollEvent(&event))if(event.type==SDL_EVENT_MOUSE_BUTTON_UP)frontend.event(event,now);
    };
    for(const auto variant:{"default","module","failed-start","missing-feature","start-request"}){
        std::vector<fs::path> paths{base,root/"handoff"};if(std::string_view(variant)!="default")paths.push_back(root/("membership-"+std::string(variant)));
        auto resources=std::make_unique<Resources>();resources->load(root,ResourceVariant::MacOS);
        auto assets=std::make_unique<LoginAssets>(*resources,std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback,Detail::maxResourceBytes)});assets->loadPointerImages(*resources);
        CatalogLoginData candidate{startup->data,std::make_unique<const ContentSet>(ContentSet::load(paths,&startup->data)),std::move(assets),"en",false,{},{},{},{},std::move(resources),ResourceVariant::MacOS};
        Frontend frontend(*window,*renderer,candidate,0);release(frontend,frontend.login()->controls.buttons.get("newgame")->bounds,100);frontend.update(101);
        release(frontend,frontend.about()->buttons.get("publicserver_ok")->bounds,102);frontend.update(1102);
        const auto menuIcon=frontend.publicMenu()->buttons.get("publicserver_icon0");auto images=frontend.publicMenu()->images();const std::weak_ptr<const PublicServerMenuImages> retainedImages=images;
        release(frontend,frontend.publicMenu()->buttons.get("publicserver_option1")->bounds,1103);
        if(std::string_view(variant)=="default"){
            require(frontend.membership() && !frontend.publicMenu() && !frontend.failed() && !frontend.animating(),"Membership did not replace menu with immediate text");frontend.draw(0);check(SDL_RenderPresent(renderer.get()));
            release(frontend,frontend.membership()->buttons.get("publicserver_continue")->bounds,1104);require(frontend.membership()->messages.visible(),"Pending registration destination was silent");
            frontend.membership()->messages.update(10000);require(frontend.membership()->messages.text()=="The registration form is not implemented yet.","Registration reported fake success");frontend.membership()->messages.close();
            const auto graphics=root/"graphics";const auto parked=root/"graphics-parked";fs::rename(graphics,parked);
            release(frontend,frontend.membership()->buttons.get("publicserver_cancel")->bounds,1105);
            require(frontend.publicMenu() && !frontend.membership() && !frontend.failed() && frontend.publicMenu()->images()==images && frontend.publicMenu()->buttons.get("publicserver_icon0")!=menuIcon && frontend.publicMenu()->buttons.get("publicserver_icon0")->bounds.x==-350,"Cancel reread menu art or retained old controls/movement");
            frontend.draw(0);check(SDL_RenderPresent(renderer.get()));fs::rename(parked,graphics);
            frontend.update(2105);release(frontend,frontend.publicMenu()->buttons.get("publicserver_icon1")->bounds,2106);require(frontend.membership(),"Menu icon did not reenter membership");
            release(frontend,frontend.membership()->buttons.get("onboarding_return")->bounds,2107);require(frontend.login() && !frontend.membership() && frontend.login()->controls.buttons.get("userid_name")->caption.empty(),"Membership Return retained old state");
            images.reset();require(retainedImages.expired(),"Return to login retained the onboarding image bundle");
        }else if(std::string_view(variant)=="start-request"){
            require(frontend.membership() && !frontend.membership()->messages.visible(),"Constructor followed start redirect recursively");frontend.update(1104);
            require(frontend.membership()->messages.visible() && !frontend.failed(),"Accepted start intent was not consumed after dispatch");
        }else{
            require(frontend.publicMenu() && !frontend.membership() && frontend.failed() && frontend.publicMenu()->buttons.get("publicserver_icon0")==menuIcon && frontend.publicMenu()->messages.visible(),"Rejected membership replaced menu or called default");
            frontend.publicMenu()->messages.close();release(frontend,frontend.publicMenu()->buttons.get("onboarding_return")->bounds,1104);require(frontend.login(),"Rejected membership trapped the player");
        }
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && fs::is_empty(root/"retired"),"Membership changed profile storage");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';
    std::cout<<"Membership presentation, retained keyboard callback, selected policy, cached menu return and failure contracts passed\n";
}
}
int main(int argc,char *argv[]){
    try{if(argc!=5)return 2;const auto path=[](const char *value){const std::string_view s(value);return fs::path(std::u8string(s.begin(),s.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]));return 0;}
    catch(const std::exception &error){std::cerr<<"Membership: "<<error.what()<<'\n';return 1;}
}
