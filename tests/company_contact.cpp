// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop_input.h"
#include "resources/detail.h"
#include "app/public_service_page.h"
#include "debug/log.h"
#include "financial_world_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr auto directorPhone = "(01234)56789", adminPhone = "(09876)54321";
std::string stage;
void require(bool value, const std::string &why) { if (!value) throw std::runtime_error(why); }
using Test::Scenario::check;
std::string path(const fs::path &p) { const auto s = p.u8string(); return {s.begin(), s.end()}; }
template<class F> void rejects(F action) {
    try { action(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected contact rejection");
}
struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    GameSession game;
    std::string development;
    Fixture(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
            const std::string &name, bool restore = false) {
        stage = name;
        const auto home = root / (name + "-profiles"); fs::create_directory(home);
        std::vector<std::string> args{"test", "--login", "macos", path(root), path(data), path(base),
            "--profiles", path(home), "--fallback", path(font)};
        if (name == "custom" || name == "bad" || name == "public-custom" || name == "public-bad-welcome" || name == "public-bad-contact" || name=="directory-custom" || name=="directory-bad")
            args.insert(args.end(), {"--pack", path(root / name)});
        const auto preview = [&](const char *pack) {
            development = pack;
            args.insert(args.end(), {"--pack", path(root / pack), "--dev-pack", path(base)});
        };
        if (name == "shared") preview("addressbook");
        if (name == "public-preview") preview("reception");
        if (name == "directory-preview") preview("directory");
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
            if (name.starts_with("public-")) s.links.push_back(Test::companyPublic);
            if (name.starts_with("directory-")) {
                s.initializedWorld->roles.emplace(InitializedComputerRole::InterNic,"458.615.48.651");
                s.companyWorld->companies.push_back({"Government",{},{},0,0,0,0,false,"Unlisted","Unlisted"});
                s.companyWorld->computers.push_back({"458.615.48.651","InterNIC","Government",{0,15,3,{}},0,true,true,{}});
                std::ranges::find(s.hosts,"458.615.48.651",&SessionHost::address)->targetable=false;
                std::ranges::find(s.hosts,Test::companyPublic,&SessionHost::address)->display=0;
                std::ranges::find(s.hosts,adminPhone,&SessionHost::address)->listed=false;
                if (name!="directory-small") for(unsigned n=0;n<40;++n) {
                    auto host=*s.findHost(Test::companyPublic);host.address="1.2.3."+std::to_string(100+n);
                    host.name.arguments["company"]="Relay "+std::to_string(n);host.listed=true;host.display=0;
                    if(n<2) {
                        auto computer=*s.findComputer(Test::companyPublic);computer.address=host.address;
                        computer.name="Directory case "+std::to_string(n);computer.running=n!=1;computer.externallyOpen=n!=0;
                        s.companyWorld->computers.push_back(std::move(computer));
                    }
                    s.hosts.push_back(std::move(host));
                }
            }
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
    auto moved = std::move(pending); rejects([&] { f.game.commitLinkDiscovery(pending, content); });
    f.game.commitLinkDiscovery(moved, content);
    require(state.sameWorld(expected), "Phone publication lost prepend/reveal semantics");
    rejects([&] { f.game.commitLinkDiscovery(moved, content); });
    auto duplicate = f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content);
    f.game.commitLinkDiscovery(duplicate, content);
    require(state.sameWorld(expected), "Duplicate phone link changed the world");
    std::ranges::find(state.hosts, adminPhone, &SessionHost::address)->display = 0;
    auto reveal = f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content);
    f.game.commitLinkDiscovery(reveal, content);
    require(state.sameWorld(expected), "Existing hidden link was not revealed");
    for (const unsigned level : {0U, 1U, 2U, 3U}) {
        state = original;
        Debug::configure({level, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Connections)});
        auto logged = f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content);
        f.game.commitLinkDiscovery(logged, content);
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
        rejects([&] { f.game.commitLinkDiscovery(stale, content); });
        require(f.record() == changed, "Rejected stale publication changed the world"); state = original;
    }
    state.companyWorld->companies[0].administrator = "Different owner";
    rejects([&] { f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content); }); state = original;
    auto stale = f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content);
    auto back = f.game.prepareConnection({"127.0.0.1"}, false, content); f.game.commitConnection(back); f.connect();
    const auto reconnected = f.record(); rejects([&] { f.game.commitLinkDiscovery(stale, content); });
    require(f.record() == reconnected, "Same-route reconnect revived a phone candidate");
    state.companyWorld->companies[0].administrator = "Unresolved";
    auto missing = companyContacts(state, Test::companyInternal);
    require(!missing.people[1].phone, "Unresolved identity invented a phone");
    auto noop = f.game.prepareCompanyPhoneLink(missing, CompanyContactRole::Administrator, content);
    const auto before = f.record(); f.game.commitLinkDiscovery(noop, content);
    require(f.record() == before, "Missing-person action invented a grant");
    state = original;
    auto sentinelHost = *state.findHost(adminPhone); sentinelHost.address = " "; state.hosts.push_back(std::move(sentinelHost));
    state.population->people[1].phone = " ";
    const auto sentinel = companyContacts(state, Test::companyInternal); const auto sentinelBefore = f.record();
    auto ignored = f.game.prepareCompanyPhoneLink(sentinel, CompanyContactRole::Administrator, content);
    f.game.commitLinkDiscovery(ignored, content);
    require(f.record() == sentinelBefore, "Single-space phone sentinel granted a link");
    state = original;
    auto foreign = f.game.prepareCompanyPhoneLink(contacts, CompanyContactRole::Administrator, content);
    GameSession other; rejects([&] { other.commitLinkDiscovery(foreign, content); });
    rejects([&] { f.game.commitLinkDiscovery(foreign, content); });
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
    void reload(const fs::path &pack, const char *manifest) {
        fs::copy_file(pack / manifest, pack / "manifest.json", fs::copy_options::overwrite_existing);
        key(SDLK_F5);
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
};

