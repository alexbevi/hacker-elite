// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "initial_loading_fixture.h"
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
    const auto page=[&](const ContentSet &content,std::string locale){
        return std::make_unique<PublicServerMembership>(startup->data,content.catalogs(),std::move(locale),startup->assets->fonts,false,100);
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
    {
        const auto content=ContentSet::load({base,root/"membership-translation"},&startup->data);
        require(content.sha256()==defaults.sha256(),"Membership translation changed gameplay identity");
        auto member=page(content,"fr");PublicServerMembershipView view(*renderer,startup->assets->fonts,startup->assets->theme);
        if(const auto error=member->takeError())throw std::runtime_error("French membership preparation: "+*error);
        require(member->buttons.get("publicserver_maintitle")->caption=="Serveur" && member->text()=="A\u0301V" && !member->animating(),"Translated text was not selected immediately");
        require(member->buttons.get("publicserver_cancel")->caption=="Annuler"
            && member->buttons.get("publicserver_continue")->tooltip=="Inscription","Membership translation bypassed action catalogs");
        key(*member,SDLK_RETURN);require(member->takeRequest()==MembershipDestination::Registration,"Translation changed C++ Continue routing");
        member->buttons.activate("publicserver_cancel");require(member->takeRequest()==MembershipDestination::Menu,"Translation changed C++ Cancel routing");
        view.draw(*member);check(SDL_RenderPresent(renderer.get()));
    }
    for(const auto variant:{"membership-layout","membership-glyph","membership-tooltip-glyph","missing-membership-base"}){
        const auto content=ContentSet::load(std::string_view(variant)=="missing-membership-base"
            ? std::vector<fs::path>{root/variant} : std::vector<fs::path>{base,root/variant},&startup->data);
        auto member=page(content,"fr");
        require(member->takeError() && member->text().empty() && !member->buttons.get("publicserver_continue") && member->messages.visible(),"Invalid membership text published controls or lost feedback");
        key(*member,SDLK_RETURN);require(!member->takeRequest(),"Text failure still requested registration");
        member->buttons.activate("onboarding_return");require(member->takeReturnRequest(),"Text failure disabled standalone Return");
        PublicServerMembershipView view(*renderer,startup->assets->fonts,startup->assets->theme);view.draw(*member);check(SDL_RenderPresent(renderer.get()));
    }
    for(const auto variant:{"membership-retired-feature","membership-retired-target"}){
        bool rejected=false;
        try{ContentSet::load({base,root/variant},&startup->data);}catch(const std::exception &error){
            rejected=std::string_view(error.what()).find(std::string_view(variant)=="membership-retired-feature"?"public-server-membership-v1":"onboarding.public-server-membership")!=std::string_view::npos;
        }
        require(rejected,"Retired membership API was accepted");
    }
    {
        auto member=page(defaults,"en-xa");
        PublicServerMembershipView view(*renderer,startup->assets->fonts,startup->assets->theme);require(member->text().starts_with("⟦") && !member->takeError(),"Pseudo membership failed layout");view.draw(*member);check(SDL_RenderPresent(renderer.get()));
        key(*member,SDLK_RETURN);member->cancel();member->update(10000);require(!member->takeRequest() && !member->animating(),"Owner cancellation delivered a pending request");
    }
    {
        ButtonManager controls;
        MessageBox messages(startup->data,controls,startup->assets->fonts,defaults.catalogs(),"en",1024,768);
        controls.enableTooltips(startup->data,startup->assets->fonts,"en",768,true);
        auto sibling=controls.add("onboarding_return",{900,10,100,20});sibling->caption="Foreign";
        messages.show(defaults.catalogs().lookup("en","org.hackerelite.base:ui.action.failed.title"),
                      defaults.catalogs().lookup("en","org.hackerelite.base:ui.action.failed.body"),0);
        const auto modal=controls.get("msgbox_title");
        {
            PublicServerMembership member(startup->data,defaults.catalogs(),"en",startup->assets->fonts,false,100,controls,messages);
            require(member.registrations().size()==5 && member.buttons.get("onboarding_return")==sibling,"Embedded membership changed shared registration ownership");
            member.buttons.activate("publicserver_continue");require(member.takeRequest()==MembershipDestination::Registration,"Embedded membership lost C++ navigation");
        }
        require(controls.get("onboarding_return")==sibling && controls.get("msgbox_title")==modal && !controls.get("publicserver_continue"),"Membership teardown changed foreign state or retained controls");
        const auto broken=ContentSet::load({base,root/"membership-glyph"},&startup->data);
        bool rejected=false;
        try{PublicServerMembership member(startup->data,broken.catalogs(),"fr",startup->assets->fonts,false,100,controls,messages);}
        catch(const std::exception &){rejected=true;}
        require(rejected && controls.get("onboarding_return")==sibling && controls.get("msgbox_title")==modal && !controls.get("publicserver_membership"),"Failed embedded preparation published or changed foreign state");
        messages.close();
    }
    const auto release=[&](Frontend &frontend,SDL_Rect bounds,std::uint32_t now){
        SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_UP;event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(),bounds.x+bounds.w/2.f,bounds.y+bounds.h/2.f,&event.button.x,&event.button.y));check(SDL_PushEvent(&event));
        while(SDL_PollEvent(&event))if(event.type==SDL_EVENT_MOUSE_BUTTON_UP)frontend.event(event,now);
    };
    for(const auto variant:{"default","registration","missing-membership-base","membership-glyph"}){
        std::vector<fs::path> paths{base};
        if(std::string_view(variant)=="missing-membership-base")paths[0]=root/variant;
        else if(std::string_view(variant)=="membership-glyph")paths.push_back(root/variant);
        auto resources=std::make_unique<Resources>();resources->load(root,ResourceVariant::MacOS);
        auto assets=std::make_unique<LoginAssets>(*resources,std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback,Detail::maxResourceBytes)});assets->loadPointerImages(*resources);
        CatalogLoginData candidate{startup->data,std::make_unique<const ContentSet>(ContentSet::load(paths,&startup->data)),std::move(assets),std::string_view(variant)=="membership-glyph"?"fr":"en",false,{},{},{},{},std::move(resources),ResourceVariant::MacOS};
        Frontend frontend(*window,*renderer,candidate,Test::initialTime(0));release(frontend,frontend.login()->controls.buttons.get("newgame")->bounds,Test::initialTime(100));Test::finishInitialLoading(frontend,Test::initialTime(100));
        release(frontend,frontend.about()->buttons.get("publicserver_ok")->bounds,102);frontend.update(1102);
        const auto menuIcon=frontend.publicMenu()->buttons.get("publicserver_icon0");auto images=frontend.publicMenu()->images();const std::weak_ptr<const PublicServerMenuImages> retainedImages=images;
        release(frontend,frontend.publicMenu()->buttons.get("publicserver_option1")->bounds,1103);
        if(std::string_view(variant)=="default"){
            require(frontend.membership() && !frontend.publicMenu() && !frontend.failed() && !frontend.animating(),"Membership did not replace menu with immediate text");frontend.draw(0);check(SDL_RenderPresent(renderer.get()));
            const auto graphics=root/"graphics";const auto parked=root/"graphics-parked";fs::rename(graphics,parked);
            release(frontend,frontend.membership()->buttons.get("publicserver_cancel")->bounds,1105);
            require(frontend.publicMenu() && !frontend.membership() && !frontend.failed() && frontend.publicMenu()->images()==images && frontend.publicMenu()->buttons.get("publicserver_icon0")!=menuIcon && frontend.publicMenu()->buttons.get("publicserver_icon0")->bounds.x==-350,"Cancel reread menu art or retained old controls/movement");
            frontend.draw(0);check(SDL_RenderPresent(renderer.get()));fs::rename(parked,graphics);
            frontend.update(2105);release(frontend,frontend.publicMenu()->buttons.get("publicserver_icon1")->bounds,2106);require(frontend.membership(),"Menu icon did not reenter membership");
            release(frontend,frontend.membership()->buttons.get("onboarding_return")->bounds,2107);require(frontend.login() && !frontend.membership() && frontend.login()->controls.buttons.get("userid_name")->caption.empty(),"Membership Return retained old state");
            images.reset();require(retainedImages.expired(),"Return to login retained the onboarding image bundle");
        }else if(std::string_view(variant)=="registration"){
            require(frontend.membership() && !frontend.registration(),"Membership redirected during construction");
            release(frontend,frontend.membership()->buttons.get("publicserver_continue")->bounds,1104);
            require(frontend.registration() && !frontend.membership() && !frontend.failed(),"C++ Continue failed registration handoff after dispatch");
        }else{
            require(frontend.publicMenu() && !frontend.membership() && frontend.failed() && frontend.publicMenu()->buttons.get("publicserver_icon0")==menuIcon && frontend.publicMenu()->messages.visible(),"Rejected membership replaced menu");
            frontend.publicMenu()->messages.close();release(frontend,frontend.publicMenu()->buttons.get("onboarding_return")->bounds,1104);require(frontend.login(),"Rejected membership trapped the player");
        }
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && fs::is_empty(root/"retired"),"Membership changed profile storage");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';
    std::cout<<"C++ membership presentation, retained keyboard callback, catalogs, shared lifetime and handoff contracts passed\n";
}
}
int main(int argc,char *argv[]){
    try{if(argc!=5)return 2;const auto path=[](const char *value){const std::string_view s(value);return fs::path(std::u8string(s.begin(),s.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]));return 0;}
    catch(const std::exception &error){std::cerr<<"Membership: "<<error.what()<<'\n';return 1;}
}
