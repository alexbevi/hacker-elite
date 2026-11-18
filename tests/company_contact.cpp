// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "debug/log.h"
#include "financial_world_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr auto directorPhone = "(01234)56789", adminPhone = "(09876)54321";
std::string stage;
void require(bool value, const std::string &why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
std::string path(const fs::path &p) { const auto s = p.u8string(); return {s.begin(), s.end()}; }
template<class F> void rejects(F action) {
    try { action(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected contact rejection");
}
struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    GameSession game;
    Fixture(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
            const std::string &name, bool restore = false) {
        stage = name;
        const auto home = root / (name + "-profiles"); fs::create_directory(home);
        std::vector<std::string> args{"test", "--login", "macos", path(root), path(data), path(base),
            "--profiles", path(home), "--fallback", path(font)};
        if (name == "custom" || name == "bad") args.insert(args.end(), {"--pack", path(root / name)});
        std::vector<char *> argv; for (auto &a : args) argv.push_back(a.data());
        shared = loadCatalogLogin(argv.size(), argv.data(), 1);
        OnboardingProfile profile{{"Agent", "contact-private-marker"}, {3, true},
            OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(*shared->content)};
        if (restore) require(shared->onboarding->load("Agent", profile).succeeded(), "Cannot restore profile");
        else {
            require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(), "Cannot create profile");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
        }
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, [&](ScriptCancellation token) {
            auto s = createSession(*shared->content, profile,
                {594, 315, std::vector<std::uint8_t>(594*315*4, 255)}, SessionRandom(42), token);
            Test::addFinancialWorld(s);
            const std::array names{"M. Director", "Admin O'Neil"};
            const std::array phones{directorPhone, adminPhone};
            s.companyWorld->companies[0].managingDirector = name == "legacy" ? std::nullopt : std::optional<std::string>(names[0]);
            s.companyWorld->companies[0].administrator = names[1];
            for (unsigned i = 0; i < 2; ++i) {
                auto &person = s.population->people[i]; person.name = names[i]; person.phone = phones[i];
                s.companyWorld->companies.push_back({names[i], {}, {}, 0, 0, 0, 0, false, "Unlisted", "Unlisted"});
                s.companyWorld->computers.push_back({phones[i], std::string(names[i])+" phone", names[i], {32, 0, 1, {}}, 0, true, true, {}});
                auto host = *s.findHost(Test::companyPublic); host.address = phones[i]; host.display = 0;
                host.location = {300+int(i)*100, 100};
                host.name.arguments["company"] = std::string(names[i]) + " phone";
                host.owner.arguments["company"] = names[i]; s.hosts.push_back(std::move(host));
            }
            if (name == "shared") s.population->people[1].phone = directorPhone;
            s.links.push_back(Test::companyInternal);
            return s;
        }, {}, nullptr, shared->resources->reader());
        game.publish(opening, *shared->content); game.state()->bootComplete = true; game.state()->speed = 1;
    }
    auto record() const { return encodeSessionRecord(*game.state(), *shared->content); }
    void connect() {
        auto change = game.prepareConnection({"127.0.0.1", Test::companyInternal}, true, *shared->content);
        game.commitConnection(change);
    }
};
void mechanism(Fixture &f) {
    stage = "mechanism"; f.connect(); const auto &content = *f.shared->content;
    auto &state = *f.game.state(); const auto original = state;
    const auto contacts = companyContacts(state, Test::companyInternal);
    require(contacts.people[0].name == "M. Director" && contacts.people[1].phone == adminPhone,
        "Contacts did not resolve independent raw role names");
    auto pending = f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content);
    auto expected = original; expected.links.insert(expected.links.begin(), adminPhone);
    std::ranges::find(expected.hosts, adminPhone, &SessionHost::address)->display = 1;
    require(pending.state().sameWorld(expected) && state.sameWorld(original), "Phone preparation changed live state or unrelated facts");
    auto moved = std::move(pending); rejects([&] { f.game.commitCompanyPhoneLink(pending, content); });
    f.game.commitCompanyPhoneLink(moved, content);
    require(state.sameWorld(expected), "Phone publication lost prepend/reveal semantics");
    rejects([&] { f.game.commitCompanyPhoneLink(moved, content); });
    auto duplicate = f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content);
    f.game.commitCompanyPhoneLink(duplicate, content);
    require(state.sameWorld(expected), "Duplicate phone link changed the world");
    std::ranges::find(state.hosts, adminPhone, &SessionHost::address)->display = 0;
    auto reveal = f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content);
    f.game.commitCompanyPhoneLink(reveal, content);
    require(state.sameWorld(expected), "Existing hidden link was not revealed");
    for (const unsigned level : {0U, 1U, 2U, 3U}) {
        state = original;
        Debug::configure({level, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Connections)});
        auto logged = f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content);
        f.game.commitCompanyPhoneLink(logged, content);
        require(state.sameWorld(expected), "Connection logging changed phone-link state or RNG");
    }
    Debug::configure({});
    state = original;
    for (const auto kind : {0, 1, 2, 3}) {
        auto stale = f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content);
        if (kind == 0) ++state.date;
        if (kind == 1) ++state.population->people[0].age;
        if (kind == 2) state.companyWorld->companies[0].administrator = "Different owner";
        if (kind == 3) state.links.erase(state.links.begin());
        const auto changed = f.record();
        rejects([&] { f.game.commitCompanyPhoneLink(stale, content); });
        require(f.record() == changed, "Rejected stale publication changed the world"); state = original;
    }
    state.companyWorld->companies[0].administrator = "Different owner";
    rejects([&] { f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content); }); state = original;
    auto stale = f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content);
    auto back = f.game.prepareConnection({"127.0.0.1"}, false, content); f.game.commitConnection(back); f.connect();
    const auto reconnected = f.record(); rejects([&] { f.game.commitCompanyPhoneLink(stale, content); });
    require(f.record() == reconnected, "Same-route reconnect revived a phone candidate");
    state.companyWorld->companies[0].administrator = "Unresolved";
    auto missing = companyContacts(state, Test::companyInternal);
    require(!missing.people[1].phone, "Unresolved identity invented a phone");
    auto noop = f.game.prepareCompanyPhoneLink(missing, CompanyContactRole::Administrator, content);
    const auto before = f.record(); f.game.commitCompanyPhoneLink(noop, content);
    require(f.record() == before, "Missing-person action invented a grant");
    state = original;
    auto sentinelHost = *state.findHost(adminPhone); sentinelHost.address = " "; state.hosts.push_back(std::move(sentinelHost));
    state.population->people[1].phone = " ";
    const auto sentinel = companyContacts(state, Test::companyInternal); const auto sentinelBefore = f.record();
    auto ignored = f.game.prepareCompanyPhoneLink(sentinel, CompanyContactRole::Administrator, content);
    f.game.commitCompanyPhoneLink(ignored, content);
    require(f.record() == sentinelBefore, "Single-space phone sentinel granted a link");
    state = original;
    auto foreign = f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content);
    GameSession other; rejects([&] { other.commitCompanyPhoneLink(foreign, content); });
    rejects([&] { f.game.commitCompanyPhoneLink(foreign, content); });
    rejects([&] { f.game.prepareCompanyPhoneLink(contacts, static_cast<CompanyContactRole>(9), content); });
    auto disconnect = f.game.prepareConnection({"127.0.0.1"}, false, content); f.game.commitConnection(disconnect);
    std::cout << "Contact capture, prepend/reveal, moves, duplicates, complete-world staleness and reconnect guards passed\n";
}
struct Tour {
    SDL_Renderer &renderer;
    Fixture &f;
    std::unique_ptr<Desktop> desktop;
    std::uint32_t now = 0;
    Tour(SDL_Renderer &r, Fixture &fixture) : renderer(r), f(fixture) { reopen(); }
    void reopen() {
        desktop = std::make_unique<Desktop>(renderer, *f.shared, f.game, *f.game.state(), now, Desktop::Entry::Restored);
        desktop->start(now); click("okbutton 0 0 127.0.0.1"); advance(1100);
    }
    auto button(std::string_view id) {
        auto b = desktop->buttons().get(id);
        require(bool(b), "Missing control "+std::string(id)+": "+desktop->takeError().value_or("no error")); return b;
    }
    void click(std::string_view id) {
        const auto b = button(id); float x, y;
        check(SDL_RenderCoordinatesToWindow(&renderer, b->bounds.x+1.f, b->bounds.y+1.f, &x, &y));
        SDL_Event e{}; e.type=SDL_EVENT_MOUSE_MOTION; e.motion.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer)); e.motion.x=x; e.motion.y=y;
        desktop->event(e, ++now); e={};e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;e.button.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
        e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;desktop->event(e,++now);
        e.type=SDL_EVENT_MOUSE_BUTTON_UP;desktop->event(e,++now); (void)desktop->takeSoundCommands();
    }
    void key(SDL_Keycode key) {
        SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));e.key.key=key;desktop->event(e,++now);
    }
    void advance(unsigned elapsed) {
        desktop->update(now+=elapsed); desktop->draw();
        if (const auto error=desktop->takeError()) throw std::runtime_error(*error);
        (void)desktop->takeSoundCommands();
    }
    void dial(std::string_view address) {
        const auto &links=f.game.state()->links;
        const auto found=std::ranges::find(links,address);require(found!=links.end(),"Phone discovery did not save a link");
        click("linksscreen_link "+std::to_string(found-links.begin()));
        for(unsigned n=0;n<18 && desktop->buttons().get("dialler.number");++n)advance(110);
    }
    void about() {
        dial(Test::companyInternal);advance(1100);
        click("menuscreentext 0 1 "+std::string(Test::companyInternal));
    }
    void capture(const fs::path &file) {
        desktop->draw();
        std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(&renderer,nullptr),SDL_DestroySurface);
        check(bool(image));
        for(const auto bounds:std::array{SDL_Rect{80,60,350,25},SDL_Rect{80,80,350,20},SDL_Rect{50,170,150,15},SDL_Rect{300,170,150,15}}) {
            bool ink=false;const auto color=f.shared->assets->theme.color(bounds.y==60?"MenuText":"DefaultText").rgb();
            for(int y=bounds.y;y<bounds.y+bounds.h && !ink;++y)for(int x=bounds.x;x<bounds.x+bounds.w;++x) {
                Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(image.get(),x,y,&r,&g,&b,&a));
                if(std::abs(int(r)-color.r)+std::abs(int(g)-color.g)+std::abs(int(b)-color.b)<6){ink=true;break;}
            }
            require(ink,"Contact heading/name has no rendered pixels");
        }
        check(SDL_SaveBMP(image.get(),path(file).c_str()));
    }
};
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,bool restore) {
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit{~Quit(){SDL_Quit();}}quit;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Company contacts",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    if(restore) {
        Fixture f(root,data,base,font,"persist",true);const auto before=f.record();
        require(!f.game.state()->connected && f.game.state()->links.front()==adminPhone && f.game.state()->findHost(adminPhone)->display==1,
            "Fresh process lost discovered link/reveal");
        Tour t(*renderer,f);t.dial(adminPhone);
        require(t.button("voicescreen_maintitle")->caption=="Admin O'Neil" && f.game.state()->randomSeed==decodeSessionRecord(before,f.game.state()->profile,*f.shared->content).randomSeed,
            "Restored phone link did not enter selected call presentation");
        std::cout<<"Fresh process retained contact facts and used the saved phone link\n";return;
    }
    {Fixture f(root,data,base,font,"mechanism");mechanism(f);}
    for(const auto name:{"persist","legacy","shared","custom","bad"}) {
        Fixture f(root,data,base,font,name);Tour t(*renderer,f);t.about();
        if(std::string_view(name)=="bad") {
            require(t.desktop->messages().visible() && t.desktop->buttons().get("menuscreen_maintitle") && !t.desktop->buttons().get("companyscreen_maintitle"),
                "Failed contact preflight retired the bank menu");continue;
        }
        require(!f.game.remotePrincipal() && t.button("companyscreen_subtitle")->caption==(std::string_view(name)=="custom"?"Directory é":"Company data"),
            "Company contacts added authority or ignored selected text");
        require(t.button("companyscreen_admin")->caption=="Admin O'Neil", "Company admin name came from account records");
        if(std::string_view(name)=="legacy") {
            require(t.button("companyscreen_md")->caption=="Unlisted" && t.button("companyscreen_adminemail")->caption=="Unlisted" &&
                t.button("companyscreen_admintel")->caption=="Unlisted" && !t.desktop->buttons().get("companyscreen_mdadd"),
                "Unknown director did not preserve native coupled contact fallback");
        } else require(t.button("companyscreen_mdemail")->caption=="M__Director@Fixture_Company.net" &&
            t.button("companyscreen_adminemail")->caption=="Admin_O_Neil@Fixture_Company.net","Email normalization changed native bytes/case");
        const auto oldAdmin=t.button("companyscreen_adminadd");
        require(oldAdmin->bounds.x==285 && oldAdmin->bounds.y==211 && oldAdmin->bounds.w==13 && oldAdmin->bounds.h==13,
            "Administrator Add geometry differs");
        t.capture(root/(std::string(name)+".bmp"));
        const auto before=f.record();
        if(std::string_view(name)=="persist") {
            const auto icon=root/"graphics/add_h.tif";std::ifstream in(icon,std::ios::binary);std::string bytes((std::istreambuf_iterator<char>(in)),{});in.close();
            {std::ofstream out(icon,std::ios::binary|std::ios::trunc);out<<"invalid";}
            t.click("companyscreen_adminadd");
            require(t.desktop->messages().visible() && t.desktop->buttons().get("companyscreen_adminadd")==oldAdmin && f.record()==before,
                "Failed Add preflight published a link/reveal or replaced the source");
            {std::ofstream out(icon,std::ios::binary|std::ios::trunc);out.write(bytes.data(),bytes.size());}
            t.click("msgbox_close");
        }
        t.click("companyscreen_adminadd");
        const auto phone=std::string_view(name)=="shared"?directorPhone:adminPhone;
        require(!t.desktop->buttons().get("companyscreen_adminadd") && f.game.state()->links.front()==phone && f.game.state()->findHost(phone)->display==1 &&
            f.game.state()->randomSeed==decodeSessionRecord(before,f.game.state()->profile,*f.shared->content).randomSeed,
            "Add did not publish prepend/reveal and retire only its control");
        if(std::string_view(name)=="shared") {
            require(bool(t.desktop->buttons().get("companyscreen_mdadd")),"Shared phone removed the unclicked Add control");
            const auto once=f.record();t.click("companyscreen_mdadd");require(f.record()==once,"Shared phone duplicated a saved link");
        }
        t.key(SDLK_ESCAPE);require(bool(t.desktop->buttons().get("menuscreen_maintitle")),"Contact Escape did not return to bank menu");
        if(std::string_view(name)=="persist") f.game.save(*f.shared->sessions,*f.shared->content);
        auto back=f.game.prepareConnection({"127.0.0.1"},false,*f.shared->content);f.game.commitConnection(back);
        const auto disconnected=f.record();
        ButtonManager retired; const std::array retiredButtons{oldAdmin};
        ButtonManager::Replacement attachment(retired, std::span<const std::shared_ptr<Button>>{});
        attachment.attach(retiredButtons); attachment.commit(); retired.activate(oldAdmin->id()); t.advance(1);
        require(f.record()==disconnected,"Retired contact callback published after disconnect");
    }
    std::cout<<"Bank About, native captions/bounds, independent Add controls, legacy fallback, failed preflight and persistence passed\n";
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try{if(argc<5)return 2;run(argv[1],argv[2],argv[3],argv[4],argc>5);return 0;}
    catch(const std::exception &e){std::cerr<<stage<<": "<<e.what()<<'\n';return 1;}
}