void contacts(SDL_Renderer &renderer, const fs::path &root, Fixture &f, const std::string &script,
              const std::string &name, bool restore) {
    using namespace HackerElite::Test::Scenario;
    auto &game = f.game;
    Desktop desktop(renderer, *f.shared, game, *game.state(), 0, Desktop::Entry::Restored);
    desktop.start(0);
    std::uint32_t now = 0;
    DesktopInput input{&renderer, SDL_GetRenderWindow(&renderer), &desktop, now, {}};
    auto host = input.bindings(f.shared->assets->theme, root, f.development);
    Snapshots<std::vector<std::uint8_t>> records;
    Snapshots<SessionRandomState> seeds;
    host.insert(host.end(), {
        {"link", {String}, Integer, [&](Args a) -> std::int64_t {
            const auto &links = game.state()->links;
            auto found = std::ranges::find(links, text(a[0]));
            return found == links.end() ? -1 : found - links.begin();
        }},
        {"display", {String}, Integer, [&](Args a) -> std::int64_t {
            const auto *location = game.state()->findHost(text(a[0]));
            if (!location) throw std::runtime_error("Missing host");
            return location->display;
        }},
        {"service", {String}, String, [&](Args a) -> std::string {
            const auto kind = publicServiceKind(*game.state(), text(a[0]));
            if (kind == PublicServiceKind::Company) return "company";
            if (kind == PublicServiceKind::Bank) return "bank";
            return "";
        }},
        {"connected", {}, Boolean, [&](Args) { return game.state()->connected; }},
        {"authorized", {}, Boolean, [&](Args) { return bool(game.remotePrincipal()); }},
        {"record", {}, Integer, [&](Args) { return records.capture(f.record()); }},
        {"seed", {}, Integer, [&](Args) { return seeds.capture(game.state()->randomSeed); }},
        {"speed", {Integer}, Nil, [&](Args a) -> ScriptValue {
            game.state()->speed = number(a[0]);
            return {};
        }},
        {"image", {String, String}, Nil, [&](Args a) -> ScriptValue {
            fs::copy_file(root / leaf(text(a[0])), root / "graphics" / leaf(text(a[1])), fs::copy_options::overwrite_existing);
            return {};
        }},
        {"save", {}, Nil, [&](Args) -> ScriptValue {
            game.save(*f.shared->sessions, *f.shared->content);
            return {};
        }},
        {"disconnect", {}, Nil, [&](Args) -> ScriptValue {
            auto back = game.prepareConnection({"127.0.0.1"}, false, *f.shared->content);
            game.commitConnection(back);
            return {};
        }},
    });
    ScriptProgram suite(script, "company contacts", std::move(host), {.hostCalls = 1024});
    const std::array<ScriptValue, 1> args{name};
    std::get<std::monostate>(suite.invoke(restore ? "resume" : "run", args));
}

