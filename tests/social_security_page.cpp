// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/access_codes.h"
#include "game/company_world.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <array>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool ok,std::string_view why) { if (!ok) throw std::runtime_error(std::string(why)); }
void check(bool ok) { if (!ok) throw std::runtime_error(SDL_GetError()); }
std::string utf8(const fs::path &p) { const auto s=p.u8string(); return {s.begin(),s.end()}; }
constexpr std::array fields{"ss_num","ss_dob","ss_marital","ss_personal"};
const SocialSecurityFields edited{"zz custom","not a date","Lua marital é","Deceased"};
struct Tour {
    SDL_Renderer &renderer;
    SDL_Window &window;
    Desktop &desktop;
    GameSession &session;
    std::uint32_t now=1000;
    std::shared_ptr<Button> button(std::string_view id) {
        const auto b=desktop.buttons().get(id);
        if (!b) throw std::runtime_error("Missing "+std::string(id)+": "+desktop.takeError().value_or("no controller error"));
        return b;
    }
    void click(std::string_view id) {
        const auto b=button(id); float x,y;
        check(SDL_RenderCoordinatesToWindow(&renderer,float(b->bounds.x+1),float(b->bounds.y+1),&x,&y));
        SDL_Event e{};e.type=SDL_EVENT_MOUSE_MOTION;e.motion.windowID=SDL_GetWindowID(&window);e.motion.x=x;e.motion.y=y;
        desktop.event(e,++now);
        e={};e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;e.button.windowID=SDL_GetWindowID(&window);e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;
        desktop.event(e,++now);e.type=SDL_EVENT_MOUSE_BUTTON_UP;desktop.event(e,++now);
    }
    void moveBlank() {
        SDL_Event e{};e.type=SDL_EVENT_MOUSE_MOTION;e.motion.windowID=SDL_GetWindowID(&window);e.motion.x=700;e.motion.y=600;
        desktop.event(e,++now);
    }
    void key(SDL_Keycode key) {
        SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.windowID=SDL_GetWindowID(&window);e.key.key=key;desktop.event(e,++now);
    }
    void text(const std::string &value) {
        SDL_Event e{};e.type=SDL_EVENT_TEXT_INPUT;e.text.windowID=SDL_GetWindowID(&window);e.text.text=value.c_str();desktop.event(e,++now);
    }
    void advance(std::uint32_t delta) { session.updateClock(now+=delta);desktop.update(now);desktop.draw();check(SDL_RenderPresent(&renderer)); }
    void query(std::string name) { click("name 0 0");key(SDLK_ESCAPE);text(name);key(SDLK_RETURN); }
    void settleRecord() { for (int i=0;i<8;++i) advance(101); }
    void proxy(GameSession &game) {
        click("hud_software");advance(660);click("hud_swmenu 3");advance(660);
        std::string id;
        for(const auto &row:desktop.buttons().drawing())if(row.button->id().starts_with("hud_software ") && row.button->caption.starts_with("Proxy_Disable")) id=row.button->id();
        require(!id.empty(),"Missing Proxy launcher");click(id);
        const auto task=game.tasks()->first("Proxy_Disable");require(bool(task),"Proxy launcher did not create a task");
        const auto suffix=" "+std::to_string(task.instance);click("proxydisable_title"+suffix);
        for(unsigned i=0;i<400 && (!game.securityDisable(task) || game.securityDisable(task)->phase!=SecurityDisablePhase::Success);++i) advance(110);
        require(game.securityDisable(task) && game.securityDisable(task)->phase==SecurityDisablePhase::Success,"Real Proxy work did not complete");
        for(unsigned i=0;i<20 && button("proxydisable_progress"+suffix)->caption!="Success";++i)advance(110);
        require(button("proxydisable_progress"+suffix)->caption=="Success","Proxy terminal caption did not reveal");
        click("proxydisable_close"+suffix);advance(220);require(!game.securityDisable(task),"Proxy Close retained task");
    }
    void photograph(const fs::path &path) {
        desktop.draw();
        const auto image=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>(SDL_RenderReadPixels(&renderer,nullptr),SDL_DestroySurface);
        check(bool(image));
        for(const auto y:{145,185,225,265,305}) {
            std::uint8_t r,g,b,a;check(SDL_ReadSurfacePixel(image.get(),379,y,&r,&g,&b,&a));
            require(r||g||b,"Passive social value lost its border");
            unsigned bright=0;
            for(int py=y+2;py<y+13;++py)for(int x=182;x<375;++x) {
                check(SDL_ReadSurfacePixel(image.get(),x,py,&r,&g,&b,&a));if(std::max({r,g,b})>100)++bright;
            }
            require(bright>=5,"Social field produced no visible text pixels at y="+std::to_string(y));
        }
        check(SDL_SaveBMP(image.get(),utf8(path).c_str()));
    }
};
void verify(const SessionState &state) {
    const auto &bank=state.findComputer(*state.socialSecurity->host)->records;
    const auto *record=bank.first("Name","Zoë Exámple");
    require(record && record->id==5 && record->fields==RecordFields{{"Name","Zoë Exámple"},
        {"Social Security",edited.number},{"D.O.B",edited.dateOfBirth},{"Marital Status",edited.maritalStatus},
        {"Personal Status",edited.personalStatus},{"Extra","Preserve"}} && bank.nextId()==8 && bank.entries().size()==7,
        "Visible edit changed identities, unrelated fields or bank counters");
}
void timing(SDL_Renderer &renderer,const CatalogLoginData &shared,GameSession &session) {
    ButtonManager buttons;
    MessageBox messages(shared.data,buttons,shared.assets->fonts,shared.content->catalogs(),"en",1024,768);
    std::uint32_t tick=0;
    auto page=std::make_unique<PersonRecordPage>(renderer,shared,buttons,messages,session,PersonRecordKind::SocialSecurity,0,tick);page->start();
    auto field=buttons.get("name 0 0");
    // Programmatic search captions still pass the same controller preparation.
    field->caption="ZOë EXáMPLE";buttons.activate("OK 17 -1");
    require(!buttons.contains(field) && buttons.get("ss_name")->caption=="logging on...", "Search presented an eager result");
    page->update(100);require(buttons.get("ss_name")->caption=="logging on...", "Search ran at the strict boundary");
    page->update(101);require(buttons.get("ss_name")->caption=="logging on..." && tick==101,"Unknown registered person replaced loading fields");
    {
        ButtonManager::Replacement hidden(buttons,page->registrations());
        page->update(202);require(tick==101,"Hidden record scan advanced");
    }
    page->update(201);require(tick==101,"Scan ran at equality");
    page->update(202);require(buttons.get("ss_name")->caption=="Ada Example" && tick==202,"First known candidate differs");
    page->update(303);require(buttons.get("ss_name")->caption=="Ada Example" && tick==303,"Unknown person changed retained captions");
    page->update(404);require(buttons.get("ss_name")->caption=="Zoë Exámple" && !page->takeError(),"ASCII-only exact scan did not find target");
    page->update(1000);require(tick==404,"Completed search continued polling records");
    const auto before=encodeSessionRecord(*session.state(),*shared.content);
    const auto originalBank=session.state()->findComputer(*session.state()->socialSecurity->host)->records;
    auto changed=session.state()->companyWorld->computers;
    auto &bank=std::ranges::find(changed,*session.state()->socialSecurity->host,&SessionComputer::address)->records;
    bank.setField(5,"Personal Status","Newer content");
    session.state()->companyWorld->computers=std::move(changed);
    buttons.activate("ss_commit");
    require(page->takeError().has_value() && session.state()->findComputer(*session.state()->socialSecurity->host)->records.find(5)->fields.at("Personal Status")=="Newer content",
            "Stale form overwrote a newer record");
    // Restore only the data changed by this isolated controller probe.
    std::ranges::find(session.state()->companyWorld->computers,*session.state()->socialSecurity->host,&SessionComputer::address)->records=originalBank;
    require(encodeSessionRecord(*session.state(),*shared.content)==before, "Timing probe changed saved gameplay");
    buttons.highlight(buttons.get(fields[0]));page->draw();
    require(SDL_TextInputActive(SDL_GetRenderWindow(&renderer)), "Social-security fields did not acquire text input");
    auto disconnected=session.prepareConnection({"127.0.0.1"},false,*shared.content);session.commitConnection(disconnected);
    const auto retired=encodeSessionRecord(*session.state(),*shared.content);
    buttons.activate("ss_commit");page->update(2000);
    require(encodeSessionRecord(*session.state(),*shared.content)==retired, "Retired social controls changed a disconnected world");
    page.reset();
    require(!buttons.get(fields[0]) && !SDL_TextInputActive(SDL_GetRenderWindow(&renderer)), "Social-security destruction retained controls or input ownership");
}
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,bool restart,const fs::path &retail={}) {
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit {~Quit(){SDL_Quit();}} quit;
    const auto window=std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)>(SDL_CreateWindow("Social-security records",1024,768,0),SDL_DestroyWindow);
    check(bool(window));const auto renderer=std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)>(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
    check(bool(renderer));check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const std::vector<std::string> scenarios=restart ? std::vector<std::string>{"default","custom"} :
        std::vector<std::string>{"default","custom","readonly","native-readonly","proxy","bad-entry","bad-record","bad-result","permission-error","missing-photo","stale","missing","absent-role"};
    for (const auto &name : scenarios) {
        std::cout<<"Checking social UI "<<name<<(restart ? " restart" : "")<<std::endl;
        const bool custom=name=="custom", readOnly=name=="readonly" || name=="native-readonly";
        const auto home=root/(name+"-profiles");if (!restart) fs::create_directory(home);
        const auto world=custom ? "world-custom" : name=="default" || name=="proxy" ? "world-proxy" : name=="missing-photo" ? "world-photo" : "world";
        std::vector<std::string> args{"test","--login",retail.empty()?"macos":"windows-linux",utf8(retail.empty()?root:retail),utf8(data),utf8(base),"--profiles",utf8(home),"--fallback",utf8(font),"--pack",utf8(root/world)};
        if (custom || name=="readonly" || name=="bad-entry" || name=="bad-record" || name=="bad-result" || name=="permission-error")
            args.insert(args.end(),{"--pack",utf8(root/name)});
        std::vector<char*> argv;for (auto &a:args) argv.push_back(a.data());
        auto shared=loadCatalogLogin(int(argv.size()),argv.data(),1);
        OnboardingProfile profile;
        if (restart) require(shared->onboarding->load("Agent",profile).succeeded(), "Cannot restore social UI profile");
        else {
            profile={{"Agent","social-ui-private-key"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(*shared->content)};
            require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),"Cannot create social UI profile");
            profile.stage=OnboardingProfile::Stage::GatewayConnected;
        }
        CompanyWorldSource source{[] {return Image{594,315,std::vector<std::uint8_t>(594*315*4,255)};},
            [](std::string_view)->std::vector<std::uint8_t>{throw std::runtime_error("Lua table fixture read resource pools");}};
        GameSession session;
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,[&](ScriptCancellation token) {
            auto state=createSession(*shared->content,profile,source.mask(),SessionRandom(12345),token);
            state.companyWorld.emplace();
            // This isolated social world declares no initialized service computers.
            state.initializedWorld.emplace();state.criminal.emplace();return state;
        },{},&source,shared->resources->reader());
        session.publish(opening,*shared->content);session.state()->bootComplete=true;session.state()->speed=1;
        const auto address=*session.state()->socialSecurity->host;
        if(name=="absent-role")session.state()->socialSecurity->host.reset();
        const auto user=custom || readOnly ? "readonly" : "readwrite", code=custom || readOnly ? "ro" : "rw";
        if (!restart) {
            auto &state = *session.state();
            auto &schedule = *state.worldSchedule;
            // The isolated social world lacks the person factory resources for NPC dispatch.
            std::erase_if(schedule.events, [](const auto &event) {
                return event.kind == WorldEventKind::NpcMissionDispatch;
            });
            schedule.insert(WorldEventKind::NpcMissionDispatch, state.date + 7 * 86400);
            session.state()->links.push_back(address);session.state()->codes.push_back({address,userIdAccessCode(user,code)});
            auto &computers=session.state()->companyWorld->computers;
            auto &bank=std::ranges::find(computers,address,&SessionComputer::address)->records;
            require(bank.insertSorted({{"Name","Ghost"},{"Social Security","150"}},"Social Security")==7,"Unknown-person fixture ID differs");
            for(unsigned i=1;i<=40;++i) {
                auto relay=*session.state()->findHost("234.773.0.666");relay.address="20.30.40."+std::to_string(i);
                relay.location={30+int(i)*10,30+int(i%8)*25};relay.files.reset();
                session.state()->links.push_back(relay.address);session.state()->hosts.push_back(std::move(relay));
            }
            require(session.state()->gateway.files.insert({"Proxy_Disable",2,2,0,0,5,3}).has_value(),"Cannot install Proxy fixture");
        } else verify(*session.state());
        auto desktop=std::make_unique<Desktop>(*renderer,*shared,session,*session.state(),0,Desktop::Entry::Restored);desktop->start(0);
        Tour t{*renderer,*window,*desktop,session};
        t.click("okbutton 0 0 127.0.0.1");t.advance(1000);
        const auto link=std::ranges::find(session.state()->links,address);
        // A restored disabled Proxy starts a trace on connect, so reopen uses the same real route.
        if(name=="default") {
            t.click("worldmap_smallmap");t.advance(1100);
            for(unsigned i=1;i<=40;++i) {desktop->buttons().activate("worldmap 20.30.40."+std::to_string(i));desktop->update(++t.now);}
            desktop->buttons().activate("worldmap "+address);desktop->update(++t.now);t.click("worldmap_connect");
        } else t.click("linksscreen_link "+std::to_string(link-session.state()->links.begin()));
        if(name=="absent-role") {
            require(desktop->messages().visible() && !session.state()->connected && !desktop->buttons().get("dialler.number"),"Missing social role revived fixed-address entry");continue;
        }
        for (int i=0;i<15 && desktop->buttons().get("dialler.number");++i) t.advance(110);
        require(t.button("messagescreen_maintitle")->caption=="Social Security Database", "Social-security welcome title used the wrong owner");
        require(t.button("messagescreen_click 1 "+address)->bounds.w==80 && t.button("messagescreen_click 1 "+address)->bounds.x==280,"Native Log in width differs");
        t.click("messagescreen_click 1 "+address);t.click("useridscreen_code 0");t.advance(5000);t.click("useridscreen_proceed");t.advance(1500);
        require(session.remotePrincipal() && session.remotePrincipal()->name==user, "Social-security UserID did not grant selected account");
        const auto menu="menuscreentext 0 5 "+address;
        const auto beforeSearch=encodeSessionRecord(*session.state(),*shared->content);
        t.click(menu);
        if (name=="native-readonly") {
            require(desktop->buttons().get(menu) && !desktop->messages().visible() && encodeSessionRecord(*session.state(),*shared->content)==beforeSearch,
                    "Native denied search retained an action");continue;
        }
        if (name=="bad-entry") {
            require(desktop->buttons().get(menu) && desktop->messages().visible() && !desktop->buttons().get("name 0 0") &&
                encodeSessionRecord(*session.state(),*shared->content)==beforeSearch, "Failed entry replaced menu or published data");continue;
        }
        require(t.button("border1 0 0")->bounds.w==260 && t.button("name 0 0")->bounds.y==200, "Native search bounds differ");
        if (name=="missing") {
            t.query("No Such Person");t.settleRecord();
            const auto before=encodeSessionRecord(*session.state(),*shared->content);
            t.click("ss_commit");require(!desktop->messages().visible() && encodeSessionRecord(*session.state(),*shared->content)==before,
                                              "Exhausted search committed a stale final caption");
            const auto bank=session.state()->findComputer(address)->records;
            t.click("ss_close");t.advance(1100);t.click(menu);t.query(std::string(126,'A')+"é");t.settleRecord();
            require(!desktop->messages().visible() && desktop->buttons().get("ss_photo") &&
                    session.state()->findComputer(address)->records==bank, "Long UTF-8 search capture rejected or changed the bank");continue;
        }
        t.query("ZOë EXáMPLE");
        if (name=="bad-record" || name=="permission-error") {
            require(desktop->buttons().get("name 0 0") && desktop->messages().visible() && !desktop->buttons().get("ss_photo") &&
                    encodeSessionRecord(*session.state(),*shared->content)==beforeSearch, "Failed view preparation leaked controls or state");continue;
        }
        t.settleRecord();
        if (name=="missing-photo") {
            require(desktop->messages().visible() && t.button("ss_name")->caption=="logging on..." &&
                    session.state()->findComputer(address)->records.find(5)->fields.at("Personal Status")=="Employed", "Failed photograph published partial row");
            t.click("msgbox_close");t.click("ss_commit");require(!desktop->messages().visible(), "Failed scan produced a success result");
            t.click("ss_close");t.advance(1100);require(bool(desktop->buttons().get(menu)), "Failed photo left no route back to the menu");continue;
        }
        require(t.button("ss_name")->caption=="Zoë Exámple" && !desktop->buttons().get("ss_iq"), "Social-security scan displayed the wrong fields");
        if (restart) {
            require(t.button(fields[0])->caption==edited.number && t.button(fields[1])->caption==edited.dateOfBirth &&
                    t.button(fields[2])->caption==edited.maritalStatus && t.button(fields[3])->caption==edited.personalStatus, "Fresh UI did not show saved social field bytes");
            verify(*session.state());t.photograph(root/(name+(retail.empty()?"-restart-record.bmp":"-retail-record.bmp")));continue;
        }
        const auto bankBefore=session.state()->findComputer(address)->records;
        if (name=="default") session.state()->speed=0;
        t.click(fields[0]);t.key(SDLK_ESCAPE);t.text(edited.number);t.key(SDLK_RETURN);
        require(t.button(fields[0])->caption==edited.number,"Single-line Return inserted a newline");
        t.key(SDLK_TAB);require(desktop->buttons().highlighted()==t.button(fields[1]),"Social field Tab order differs");
        t.key(SDLK_ESCAPE);t.text(edited.dateOfBirth);
        t.key(SDLK_TAB);t.key(SDLK_ESCAPE);t.text("Lua marital ");
        SDL_Event preedit{};preedit.type=SDL_EVENT_TEXT_EDITING;preedit.edit.windowID=SDL_GetWindowID(window.get());
        preedit.edit.text="é";preedit.edit.start=0;preedit.edit.length=1;desktop->event(preedit,++t.now);
        require(t.button(fields[2])->caption=="Lua marital ","IME preedit changed committed social text");
        t.key(SDLK_RETURN);t.text("é");
        t.key(SDLK_TAB);t.key(SDLK_ESCAPE);t.text(edited.personalStatus);t.advance(10);
        require(t.button(fields[0])->bounds.h==15 && t.button(fields[3])->bounds.y==305 &&
                t.button(fields[2])->caption==edited.maritalStatus,"Single-line geometry/input lost field bytes");
        if (readOnly) {
            require(!desktop->buttons().get("ss_commit"), "Read-only permission exposed Commit");
            t.click("ss_close");t.advance(1100);
            require(session.state()->findComputer(address)->records==bankBefore && desktop->buttons().get(menu),
                    "Read-only field editing or Done changed the bank");continue;
        }
        if (name=="stale") {
            std::ranges::find(session.state()->companyWorld->computers,address,&SessionComputer::address)->records.setField(5,"Personal Status","Newer content");
            const auto newer=session.state()->findComputer(address)->records;
            t.click("ss_commit");require(desktop->messages().visible() && session.state()->findComputer(address)->records==newer,
                                              "Stale view overwrote a newer record");continue;
        }
        if(name=="default") {
            t.click("ss_commit");t.advance(2000);
            require(desktop->messages().text()=="Denied access by Proxy Server" && session.state()->findComputer(address)->records==bankBefore,"Enabled Proxy permitted social edit");
            t.click("msgbox_close");session.state()->speed=1;t.proxy(session);
            require(session.remotePrincipal() && session.remotePrincipal()->name==user,"Proxy work replaced accepted login");
            const auto &systems=session.state()->findComputer(address)->security.systems;
            require(std::ranges::any_of(systems,[](const auto &s){return s.type==1 && !s.enabled;}) &&
                    std::ranges::any_of(systems,[](const auto &s){return s.type==4 && s.enabled;}),"Proxy work changed wrong security system");
            session.state()->speed=0;
        }
        const auto date=session.state()->date;
        const auto seed=session.state()->randomSeed;
        t.click("ss_commit");
        if (name=="proxy" || name=="bad-result") {
            require(desktop->messages().visible() && session.state()->findComputer(address)->records==bankBefore,
                    "Proxy/result-preflight failure published social fields");
            if (name=="proxy") { t.advance(2000);require(desktop->messages().text()=="Denied access by Proxy Server", "Proxy outcome bypassed native catalog text"); }
            continue;
        }
        verify(*session.state());
        auto expected=bankBefore;
        expected.setField(5,"Social Security",edited.number);expected.setField(5,"D.O.B",edited.dateOfBirth);
        expected.setField(5,"Marital Status",edited.maritalStatus);expected.setField(5,"Personal Status",edited.personalStatus);
        require(session.state()->findComputer(address)->records==expected,"UI edit changed another record, credentials or order");
        require(session.remotePrincipal() && session.state()->date==date && session.state()->randomSeed==seed && desktop->messages().visible(),
                "Social-security commit lost authority, time/RNG or success result");
        if (name=="default") { require(session.state()->speed==0, "Social-security input resumed game time"); session.state()->speed=1; }
        t.advance(2000);require(desktop->messages().text()=="Social Security Record updated", "Social-security success used the wrong result text");
        t.click("msgbox_close");t.photograph(root/(name+"-record.bmp"));
        t.click("ss_close");t.advance(1100);t.click(menu);
        t.click("name 0 0");t.key(SDLK_ESCAPE);
        require(t.button("name 0 0")->caption.empty(), "Focused search Escape navigated instead of clearing");
        t.moveBlank();t.key(SDLK_ESCAPE);t.advance(1100);
        require(bool(desktop->buttons().get(menu)), "Unfocused Escape did not return to social menu");
        t.click(menu);t.query("Zoë Exámple");t.settleRecord();
        require(t.button(fields[3])->caption==edited.personalStatus, "Reopened record discarded accepted social fields");
        session.save(*shared->sessions,*shared->content);
        verify(shared->sessions->load(profile,*shared->content)->state);
        if (name=="default") { desktop.reset();timing(*renderer,*shared,session); }

    }
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t *argv[]) {
#else
int main(int argc,char *argv[]) {
#endif
    try {if (argc!=5 && argc!=6 && argc!=8) return 2;run(argv[1],argv[2],argv[3],argv[4],argc>=6,argc==8?fs::path(argv[7]):fs::path{});return 0;}
    catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}
