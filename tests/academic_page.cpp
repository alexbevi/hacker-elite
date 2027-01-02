// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/access_codes.h"
#include "game/company_world.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "sdl_wide_main.h"
#include <algorithm>
#include <array>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool ok,std::string_view why) { if (!ok) throw std::runtime_error(std::string(why)); }
void check(bool ok) { if (!ok) throw std::runtime_error(SDL_GetError()); }
std::string utf8(const fs::path &p) { const auto s=p.u8string(); return {s.begin(),s.end()}; }
constexpr std::array fields{"academic_collegequals","academic_uniquals","academic_otherquals"};
const AcademicQualifications edited{"Science      A\nMaths      A", "Physics, Class 1", "Résumé\nIndependent"};
struct Tour {
    SDL_Renderer &renderer;
    SDL_Window &window;
    Desktop &desktop;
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
    void advance(std::uint32_t delta) { desktop.update(now+=delta);desktop.draw();check(SDL_RenderPresent(&renderer)); }
    void query(std::string name) { click("name 0 0");key(SDLK_ESCAPE);text(name);key(SDLK_RETURN); }
    void settleRecord() { for (int i=0;i<8;++i) advance(101); }
    void photograph(const fs::path &path) {
        desktop.draw();
        const auto image=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>(SDL_RenderReadPixels(&renderer,nullptr),SDL_DestroySurface);
        check(bool(image));check(SDL_SaveBMP(image.get(),utf8(path).c_str()));
    }
};
void verify(const SessionState &state) {
    const auto &bank=state.findComputer(*state.population->academicHost)->records;
    const auto *record=bank.first("Name","Zoë Exámple");
    require(record && record->id==5 && record->fields==RecordFields{{"Name","Zoë Exámple"},{"IQ","172"},
        {"College",edited.college},{"University",edited.university},{"Other",edited.other},{"Extra","Preserve"}} &&
        bank.nextId()==7 && bank.entries().size()==6, "Visible edit changed identities, unrelated fields or bank counters");
}
void timing(SDL_Renderer &renderer,const CatalogLoginData &shared,GameSession &session,
            const fs::path &scenario, bool showUnknown) {
    ButtonManager buttons;
    MessageBox messages(shared.data,buttons,shared.assets->fonts,*shared.content,"en",1024,768);
    std::uint32_t tick=0;
    constexpr auto operation = RemoteOperation::ReadRecords;
    RemoteBranch branch{"academic.records", {}, &tick};
    auto route = RemoteView::lookup(*shared.content, operation, branch.name);
    auto page = std::make_unique<RemoteView>(renderer, ViewSource(shared, *shared.content), buttons, messages,
        session, 0, operation, std::move(route), nullptr, std::nullopt, std::move(branch));
    page->start();
    using enum ScriptKind;
    const auto script = Detail::readFile(scenario, maxScriptSourceBytes);
    ScriptProgram scan(std::string(script.begin(), script.end()), scenario.filename().string(), {
        {"search", {String}, Boolean, [&](auto args) {
            const auto field = buttons.get("name 0 0");
            if (!field) throw std::runtime_error("Expected the record query field");
            field->caption = std::get<std::string>(args[0]);
            buttons.activate("OK 16 -1");
            return !buttons.contains(field);
        }},
        {"advance", {Integer}, Nil, [&](auto args) -> ScriptValue {
            page->update(static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
            return {};
        }},
        {"tick", {}, Integer, [&](auto) { return std::int64_t(tick); }},
        {"caption", {String}, String, [&](auto args) {
            const auto button = buttons.get(std::get<std::string>(args[0]));
            if (!button) throw std::runtime_error("Missing record scan control");
            return button->caption;
        }},
        {"failed", {}, Boolean, [&](auto) { return page->takeError().has_value(); }},
    });
    const std::array<ScriptValue, 1> args{showUnknown};
    scan.invoke("run", args);
    const auto before=encodeSessionRecord(*session.state(),*shared.content);
    const auto originalBank=session.state()->findComputer(*session.state()->population->academicHost)->records;
    auto changed=session.state()->companyWorld->computers;
    auto &bank=std::ranges::find(changed,*session.state()->population->academicHost,&SessionComputer::address)->records;
    bank.setField(5,"Other","Newer content");
    session.state()->companyWorld->computers=std::move(changed);
    buttons.activate("academic_commit");
    require(page->takeError().has_value() && session.state()->findComputer(*session.state()->population->academicHost)->records.find(5)->fields.at("Other")=="Newer content",
            "Stale form overwrote a newer record");
    // Restore only the data changed by this isolated controller probe.
    std::ranges::find(session.state()->companyWorld->computers,*session.state()->population->academicHost,&SessionComputer::address)->records=originalBank;
    require(encodeSessionRecord(*session.state(),*shared.content)==before, "Timing probe changed saved gameplay");
    buttons.highlight(buttons.get(fields[0]));page->draw();
    require(SDL_TextInputActive(SDL_GetRenderWindow(&renderer)), "Academic fields did not acquire text input");
    auto disconnected=session.prepareConnection({"127.0.0.1"},false,*shared.content);session.commitConnection(disconnected);
    const auto retired=encodeSessionRecord(*session.state(),*shared.content);
    buttons.activate("academic_commit");page->update(2000);
    require(encodeSessionRecord(*session.state(),*shared.content)==retired, "Retired academic controls changed a disconnected world");
    page.reset();
    require(!buttons.get(fields[0]) && !SDL_TextInputActive(SDL_GetRenderWindow(&renderer)), "Academic destruction retained controls or input ownership");
}
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,bool restart) {
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit {~Quit(){SDL_Quit();}} quit;
    const auto window=std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)>(SDL_CreateWindow("Academic records",1024,768,0),SDL_DestroyWindow);
    check(bool(window));const auto renderer=std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)>(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
    check(bool(renderer));check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const std::vector<std::string> scenarios=restart ? std::vector<std::string>{"default","custom"} :
        std::vector<std::string>{"default","custom","readonly","proxy","bad-record","bad-result","permission-error","missing-photo","stale","missing"};
    for (const auto &name : scenarios) {
        std::cout<<"Checking academic UI "<<name<<(restart ? " restart" : "")<<std::endl;
        const bool custom=name=="custom", readOnly=name=="readonly";
        const auto home=root/(name+"-profiles");if (!restart) fs::create_directory(home);
        const auto world=custom ? "world-custom" : name=="proxy" ? "world-proxy" : name=="missing-photo" ? "world-photo" : "world";
        std::vector<std::string> args{"test","--login","macos",utf8(root),utf8(data),utf8(base),"--profiles",utf8(home),"--fallback",utf8(font),"--pack",utf8(root/world)};
        if (custom || name=="readonly" || name=="bad-record" || name=="bad-result" || name=="permission-error")
            args.insert(args.end(),{"--pack",utf8(root/name)});
        if (name == "default" && !restart) args.insert(args.end(), {"--dev-pack", utf8(base)});
        std::vector<char*> argv;for (auto &a:args) argv.push_back(a.data());
        auto shared=loadCatalogLogin(int(argv.size()),argv.data(),1);
        OnboardingProfile profile;
        if (restart) require(shared->onboarding->load("Agent",profile).succeeded(), "Cannot restore academic UI profile");
        else {
            profile={{"Agent","academic-ui-private-key"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(*shared->content)};
            require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),"Cannot create academic UI profile");
            profile.stage=OnboardingProfile::Stage::GatewayConnected;
        }
        CompanyWorldSource source{[] {return Image{594,315,std::vector<std::uint8_t>(594*315*4,255)};},
            [](std::string_view)->std::vector<std::uint8_t>{throw std::runtime_error("Lua table fixture read resource pools");}};
        GameSession session;
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,[&](ScriptCancellation token) {
            auto state=createSession(*shared->content,profile,source.mask(),SessionRandom(12345),token);
            state.companyWorld.emplace();
            // This isolated academic world declares no initialized service computers.
            state.initializedWorld.emplace();state.criminal.emplace();return state;
        },{},&source,shared->resources->reader());
        session.publish(opening,*shared->content);session.state()->bootComplete=true;session.state()->speed=1;
        const auto address=*session.state()->population->academicHost;
        const auto user=custom || readOnly ? "readonly" : "readwrite", code=custom || readOnly ? "ro" : "rw";
        if (!restart) {
            session.state()->links.push_back(address);session.state()->codes.push_back({address,userIdAccessCode(user,code)});
        } else verify(*session.state());
        auto desktop=std::make_unique<Desktop>(*renderer,*shared,session,*session.state(),0,Desktop::Entry::Restored);desktop->start(0);
        Tour t{*renderer,*window,*desktop};
        t.click("okbutton 0 0 127.0.0.1");t.advance(1000);
        const auto link=std::ranges::find(session.state()->links,address);
        t.click("linksscreen_link "+std::to_string(link-session.state()->links.begin()));
        for (int i=0;i<15 && desktop->buttons().get("dialler.number");++i) t.advance(110);
        t.click("messagescreen_click 1 "+address);t.click("useridscreen_code 0");t.advance(5000);t.click("useridscreen_proceed");t.advance(1500);
        const auto menu="menuscreentext 0 5 "+address;
        const auto beforeSearch=encodeSessionRecord(*session.state(),*shared->content);
        t.click(menu);
        require(t.button("border1 0 0")->bounds.w==260 && t.button("name 0 0")->bounds.y==200, "Native search bounds differ");
        if (name=="missing") {
            t.query("No Such Person");t.settleRecord();
            const auto before=encodeSessionRecord(*session.state(),*shared->content);
            t.click("academic_commit");require(!desktop->messages().visible() && encodeSessionRecord(*session.state(),*shared->content)==before,
                                              "Exhausted search committed a stale final caption");
            t.click("academic_close");t.advance(1100);t.click(menu);t.query(std::string(126,'A')+"é");t.settleRecord();
            require(!desktop->messages().visible() && desktop->buttons().get("academic_photo") &&
                    encodeSessionRecord(*session.state(),*shared->content)==before, "Long UTF-8 search capture rejected or changed the bank");continue;
        }
        t.query("ZOë EXáMPLE");
        if (name=="bad-record" || name=="permission-error") {
            require(desktop->buttons().get("name 0 0") && desktop->messages().visible() && !desktop->buttons().get("academic_photo") &&
                    encodeSessionRecord(*session.state(),*shared->content)==beforeSearch, "Failed view preparation leaked controls or state");continue;
        }
        t.settleRecord();
        if (name=="missing-photo") {
            require(desktop->messages().visible() && t.button("academic_name")->caption=="Name" &&
                    session.state()->findComputer(address)->records.find(5)->fields.at("Other")=="None", "Failed photograph published partial row");
            t.click("msgbox_close");t.click("academic_commit");require(!desktop->messages().visible(), "Failed scan produced a success result");
            t.click("academic_close");t.advance(1100);require(bool(desktop->buttons().get(menu)), "Failed photo left no route back to the menu");continue;
        }
        require(t.button("academic_name")->caption=="Zoë Exámple" && !desktop->buttons().get("academic_iq"), "Academic scan displayed the wrong fields");
        if (restart) {
            require(t.button(fields[0])->caption==edited.college && t.button(fields[1])->caption==edited.university &&
                    t.button(fields[2])->caption==edited.other, "Fresh UI did not show saved qualification bytes");
            verify(*session.state());continue;
        }
        const auto bankBefore=session.state()->findComputer(address)->records;
        if (name=="default") session.state()->speed=0;
        t.click(fields[0]);t.key(SDLK_ESCAPE);t.text("Science      A");t.key(SDLK_RETURN);t.text("Maths      A");
        t.key(SDLK_TAB);require(desktop->buttons().highlighted()==t.button(fields[1]), "Qualification Tab order differs");
        t.key(SDLK_ESCAPE);t.text(edited.university);
        t.key(SDLK_TAB);t.key(SDLK_ESCAPE);t.text("R");
        SDL_Event preedit{};preedit.type=SDL_EVENT_TEXT_EDITING;preedit.edit.windowID=SDL_GetWindowID(window.get());
        preedit.edit.text="é";preedit.edit.start=0;preedit.edit.length=1;desktop->event(preedit,++t.now);
        require(t.button(fields[2])->caption=="R", "IME preedit changed committed qualification text");
        t.key(SDLK_RETURN);require(t.button(fields[2])->caption=="R", "IME confirmation inserted a generic newline");
        t.text("é");t.text("sumé");t.key(SDLK_RETURN);
        SDL_Rect inputArea{};int inputCursor;check(SDL_GetTextInputArea(window.get(),&inputArea,&inputCursor));
        float fieldX,fieldY;check(SDL_RenderCoordinatesToWindow(renderer.get(),180,340,&fieldX,&fieldY));
        require(inputArea.y>fieldY, "Multiline IME area stayed on the first line");
        t.text("Independent");
        require(t.button(fields[0])->caption==edited.college && t.button(fields[2])->caption==edited.other,
                "Multiline keyboard/IME input lost field bytes");
        t.advance(10);
        if (name == "default") {
            const auto before = *session.state();
            const auto oldField = t.button(fields[2]);
            shared->developmentPacks.push_back(root / "editor-layout");
            t.key(SDLK_F5);
            const auto field = t.button(fields[2]);
            require(field != oldField && desktop->buttons().highlighted() == field &&
                        t.button(fields[0])->caption == edited.college &&
                        t.button(fields[1])->caption == edited.university && field->caption == edited.other &&
                        t.button("academic_name")->caption == "Zoë Exámple" && session.state()->sameWorld(before),
                    "Reload lost the multiline drafts, selected person, focus or session state");
        }
        if (readOnly) {
            require(!desktop->buttons().get("academic_commit"), "Read-only permission exposed Commit");
            t.click("academic_close");t.advance(1100);
            require(session.state()->findComputer(address)->records==bankBefore && desktop->buttons().get(menu),
                    "Read-only field editing or Done changed the bank");continue;
        }
        if (name=="stale") {
            session.state()->companyWorld->computers[0].records.setField(5,"Other","Newer content");
            const auto newer=session.state()->findComputer(address)->records;
            t.click("academic_commit");require(desktop->messages().visible() && session.state()->findComputer(address)->records==newer,
                                              "Stale view overwrote a newer record");continue;
        }
        const auto date=session.state()->date;
        const auto seed=session.state()->randomSeed;
        t.click("academic_commit");
        if (name=="proxy" || name=="bad-result") {
            require(desktop->messages().visible() && session.state()->findComputer(address)->records==bankBefore,
                    "Proxy/result-preflight failure published qualification fields");
            if (name=="proxy") { t.advance(2000);require(desktop->messages().text()=="Denied access by Proxy Server", "Proxy outcome bypassed native catalog text"); }
            continue;
        }
        verify(*session.state());
        require(session.remotePrincipal() && session.state()->date==date && session.state()->randomSeed==seed && desktop->messages().visible(),
                "Academic commit lost authority, time/RNG or success result");
        if (name=="default") { require(session.state()->speed==0, "Academic input resumed game time"); session.state()->speed=1; }
        t.advance(2000);require(desktop->messages().text()=="Academic record updated", "Academic success used the wrong result text");
        t.click("msgbox_close");t.photograph(root/(name+"-record.bmp"));
        t.click("academic_close");t.advance(1100);t.click(menu);
        t.click("name 0 0");t.key(SDLK_ESCAPE);
        require(t.button("name 0 0")->caption.empty(), "Focused search Escape navigated instead of clearing");
        t.moveBlank();t.key(SDLK_ESCAPE);t.advance(1100);
        require(bool(desktop->buttons().get(menu)), "Unfocused Escape did not return to academic menu");
        t.click(menu);t.query("Zoë Exámple");t.settleRecord();
        require(t.button(fields[2])->caption==edited.other, "Reopened record discarded accepted qualifications");
        session.save(*shared->sessions,*shared->content);
        verify(shared->sessions->load(profile,*shared->content)->state);
        if (name == "default" || custom) {
            desktop.reset();
            timing(*renderer, *shared, session, root / "academic_record_scan.lua", custom);
        }

    }
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t *argv[]) {
    SDL_SetMainReady();
#else
int main(int argc,char *argv[]) {
#endif
    try {if (argc!=5 && argc!=6) return 2;run(argv[1],argv[2],argv[3],argv[4],argc==6);return 0;}
    catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}