void previewMenu(Tour &t, const fs::path &pack, const std::string &address) {
    auto &desktop = *t.desktop;
    t.dial(address);
    t.key(SDLK_RETURN);
    t.advance(300);
    const auto old = t.button("menuscreentext 0 2 " + address);
    require(old->bounds.x > -300 && old->bounds.x < 140, "Expected a moving directory row");
    const auto connected = t.f.record();

    t.reload(pack, "invalid.json");
    require(desktop.takeError() && desktop.messages().visible() && desktop.buttons().contains(old) &&
                !desktop.buttons().get("partial") && t.f.record() == connected,
            "Failed menu reload changed the live controls or session");
    t.click("msgbox_close");
    t.reload(pack, "replacement.json");
    const auto search = t.button("search");
    require(search->bounds.x >= 80 && search->bounds.x < 85 && !desktop.buttons().contains(old),
            "Menu reload restarted or skipped the slide");
    t.click("invalid");
    require(desktop.takeError().value_or("").find("Invalid public menu destination") != std::string::npos &&
                desktop.messages().visible() && desktop.buttons().contains(search) && t.f.record() == connected,
            "Replacement entered an unavailable password page");
    t.click("msgbox_close");
    t.click("search");
    t.click("linksscreen_close");
    require(t.button("search") != search && !desktop.buttons().get(old->id()),
            "Directory return lost the selected menu");
}

