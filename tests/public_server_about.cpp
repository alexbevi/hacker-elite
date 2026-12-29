// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/view_tooltip.h"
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
    const auto key = [&](Frontend &frontend, SDL_Keycode code, std::uint32_t now, SDL_WindowID id = 0) {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = id ? id : SDL_GetWindowID(window.get());
        event.key.key = code;
        frontend.event(event, now);
    };
    const auto release=[&](Frontend &menu,SDL_Rect bounds,std::uint32_t now){
        SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_UP;event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(),bounds.x+bounds.w/2.f,bounds.y+bounds.h/2.f,&event.button.x,&event.button.y));check(SDL_PushEvent(&event));
        bool delivered=false;while(SDL_PollEvent(&event))if(event.type==SDL_EVENT_MOUSE_BUTTON_UP){menu.event(event,now);delivered=true;}
        require(delivered,"Queued release did not reach frontend");
    };
    const auto &defaults=*startup->content;
    startup->locale = "fr";
    for (const auto variant : {"translation", "fallback", "layout", "glyph", "tooltip-glyph"}) {
        const std::string_view name = variant;
        const bool translated = name == "translation";
        const auto content = ContentSet::load(name == "fallback" ? std::vector<fs::path>{base}
                                                                : std::vector<fs::path>{base, root / variant}, &startup->data);
        require(content.sha256() == defaults.sha256(), "About translation changed gameplay identity");
        if (!translated && name != "fallback") {
            bool rejected = false;
            try {
                PublicServerForm page(*renderer, *startup, content, 0);
            } catch (const std::exception &) {
                rejected = true;
            }
            require(rejected, "Invalid About text passed preparation");
            continue;
        }
        PublicServerForm page(*renderer, *startup, content, 0);
        const auto message = page.buttons.get("publicserver_message");
        page.update(1000);
        if (translated) {
            require(page.buttons.get("publicserver_maintitle")->caption == "Page FR", "French catalog ignored");
            require(message->caption == "A\u0301", "About reveal split a grapheme or changed duration");
        }
        page.update(2000);
        require(!message->caption.empty() && !page.takeError(), "About layout or fallback failed");
        if (translated) require(message->caption == "A\u0301V", "Translated reveal failed");
        page.draw();
        check(SDL_RenderPresent(renderer.get()));
    }
    startup->locale = "en";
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
        controls.enableTooltips(startup->data, startup->assets->fonts, "en",
                              selectTooltipLayout(*startup->content, "form", 1024, 768), true);
        auto sibling=controls.add("onboarding_return",{900,10,100,20});sibling->caption="Foreign";
        const auto title=defaults.catalogs().lookup("en","hacker-elite:ui.action.failed.title");
        const auto text=defaults.catalogs().lookup("en","hacker-elite:ui.action.failed.body");
        messages.show(title,text,0);const auto modal=controls.get("msgbox_title");
        {
            PublicServerControls pageControls(startup->data,defaults.catalogs(),startup->assets->fonts,"en",false,{&controls,&messages});
            pageControls.show(title,text,1);
        }
        require(controls.get("msgbox_title")==modal,"Rejected page dialog claimed another owner's box");
        {
            PublicServerForm page(*renderer, *startup, defaults, 0, {&controls, &messages});
            require(page.buttons.get("onboarding_return") == sibling && page.form.registrations().size() == 4,
                    "Embedded About changed shared ownership");
        }
        require(controls.get("onboarding_return") == sibling && controls.get("msgbox_title") == modal &&
                !controls.get("publicserver_ok"), "About teardown removed foreign controls or retained rows");
    }
    for(const auto variant:{"default","missing-base"}){
        std::vector<fs::path> paths{base};
        if(std::string_view(variant)=="missing-base")paths[0]=root/variant;
        auto resources=std::make_unique<Resources>();resources->load(root,ResourceVariant::MacOS);
        auto assets=std::make_unique<LoginAssets>(*resources,std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback,Detail::maxResourceBytes)});
        CatalogLoginData candidate{startup->data, std::make_unique<const ContentSet>(ContentSet::load(paths, &startup->data)),
                                   std::move(assets), "en", false, {}, {}, {}, std::move(resources), ResourceVariant::MacOS};
        candidate.developmentPacks = {base, root / "about"};
        candidate.onboarding.emplace(root / "active");
        candidate.sessions.emplace(root / "active");
        int openings = 0;
        Frontend menu(*window, *renderer, candidate, Test::initialTime(0), &SessionStorage::save, [&] {
            ++openings;
            return SessionRandom::fromLinuxSeed(12345);
        });
        release(menu,menu.login()->controls.buttons.get("newgame")->bounds,Test::initialTime(100));
        require(menu.loading() && !menu.about(),"Handoff replaced screen inside the action callback");
        release(menu,{300,370,40,20},Test::initialTime(100));require(menu.loading() && !menu.about(),"Queued input advanced before the update handoff");
        const auto old=menu.loading()->buttons.get("firsttimeloading_text");Test::finishInitialLoading(menu,Test::initialTime(100));
        if(std::string_view(variant)=="default"){
            require(menu.about() && !menu.loading() && !menu.about()->buttons.get("firsttimeloading_text") && !menu.about()->messages.visible() && !menu.failed(),"Selected handoff did not replace loading after update");
            auto *page = menu.about();
            auto message = page->buttons.get("publicserver_message");
            require(message->caption.empty() && page->animating(), "About did not start at an empty caption");
            key(menu, SDLK_RETURN, 102, SDL_GetWindowID(window.get()) + 1);
            key(menu, SDLK_ESCAPE, 102);
            require(menu.about() == page, "Foreign-window input or Escape navigated");
            menu.update(1101);
            const auto partial = message->caption;
            const auto reload = [&](const char *name) {
                const auto path = root / "about";
                fs::copy_file(path / name, path / "manifest.json", fs::copy_options::overwrite_existing);
                key(menu, SDLK_F5, 1101);
                require(menu.about() == page && openings == 1, "Reload repeated startup or replaced the host");
            };
            reload("invalid.json");
            require(page->messages.visible() && page->buttons.get("publicserver_message") == message &&
                    !page->buttons.get("partial"), "Failed reload discarded the live page");
            page->messages.close();
            reload("replacement.json");
            require(page->buttons.get("onboarding_preview") && !page->buttons.get("publicserver_ok"),
                    "Reload did not select the onboarding replacement");
            reload("original.json");
            require(!partial.empty() && page->buttons.get("publicserver_message")->caption == partial,
                    "Reload reset the caption");
            menu.draw(0);
            check(SDL_RenderPresent(renderer.get()));
            key(menu, SDLK_KP_ENTER, 1102);
            require(menu.publicMenu() && !menu.about(), "Keypad Enter waited for reveal completion");
            release(menu,menu.publicMenu()->buttons.get("onboarding_return")->bounds,1103);require(menu.login() && !menu.publicMenu() && menu.login()->controls.buttons.get("userid_name")->caption.empty(),"About Return did not create fresh login");
        }else{
            require(menu.loading() && !menu.about() && menu.failed() && menu.loading()->buttons.get("firsttimeloading_text")==old && menu.loading()->messages.visible(),"Failed candidate/handoff discarded loading or called default About");
            menu.loading()->messages.close();release(menu,menu.loading()->buttons.get("onboarding_return")->bounds,102);require(menu.login() && !menu.loading(),"Failed destination trapped the player");
        }
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && fs::is_empty(root/"retired"),"About navigation changed profiles");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';
    std::cout<<"About handoff, reload, catalogs and shared lifetime contracts passed\n";
}
}
int main(int argc,char *argv[]){
    try{if(argc!=5)return 2;const auto path=[](const char *v){const std::string_view s(v);return fs::path(std::u8string(s.begin(),s.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]));return 0;}
    catch(const std::exception &error){std::cerr<<"About: "<<error.what()<<'\n';return 1;}
}
