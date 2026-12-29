// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/view_tooltip.h"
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
    auto startup=loadCatalogLogin(static_cast<int>(argv.size()),argv.data(),1);
    const auto original=Detail::readFile(root/"active/Agent.usr",1024);
    const SdlLifetime sdl;check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite membership",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto &defaults=*startup->content;
    const auto page = [&](const ContentSet &content, std::string locale, PublicServerPageHost host = {}) {
        startup->locale = std::move(locale);
        return std::make_unique<PublicServerForm>(*renderer, *startup, content, 100, host, PublicServerForm::membership);
    };
    const auto key = [&](SDL_Keycode code) {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = SDL_GetWindowID(window.get());
        event.key.key = code;
        return event;
    };
    {
        auto member = page(defaults, "en");
        const auto body = defaults.catalogs().lookup("en", "hacker-elite:public-server.membership.body");
        require(member->buttons.get("publicserver_membership")->caption == body.message.text && !member->animating(),
                "Membership did not publish the complete body immediately");
        member->buttons.pointer(PointerAction::Move, 110, 120);
        member->buttons.pointer(PointerAction::Up, 110, 120);
        require(!member->buttons.highlighted() && !member->takeRequest(true, 101), "Body handled pointer input");

        const auto cancel = member->buttons.get("publicserver_cancel");
        const auto next = member->buttons.get("publicserver_continue");
        member->buttons.pointer(PointerAction::Down, 170, 390);
        Button *invoked = nullptr;
        next->on(PointerAction::Up, [&](Button &button) { invoked = &button; });
        member->event(key(SDLK_RETURN));
        require(!member->takeRequest(true, 102) && invoked == next.get() &&
                member->buttons.state(cancel) == ButtonState::Pressed,
                "Return bypassed the bound callback or synthesized a pointer press");
        member->draw();
        check(SDL_RenderPresent(renderer.get()));
    }
    {
        const auto content = ContentSet::load({base, root / "membership-translation"}, &startup->data);
        require(content.sha256() == defaults.sha256(), "Membership translation changed gameplay identity");
        auto member = page(content, "fr");
        require(member->buttons.get("publicserver_maintitle")->caption == "Serveur" &&
                member->buttons.get("publicserver_membership")->caption == "A\u0301V" && !member->animating(),
                "Translated membership text was not selected immediately");
        require(member->buttons.get("publicserver_cancel")->caption == "Annuler" &&
                member->buttons.get("publicserver_continue")->tooltip == "Inscription",
                "Membership translation bypassed action catalogs");
        member->event(key(SDLK_KP_ENTER));
        const auto request = member->takeRequest(true, 101);
        require(request && std::get<PublicServerForm::Route>(*request).operation == PublicServerForm::registration,
                "Translation changed Continue routing");
        member->draw();
        check(SDL_RenderPresent(renderer.get()));
    }
    for(const auto variant:{"membership-retired-feature","membership-retired-target"}){
        bool rejected=false;
        try{ContentSet::load({base,root/variant},&startup->data);}catch(const std::exception &error){
            rejected=std::string_view(error.what()).find(std::string_view(variant)=="membership-retired-feature"?"public-server-membership-v1":"onboarding.public-server-membership")!=std::string_view::npos;
        }
        require(rejected,"Retired membership API was accepted");
    }
    {
        auto member = page(defaults, "fr");
        require(!member->buttons.get("publicserver_membership")->caption.empty(), "Fallback membership failed");
        member->draw();
        check(SDL_RenderPresent(renderer.get()));
    }
    {
        ButtonManager controls;
        MessageBox messages(startup->data,controls,startup->assets->fonts,defaults.catalogs(),"en",1024,768);
        controls.enableTooltips(startup->data, startup->assets->fonts, "en",
                              selectTooltipLayout(*startup->content, "form", 1024, 768), true);
        auto sibling=controls.add("onboarding_return",{900,10,100,20});sibling->caption="Foreign";
        messages.show(defaults.catalogs().lookup("en","hacker-elite:ui.action.failed.title"),
                      defaults.catalogs().lookup("en","hacker-elite:ui.action.failed.body"),0);
        const auto modal=controls.get("msgbox_title");
        {
            auto member = page(defaults, "en", {&controls, &messages});
            require(member->form.registrations().size() == 5 && controls.get("onboarding_return") == sibling,
                    "Embedded membership changed shared registration ownership");
            member->buttons.activate("publicserver_continue");
        }
        require(controls.get("onboarding_return") == sibling && controls.get("msgbox_title") == modal &&
                !controls.get("publicserver_continue"), "Membership teardown changed foreign state or retained controls");
        for (const auto variant : {"membership-layout", "membership-glyph", "membership-tooltip-glyph"}) {
            const auto broken = ContentSet::load({base, root / variant}, &startup->data);
            bool rejected = false;
            try {
                page(broken, "fr", {&controls, &messages});
            } catch (const std::exception &) {
                rejected = true;
            }
            require(rejected && controls.get("onboarding_return") == sibling && controls.get("msgbox_title") == modal &&
                    !controls.get("publicserver_membership") && !controls.get("publicserver_continue"),
                    "Failed embedded preparation published controls or changed foreign state");
        }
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
        auto assets=std::make_unique<LoginAssets>(*resources,std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback,Detail::maxResourceBytes)});
        CatalogLoginData candidate{startup->data,std::make_unique<const ContentSet>(ContentSet::load(paths,&startup->data)),std::move(assets),std::string_view(variant)=="membership-glyph"?"fr":"en",false,{},{},{},std::move(resources),ResourceVariant::MacOS};
        candidate.developmentPacks = {base, root / "membership"};
        Frontend frontend(*window,*renderer,candidate,Test::initialTime(0));release(frontend,frontend.login()->controls.buttons.get("newgame")->bounds,Test::initialTime(100));Test::finishInitialLoading(frontend,Test::initialTime(100));
        release(frontend,frontend.about()->buttons.get("publicserver_ok")->bounds,102);frontend.update(1102);
        const auto menuIcon=frontend.publicMenu()->buttons.get("publicserver_icon0");
        release(frontend,frontend.publicMenu()->buttons.get("publicserver_option1")->bounds,1103);
        if(std::string_view(variant)=="default"){
            require(frontend.membership() && !frontend.publicMenu() && !frontend.failed() && !frontend.animating(),"Membership did not replace menu with immediate text");frontend.draw(0);check(SDL_RenderPresent(renderer.get()));
            const auto reload = [&](const char *manifest, std::uint32_t now) {
                const auto pack = root / "membership";
                fs::copy_file(pack / manifest, pack / "manifest.json", fs::copy_options::overwrite_existing);
                frontend.event(key(SDLK_F5), now);
                require(frontend.membership(), "Reload replaced the active membership page");
            };
            auto &buttons = frontend.membership()->buttons;
            const auto next = buttons.get("publicserver_continue");
            reload("invalid.json", 1104);
            require(frontend.membership()->messages.visible() && buttons.get("publicserver_continue") == next &&
                    !buttons.get("partial"), "Reload failure left a partial page");
            frontend.membership()->messages.close();
            reload("replacement.json", 1104);
            require(buttons.get("preview_cancel") && !buttons.get("publicserver_continue"), "Missing replacement");
            frontend.event(key(SDLK_RETURN), 1105);
            require(frontend.publicMenu() && !frontend.registration(), "Replacement did not redirect Enter to Cancel");
            frontend.update(2105);
            release(frontend, frontend.publicMenu()->buttons.get("publicserver_option1")->bounds, 2106);
            require(frontend.membership() && frontend.membership()->buttons.get("preview_cancel"),
                    "Returning to membership lost the accepted selection");
            reload("original.json", 2107);
            const auto graphics=root/"graphics";const auto parked=root/"graphics-parked";fs::rename(graphics,parked);
            release(frontend,frontend.membership()->buttons.get("publicserver_cancel")->bounds,2107);
            require(frontend.publicMenu() && !frontend.membership() && !frontend.failed() && frontend.publicMenu()->buttons.get("publicserver_icon0")!=menuIcon && frontend.publicMenu()->buttons.get("publicserver_icon0")->bounds.x==-350,"Cancel reread menu art or retained old controls/movement");
            frontend.draw(0);check(SDL_RenderPresent(renderer.get()));fs::rename(parked,graphics);
            frontend.update(3107);release(frontend,frontend.publicMenu()->buttons.get("publicserver_icon1")->bounds,3108);require(frontend.membership(),"Menu icon did not reenter membership");
            release(frontend,frontend.membership()->buttons.get("onboarding_return")->bounds,3109);require(frontend.login() && !frontend.membership() && frontend.login()->controls.buttons.get("userid_name")->caption.empty(),"Membership Return retained old state");
        }else if(std::string_view(variant)=="registration"){
            require(frontend.membership() && !frontend.registration(),"Membership redirected during construction");
            release(frontend,frontend.membership()->buttons.get("publicserver_continue")->bounds,1104);
            require(frontend.registration() && !frontend.membership() && !frontend.failed(),"Continue failed registration handoff after dispatch");
        }else{
            require(frontend.publicMenu() && !frontend.membership() && frontend.failed() && frontend.publicMenu()->buttons.get("publicserver_icon0")==menuIcon && frontend.publicMenu()->messages.visible(),"Rejected membership replaced menu");
            frontend.publicMenu()->messages.close();release(frontend,frontend.publicMenu()->buttons.get("onboarding_return")->bounds,1104);require(frontend.login(),"Rejected membership trapped the player");
        }
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && fs::is_empty(root/"retired"),"Membership changed profile storage");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';
    std::cout<<"Membership keyboard, catalogs, shared lifetime, reload and handoff passed\n";
}
}
int main(int argc,char *argv[]){
    try{if(argc!=5)return 2;const auto path=[](const char *value){const std::string_view s(value);return fs::path(std::u8string(s.begin(),s.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]));return 0;}
    catch(const std::exception &error){std::cerr<<"Membership: "<<error.what()<<'\n';return 1;}
}
