// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "app/public_service_page.h"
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
        if (name == "custom" || name == "bad" || name == "public-custom" || name == "public-bad-welcome" || name == "public-bad-contact" || name=="directory-custom" || name=="directory-bad")
            args.insert(args.end(), {"--pack", path(root / name)});
        const auto preview = [&](const char *pack) {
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
    void openContacts() {
        advance(1100);
        click("menuscreentext 0 1 " + std::string(Test::companyInternal));
    }
    void about() {
        dial(Test::companyInternal);
        openContacts();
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
void sharedNumber(Tour &t, const fs::path &pack) {
    auto &desktop = *t.desktop;
    const auto original = t.button("companyscreen_mdadd");
    const auto saved = t.f.record();
    t.reload(pack, "invalid.json");
    require(desktop.takeError() && desktop.messages().visible() && desktop.buttons().contains(original) &&
            !desktop.buttons().get("partial") && t.f.record() == saved,
            "Failed reload changed the remaining Add control or saved phone");
    t.click("msgbox_close");
    t.reload(pack, "replacement.json");
    const auto director = t.button("save_director");
    require(!desktop.buttons().contains(original) && director->caption == "M. Director" &&
            !desktop.buttons().get("save_admin") && t.f.record() == saved,
            "Reload lost the unclicked role or restored the consumed Add control");

    ButtonManager retired;
    ButtonManager::Replacement attachment(retired, {});
    const std::array controls{original};
    attachment.attach(controls);
    attachment.commit();
    retired.activate(original->id());
    t.advance(1);
    require(desktop.buttons().contains(director), "Retired Add callback reached the new layout");
    t.click("retry_admin");
    require(desktop.takeError().value_or("").find("Unavailable contact") != std::string::npos &&
            desktop.buttons().contains(director) && t.f.record() == saved,
            "A replacement added a consumed number");
    t.click("save_director");
    require(!desktop.buttons().get("save_director") && !desktop.buttons().get("save_admin") &&
            desktop.buttons().get("return_to_bank") && t.f.record() == saved,
            "Shared phone duplicated a link or lost the selected view");
    t.key(SDLK_ESCAPE);
    require(bool(desktop.buttons().get("return_to_bank")), "Replacement ignored its own Escape policy");
    t.click("return_to_bank");
    t.openContacts();
    require(desktop.buttons().get("return_to_bank") && !desktop.buttons().get("save_director") &&
            !desktop.buttons().get("save_admin"),
            "Reopening restored an already linked phone");
    t.reload(pack, "original.json");
    require(!desktop.buttons().get("companyscreen_mdadd") && !desktop.buttons().get("companyscreen_adminadd") &&
            desktop.buttons().get("companyscreen_back"), "Default layout lost the saved phone on reload");
}
void previewWelcome(Tour &t, const fs::path &pack) {
    auto &desktop = *t.desktop;
    t.dial(Test::companyPublic);
    t.advance(800);
    const auto original = t.button("messagescreen_message");
    const auto prefix = original->caption;
    require(!prefix.empty() && prefix != "Fixture Public", "Expected a partial welcome caption");
    t.f.game.state()->speed = 0;
    t.key(SDLK_RETURN);
    require(desktop.buttons().contains(original), "Paused Return opened contacts");
    t.f.game.state()->speed = 1;
    const auto connected = t.f.record();

    t.reload(pack, "invalid.json");
    require(desktop.takeError() && desktop.messages().visible() && desktop.buttons().contains(original) &&
                original->caption == prefix && !desktop.buttons().get("partial") && t.f.record() == connected,
            "Failed welcome reload replaced the live page or changed the connection");
    t.click("msgbox_close");
    t.reload(pack, "replacement.json");
    const auto replacement = t.button("intro");
    require(!desktop.buttons().contains(original) && replacement->caption == prefix &&
                t.button("visit")->bounds.x == 80 && t.f.record() == connected,
            "Replacement restarted the reveal or changed the connection");
    t.key(SDLK_KP_ENTER);
    require(desktop.buttons().contains(replacement), "Replacement inherited default Return behavior");
    t.click("invalid");
    require(desktop.takeError().value_or("").find("Invalid public welcome destination") != std::string::npos &&
                desktop.messages().visible() && desktop.buttons().contains(replacement) && t.f.record() == connected,
            "Public-company replacement opened an unavailable menu");
    t.click("msgbox_close");
    t.advance(1250);
    require(replacement->caption == "Fixture Public", "Welcome missed its original reveal deadline");
    const auto before = t.f.record();
    t.click("visit");
    require(t.button("companyscreen_admin")->caption == "Admin O'Neil" &&
                !desktop.buttons().contains(replacement) && !t.f.game.remotePrincipal() && t.f.record() == before,
            "Replacement did not reach contacts on the original connection");
}
void publicCompanies(SDL_Renderer &renderer,const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,bool restore) {
    if (restore) {
        for (const auto name:{"public-persist","public-custom"}) {
            Fixture f(root,data,base,font,name,true);Tour t(renderer,f);
            require(f.game.state()->links.front()==adminPhone && f.game.state()->findHost(adminPhone)->display==1,
                "Restored company contact lost its discovered phone");
            t.dial(Test::companyPublic);t.key(SDLK_RETURN);
            require(t.button("companyscreen_admin")->caption=="Admin O'Neil" && !t.desktop->buttons().get("companyscreen_adminadd") &&
                !t.desktop->buttons().get("companyscreen_back"),"Restored company welcome did not use current saved contacts");
            t.click("worldmap_connect");t.click("disconnectedscreen_click 0 127.0.0.1");t.advance(1100);t.dial(adminPhone);
            require(t.button("voicescreen_maintitle")->caption=="Admin O'Neil" && !f.game.remotePrincipal(),
                "Restored public-company discovery did not reach the administrator call");
        }
        return;
    }
    {
        Fixture f(root, data, base, font, "public-preview");
        Tour t(renderer, f);
        previewWelcome(t, root / "reception");
    }
    for (const auto name:{"public-persist","public-custom","public-bad-welcome","public-bad-contact"}) {
        Fixture f(root,data,base,font,name);Tour t(renderer,f);const auto before=f.record();
        require(publicServiceKind(*f.game.state(),Test::companyPublic)==PublicServiceKind::Company &&
                publicServiceKind(*f.game.state(),Test::companyInternal)==PublicServiceKind::Bank,
                "Ordinary public routing changed financial-bank precedence");
        if (std::string_view(name)=="public-bad-welcome") {
            const auto &links=f.game.state()->links;
            t.click("linksscreen_link "+std::to_string(std::ranges::find(links,Test::companyPublic)-links.begin()));
            for(unsigned n=0;n<18 && t.desktop->buttons().get("dialler.number");++n)t.desktop->update(t.now+=110);
            require(t.desktop->messages().visible() && t.desktop->takeError() && f.record()==before && !f.game.state()->connected &&
                t.desktop->buttons().get("linksscreen_link 0") && !t.desktop->buttons().get("messagescreen_maintitle"),
                "Failed public-company welcome published connection or retired Links");
            continue;
        }
        t.dial(Test::companyPublic);t.advance(2100);
        const bool custom=std::string_view(name)=="public-custom";
        require(t.button("messagescreen_maintitle")->caption==(custom?"Selected Fixture Company":"Fixture Company") &&
                t.button("messagescreen_subtitle")->caption=="Public Access Server" &&
                t.button("messagescreen_message")->caption==(custom?"Selected Fixture Public":"Fixture Public") &&
                t.button("messagescreen_click 1 "+std::string(Test::companyPublic))->bounds.w==40 && !f.game.remotePrincipal(),
                "Company welcome lost canonical names, selected formatting, native geometry or unauthenticated entry");
        const auto connected=f.record();const auto welcome=t.button("messagescreen_click 1 "+std::string(Test::companyPublic));
        if(custom)t.key(SDLK_KP_ENTER);else t.click(welcome->id());
        if(std::string_view(name)=="public-bad-contact") {
            require(t.desktop->messages().visible() && t.desktop->buttons().get(welcome->id())==welcome && f.record()==connected &&
                !t.desktop->buttons().get("companyscreen_maintitle"),"Failed company-contact preflight retired welcome or changed state");
            continue;
        }
        require(t.button("companyscreen_admin")->caption=="Admin O'Neil" && !t.desktop->buttons().get("companyscreen_back") &&
                !f.game.remotePrincipal() && f.record()==connected,"Public-company contacts changed authority/state or invented Back");
        t.capture(root/(std::string(name)+".bmp"));
        const auto contact=t.button("companyscreen_maintitle");t.key(SDLK_ESCAPE);
        require(t.desktop->buttons().get("companyscreen_maintitle")==contact && f.record()==connected,
                "Public-company Escape invented a return page");
        t.click("companyscreen_adminadd");
        require(f.game.state()->links.front()==adminPhone && f.game.state()->findHost(adminPhone)->display==1 &&
                !t.desktop->buttons().get("companyscreen_adminadd") && !f.game.remotePrincipal() &&
                f.game.state()->randomSeed==decodeSessionRecord(connected,f.game.state()->profile,*f.shared->content).randomSeed,
                "Public-company Add lost checked phone discovery or consumed RNG");
        t.click("worldmap_connect");t.click("disconnectedscreen_click 0 127.0.0.1");t.advance(1100);
        f.game.save(*f.shared->sessions,*f.shared->content);
        t.dial(adminPhone);require(t.button("voicescreen_maintitle")->caption=="Admin O'Neil",
                "Public-company discovery did not open the administrator phone");
    }
    std::cout<<"Ordinary-company welcome/contact routing, native no-return page, selected catalogs, rollback and saved phone calling passed\n";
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
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,bool restore) {
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit{~Quit(){SDL_Quit();}}quit;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Company contacts",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    directory(*renderer,root,data,base,font,restore);
    publicCompanies(*renderer,root,data,base,font,restore);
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
            sharedNumber(t, root / "addressbook");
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
