// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/view_tooltip.h"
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
    const auto page = [&](const ContentSet &content, std::string locale, std::uint32_t now,
                          PublicServerPageHost host = {}) {
        startup->locale = std::move(locale);
        return std::make_unique<PublicServerForm>(*renderer, *startup, content, now, host, PublicServerForm::menu);
    };
    {
        auto menu = page(defaults, "en", 0xffffff00U);
        menu->update(244);
        require(menu->buttons.get("publicserver_icon0")->bounds.x == 100 && menu->animating(),
                "Menu movement failed uint32 wrap");
        menu->update(744);
        require(!menu->animating(), "Wrapped menu movement did not finish");

        const auto checkIcon = [&](int red, int green, int blue) {
            menu->draw();
            const SDL_Rect region{101, 131, 1, 1};
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixel(
                SDL_RenderReadPixels(renderer.get(), &region), SDL_DestroySurface);
            check(bool(pixel));
            std::uint8_t r, g, b, a;
            check(SDL_ReadSurfacePixel(pixel.get(), 0, 0, &r, &g, &b, &a));
            require(r == red && g == green && b == blue, "Menu icon selected wrong bitmap or blended its RGB");
        };
        checkIcon(40, 60, 80);
        menu->buttons.pointer(PointerAction::Move, 105, 135);
        checkIcon(80, 120, 160);
        menu->buttons.pointer(PointerAction::Down, 105, 135);
        checkIcon(160, 60, 40);
        menu->buttons.pointer(PointerAction::Up, 105, 135);
        checkIcon(80, 120, 160);
    }
    {
        auto menu = page(defaults, "fr", 100);
        menu->update(101, false);
        require(!menu->animating() && menu->buttons.get("publicserver_icon0")->bounds.x == 100 &&
                menu->buttons.get("publicserver_option1")->bounds.x == 140, "Disabled movement left rows offscreen");
        menu->update(102);
        require(!menu->animating(), "Enabling animations restarted a finished slide");
        menu->draw();
        check(SDL_RenderPresent(renderer.get()));
    }
    {
        const auto content = ContentSet::load({base, root / "menu-translation"}, &startup->data);
        require(content.sha256() == defaults.sha256(), "Menu translation changed gameplay identity");
        auto menu = page(content, "fr", 0);
        require(menu->buttons.get("publicserver_maintitle")->caption == "Serveur" &&
                menu->buttons.get("publicserver_option0")->caption == "Retour" &&
                menu->buttons.get("publicserver_icon0")->tooltip == "Informations", "French catalogs were bypassed");
        menu->update(500);
        require(menu->buttons.get("publicserver_icon0")->bounds.x == 100 && menu->animating(),
                "Translation changed first arrival timing");
        menu->update(1000);
        require(!menu->animating(), "Translation changed second arrival timing");
        menu->draw();
        check(SDL_RenderPresent(renderer.get()));
    }
    for(const auto variant:{"menu-retired-feature","menu-retired-target"}){
        bool rejected=false;
        try{ContentSet::load({base,root/variant},&startup->data);}catch(const std::exception &error){
            rejected=std::string_view(error.what()).find(std::string_view(variant)=="menu-retired-feature"?"public-server-menu-v1":"onboarding.public-server-menu")!=std::string_view::npos;
        }
        require(rejected,"Retired menu API was accepted");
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
            auto menu = page(defaults, "en", 0, {&controls, &messages});
            require(controls.get("onboarding_return") == sibling && menu->form.registrations().size() == 6,
                    "Embedded menu changed control ownership");
        }
        require(controls.get("onboarding_return") == sibling && controls.get("msgbox_title") == modal &&
                !controls.get("publicserver_icon0"), "Menu teardown removed foreign state or retained rows");
        for (const auto variant : {"menu-layout", "menu-glyph", "menu-tooltip-glyph"}) {
            const auto broken = ContentSet::load({base, root / variant}, &startup->data);
            bool rejected = false;
            try {
                page(broken, "fr", 0, {&controls, &messages});
            } catch (const std::exception &) {
                rejected = true;
            }
            require(rejected && controls.get("onboarding_return") == sibling && controls.get("msgbox_title") == modal &&
                    !controls.get("publicserver_option0"), "Rejected menu changed shared state");
        }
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
        auto assets=std::make_unique<LoginAssets>(*resources,std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback,Detail::maxResourceBytes)});
        CatalogLoginData candidate{startup->data,std::make_unique<const ContentSet>(ContentSet::load(paths,&startup->data)),std::move(assets),std::string_view(variant)=="menu-glyph"?"fr":"en",false,{},{},{},std::move(resources),ResourceVariant::MacOS};
        candidate.developmentPacks = {base, root / "server-menu"};
        Frontend frontend(*window,*renderer,candidate,Test::initialTime(0));release(frontend,frontend.login()->controls.buttons.get("newgame")->bounds,Test::initialTime(100));Test::finishInitialLoading(frontend,Test::initialTime(100));
        auto old=frontend.about()->buttons.get("publicserver_message");release(frontend,frontend.about()->buttons.get("publicserver_ok")->bounds,102);
        if(std::string_view(variant)=="default"){
            require(frontend.publicMenu() && !frontend.about() && !frontend.failed(),"Menu candidate did not replace About");
            frontend.update(352);
            auto *menu = frontend.publicMenu();
            const auto icon = menu->buttons.get("publicserver_icon0");
            const auto reload = [&](const char *manifest) {
                const auto pack = root / "server-menu";
                fs::copy_file(pack / manifest, pack / "manifest.json", fs::copy_options::overwrite_existing);
                SDL_Event event{};
                event.type = SDL_EVENT_KEY_DOWN;
                event.key.windowID = SDL_GetWindowID(window.get());
                event.key.key = SDLK_F5;
                frontend.event(event, 352);
                require(frontend.publicMenu() == menu, "Reload left the public menu");
            };
            reload("invalid.json");
            require(menu->messages.visible() && menu->buttons.get("publicserver_icon0") == icon &&
                    !menu->buttons.get("partial"), "Failed menu reload lost the moving row");
            menu->messages.close();
            reload("replacement.json");
            require(menu->buttons.get("preview_exit") && !menu->buttons.get("publicserver_icon0"),
                    "Onboarding did not select the replacement menu");
            reload("original.json");
            require(menu->buttons.get("publicserver_icon0")->bounds.x == icon->bounds.x,
                    "Menu reload restarted movement");
            frontend.update(1102);release(frontend,frontend.publicMenu()->buttons.get("publicserver_option0")->bounds,1103);
            require(frontend.about() && !frontend.publicMenu() && frontend.about()->buttons.get("publicserver_message")->caption.empty(),"Menu About navigation retained old caption/movement");
            SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.windowID=SDL_GetWindowID(window.get());event.key.key=SDLK_RETURN;frontend.event(event,1104);
            require(frontend.publicMenu() && frontend.publicMenu()->buttons.get("publicserver_icon0")->bounds.x==-350,"Menu reentry did not restart movement");
            release(frontend, frontend.publicMenu()->buttons.get("onboarding_return")->bounds, 1105);
            require(frontend.login() && !frontend.publicMenu(), "Return during movement did not restore login");

            const auto normal = root / "graphics/menuscreenoption.tif";
            fs::rename(normal, root / "parked.tif");
            release(frontend, frontend.login()->controls.buttons.get("newgame")->bounds, 1200);
            Test::finishInitialLoading(frontend, 1200);
            require(frontend.about(), "New onboarding visit did not reach About");
            release(frontend, frontend.about()->buttons.get("publicserver_ok")->bounds, 8200);
            fs::rename(root / "parked.tif", normal);
            require(frontend.about() && frontend.about()->messages.visible() && !frontend.publicMenu(),
                    "A new onboarding visit reused the previous menu art");
        }else{
            require(frontend.about() && !frontend.publicMenu() && frontend.failed() && frontend.about()->buttons.get("publicserver_message")==old && frontend.about()->messages.visible(),"Rejected menu candidate replaced About");
            frontend.about()->messages.close();release(frontend,frontend.about()->buttons.get("onboarding_return")->bounds,103);require(frontend.login(),"Failed candidate trapped the player");
        }
    }
    for(const auto name:{"menuscreenoption.tif","menuscreenoption_h.tif","menuscreenoption_c.tif"}){
        const auto path=root/"graphics"/name;const auto bytes=Detail::readFile(path,Detail::maxResourceBytes);
        for(bool corrupt:{false,true}){
            fs::remove(path);if(corrupt){std::ofstream out(path);out<<"broken";}
            bool rejected = false;
            try {
                page(defaults, "en", 0);
            } catch (const std::exception &) {
                rejected = true;
            }
            require(rejected, "Missing or corrupt menu art passed preparation");
            std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
        }
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && fs::is_empty(root/"retired"),"Menu navigation changed profiles");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';
    std::cout<<"Public server menu rendering, catalogs, reload and handoff passed\n";
}
}
int main(int argc,char *argv[]){
    try{if(argc!=5)return 2;const auto path=[](const char *value){const std::string_view s(value);return fs::path(std::u8string(s.begin(),s.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]));return 0;}
    catch(const std::exception &error){std::cerr<<"Menu: "<<error.what()<<'\n';return 1;}
}