void directory(SDL_Renderer &renderer,const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,bool restore) {
    constexpr auto address="458.615.48.651";
    if(restore) {
        for(const auto name:{"directory-persist","directory-custom"}) {
            Fixture f(root,data,base,font,name,true);Tour t(renderer,f);
            require(f.game.state()->links.front()==Test::companyPublic && f.game.state()->findHost(Test::companyPublic)->display==1,
                "Restored directory discovery lost saved link/reveal");
            t.dial(Test::companyPublic);require(t.button("messagescreen_maintitle")->caption=="Fixture Company","Saved directory discovery did not reach the public server");
        }
        return;
    }
    {
        Fixture f(root, data, base, font, "directory-preview");
        Tour t(renderer, f);
        previewMenu(t, root / "directory", address);
    }
    {
        Fixture f(root,data,base,font,"directory-mechanism");auto &s=*f.game.state();const auto &content=*f.shared->content;
        auto connection=f.game.prepareConnection({"127.0.0.1",address},true,content);f.game.commitConnection(connection);
        std::ranges::find(s.hosts,Test::companyPublic,&SessionHost::address)->display=2;
        const auto before=s;auto pending=f.game.prepareDirectoryLink(Test::companyPublic,content);require(s.sameWorld(before),"Directory preparation published early");
        ++s.age;const auto changed=f.record();rejects([&]{f.game.commitLinkDiscovery(pending,content);});require(f.record()==changed,"Stale directory discovery leaked fields");s=before;
        auto accepted=f.game.prepareDirectoryLink(Test::companyPublic,content);f.game.commitLinkDiscovery(accepted,content);
        auto expected=before;expected.links.insert(expected.links.begin(),Test::companyPublic);std::ranges::find(expected.hosts,Test::companyPublic,&SessionHost::address)->display=1;
        require(s.sameWorld(expected),"Directory discovery changed unrelated world/RNG facts");
        rejects([&]{f.game.commitLinkDiscovery(accepted,content);});
        std::ranges::find(s.hosts,Test::companyPublic,&SessionHost::address)->display=0;const auto hidden=f.record();
        auto duplicate=f.game.prepareDirectoryLink(Test::companyPublic,content);f.game.commitLinkDiscovery(duplicate,content);
        require(f.record()==hidden,"Duplicate directory Add revealed an existing hidden link");
        rejects([&]{f.game.prepareDirectoryLink(adminPhone,content);});
        auto stale=f.game.prepareDirectoryLink(Test::companyPublic,content);auto home=f.game.prepareConnection({"127.0.0.1"},false,content);f.game.commitConnection(home);
        const auto disconnected=f.record();rejects([&]{f.game.commitLinkDiscovery(stale,content);});require(f.record()==disconnected,"Disconnected directory discovery published");
        rejects([&]{f.game.prepareDirectoryLink(Test::companyPublic,content);});
    }
    for(const auto name:{"directory-small","directory-persist","directory-custom","directory-direct","directory-bad"}) {
        Fixture f(root,data,base,font,name);Tour t(renderer,f);t.dial(address);t.key(SDLK_RETURN);t.advance(1100);
        const auto before=f.record();const auto old=t.button("menuscreentext 0 2 "+std::string(address));t.click(old->id());
        if(std::string_view(name)=="directory-bad") {
            require(t.desktop->messages().visible() && t.desktop->buttons().get(old->id())==old && f.record()==before && !t.desktop->buttons().get("linksscreen_close"),
                "Failed directory preflight retired public menu or changed world");continue;
        }
        require(t.button("linksscreen_maintitle")->caption=="InterNIC" &&
            t.button("linksscreen_subtitle")->caption==(std::string_view(name)=="directory-custom"?"Selected directory é":"Search list") &&
            t.desktop->buttons().get("linksscreen_iptitle") && !t.desktop->buttons().get("linksscreen_deletelink 0") &&
            !t.desktop->buttons().get("linksscreen_showlink 0") && !f.game.remotePrincipal() && f.record()==before,
            "Directory source lost headings, native controls or unauthenticated read-only entry");
        const bool small=std::string_view(name)=="directory-small";
        require(bool(t.desktop->buttons().get("linksscreen_filtertext"))!=small,"Directory filter threshold differs from native full list size");
        if(!small) {
            const auto visible=[&](std::string_view address) {
                for(int i=0;i<33;++i)if(t.button("linksscreen_link "+std::to_string(i))->caption==address)return true;
                return false;
            };
            require(visible("1.2.3.100") && visible("1.2.3.101") && visible("1.2.3.102") && visible(directorPhone) && !visible(adminPhone),
                "Directory applied computer/running/private/display filters or included an unlisted phone");
            for(unsigned i=0;i<24 && !visible("1.2.3.139");++i){t.click("scrolldown linksscreen_scroll");t.advance(1);}
            require(visible("1.2.3.139"),"Directory scrollbar did not reach its captured final location");
            require(t.button("linksscreen_filtertext")->bounds.w==460,"Directory filter did not leave room for Close");
            t.click("linksscreen_filtertext");t.key(SDLK_ESCAPE);
            SDL_Event text{};text.type=SDL_EVENT_TEXT_INPUT;text.text.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));text.text.text="fIXtuRE";
            t.desktop->event(text,++t.now);t.click("linksscreen_filter");t.advance(1);
        }
        int row=-1;for(int i=0;i<33;++i)if(t.button("linksscreen_link "+std::to_string(i))->caption==Test::companyPublic)row=i;
        require(row>=0,"Directory excluded a listed hidden public server or ignored case-insensitive name filtering");
        const auto capture=[&](std::string_view suffix) {
            std::array<Uint8,3> color{};
            if(std::string_view(name)!="directory-persist")return color;
            t.desktop->draw();
            std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer,nullptr),SDL_DestroySurface);check(bool(pixels));
            Uint8 alpha;check(SDL_ReadSurfacePixel(pixels.get(),17,147+row*15,&color[0],&color[1],&color[2],&alpha));
            check(SDL_SaveBMP(pixels.get(),path(root/("directory-"+std::string(suffix)+".bmp")).c_str()));return color;
        };
        const auto icon=capture("before-add");
        if(std::string_view(name)=="directory-direct") {
            t.click("linksscreen_link "+std::to_string(row));
            for(unsigned n=0;n<18 && t.desktop->buttons().get("dialler.number");++n)t.advance(110);
            require(f.game.state()->connected && f.game.state()->route==std::vector<std::string>{"127.0.0.1",Test::companyPublic} &&
                std::ranges::find(f.game.state()->links,Test::companyPublic)==f.game.state()->links.end() && !f.game.remotePrincipal() &&
                t.button("messagescreen_maintitle")->caption=="Fixture Company","Directory row dial lost direct routing or silently stored the link");continue;
        }
        t.click("linksscreen_addlink "+std::to_string(row));t.advance(1);
        const auto stored=capture("after-add");
        if(std::string_view(name)=="directory-persist")require(icon!=stored,"Saved directory link retained its rendered Add icon");
        require(f.game.state()->links.front()==Test::companyPublic && f.game.state()->findHost(Test::companyPublic)->display==1 &&
            f.game.state()->randomSeed==decodeSessionRecord(before,f.game.state()->profile,*f.shared->content).randomSeed,
            "Directory Add lost saved discovery or consumed gameplay RNG");
        t.click("linksscreen_close");require(bool(t.desktop->buttons().get("menuscreentext 0 2 "+std::string(address))),"Directory Close did not return to InterNIC menu");
        t.click("worldmap_connect");t.click("disconnectedscreen_click 0 127.0.0.1");t.advance(1100);
        if(!small)f.game.save(*f.shared->sessions,*f.shared->content);
    }
    std::cout<<"InterNIC directory sources, filtering, native controls, discovery, direct dial, rollback and saved continuation passed\n";
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         const fs::path &file, const std::string &selected, bool restore) {
    using namespace HackerElite::Test::Scenario;
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    auto window = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>(
        SDL_CreateWindow("Company contacts", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    auto renderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    if (selected.empty()) {
        directory(*renderer, root, data, base, font, restore);
        if (!restore) {
            Fixture f(root, data, base, font, "mechanism");
            mechanism(f);
        }
    }
    const auto bytes = Detail::readFile(file, maxScriptSourceBytes);
    const std::string script(bytes.begin(), bytes.end());
    std::vector<std::string> cases;
    bool matched = false;
    ScriptProgram suite(script, "contact cases", {
        {"scenario", {String, Boolean}, Nil, [&](Args a) -> ScriptValue {
            const auto name = leaf(text(a[0]));
            if (selected.empty() || name == selected) {
                matched = true;
                if (!restore || std::get<bool>(a[1])) cases.push_back(name);
            }
            return {};
        }},
    });
    std::get<std::monostate>(suite.invoke("cases"));
    if (!matched) throw std::runtime_error("Unknown contact scenario");
    for (const auto &name : cases) {
        std::cout << (restore ? "Restoring " : "Checking ") << name << std::endl;
        Fixture f(root, data, base, font, name, restore);
        contacts(*renderer, root, f, script, name, restore);
    }
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 7 && argc != 8) return 2;
        run(argv[1], argv[2], argv[3], argv[4], argv[5], path(argv[6]), argc == 8);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << stage << ": " << e.what() << '\n';
        return 1;
    }
}
