// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop_input.h"
#include "app/caption_cues.h"
#include "app/frontend.h"
#include "app/phone_presentation.h"
#include "app/timed_form_session.h"
#include "app/view_list.h"
#include "game/company_world.h"
#include "company_world_fixture.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "sdl_wide_main.h"
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using namespace HackerElite::Test::Scenario;
void clear(SDL_Renderer &renderer, const Theme &theme) {
    check(SDL_SetRenderClipRect(&renderer, nullptr));
    const auto background = theme.color("Background").rgb();
    check(SDL_SetRenderDrawColor(&renderer, background.r, background.g, background.b, 255));
    check(SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_NONE));
    check(SDL_FlushRenderer(&renderer));
    check(SDL_RenderClear(&renderer));
}
bool hasInk(SDL_Surface &pixels, SDL_Rect bounds, Rgb color) {
    for (int y = bounds.y; y < bounds.y + bounds.h; ++y)
        for (int x = bounds.x; x < bounds.x + bounds.w; ++x) {
            Uint8 r, g, b, a;
            check(SDL_ReadSurfacePixel(&pixels, x, y, &r, &g, &b, &a));
            if (std::abs(int(r) - color.r) + std::abs(int(g) - color.g) + std::abs(int(b) - color.b) < 6)
                return true;
        }
    return false;
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &e) {
        require(std::string_view(e.what()).find("phone-private-marker") == std::string_view::npos,
                "Phone failure exposed private provider data");
        return;
    }
    throw std::runtime_error("Expected phone failure");
}
void phoneFacts(SessionState &s) {
    Test::addCompanyWorld(s);
    s.companyWorld->computers[1].security = {32, 0, 1, {}};
    // Native resolution uses computer.company; person.phone deliberately names another host.
    s.population = SessionPopulation{
        2, {{1, "Fixture Company", "127.0.0.1", "127.0.0.1", Test::companyPublic, 30, 0, 2, true, {}}}, {}};
    s.npcWorld = SessionNpcWorld{0, {{1, 0, {}, {}, {}}}};
    s.companyWorld->companies[0].administrator = "Fixture Company";
    for (auto &host : s.hosts) {
        if (host.address == Test::companyPublic)
            host.location = {100, 100};
        if (host.address == Test::companyInternal)
            host.location = {200, 100};
    }
    s.links.push_back(Test::companyPublic);
    s.links.push_back(Test::companyInternal);
}
void policy(const CatalogLoginData &shared, const fs::path &base, const fs::path &root, const std::string &script) {
    const auto &content = *shared.content;
    const OnboardingProfile profile{{"Agent", "phone-private-marker"},
                                    {3, true},
                                    OnboardingProfile::Stage::GatewayConnected,
                                    captureOnboardingIdentity(content)};
    auto state = createSession(
        content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(42));
    phoneFacts(state);
    state.generation = 1;
    const auto selected = [&](std::string_view name) {
        return ContentSet::load({base, root / name}, &shared.data);
    };
    const auto custom = selected("custom");
    const auto fresh = selected("fresh");
    const std::map<std::string, const ContentSet *> providers{{"default", &content}, {"custom", &custom}, {"fresh", &fresh}};
    ScriptProgram suite(script, "phone policy", {
        {"answer", {Integer, String}, Boolean, [&](Args args) {
            state.npcWorld->people[0].status = number(args[0]);
            const auto before = encodeSessionRecord(state, content);
            const auto &variant = text(args[1]);
            const auto facts = prepareVoicePhone(*providers.at(variant), state, Test::companyInternal);
            require(facts.name == "Fixture Company" && facts.voice == 2 && facts.address == Test::companyInternal,
                    "Phone owner or voice capture differs");
            if (variant == "default") {
                const auto restored = decodeSessionRecord(before, profile, content);
                require(prepareVoicePhone(content, restored, Test::companyInternal).answered == facts.answered,
                        "Saved status changed the answer query");
            }
            require(encodeSessionRecord(state, content) == before, "Phone query changed state or gameplay RNG");
            return facts.answered;
        }},
    });
    std::get<std::monostate>(suite.invoke("policy"));
    const auto before = encodeSessionRecord(state, content);
    for (const auto name : {"feature", "schema", "arguments", "signature", "extra", "no-gameplay", "error",
                            "result", "host", "budget"}) {
        rejects([&] {
            const auto custom = selected(name);
            prepareVoicePhone(custom, state, Test::companyInternal);
        });
        require(encodeSessionRecord(state, content) == before, "Failed phone query published state");
    }
    auto cancellation = std::make_shared<std::atomic_bool>(true);
    rejects([&] { prepareVoicePhone(content, state, Test::companyInternal, cancellation); });
    for (const auto address : {"", "missing", Test::companyPublic, "123456789012345678901234"})
        rejects([&] { prepareVoicePhone(content, state, address); });
    auto missing = state;
    missing.npcWorld.reset();
    rejects([&] { prepareVoicePhone(content, missing, Test::companyInternal); });
    missing = state;
    missing.population->people[0].name = "Other person";
    rejects([&] { prepareVoicePhone(content, missing, Test::companyInternal); });
    missing = state;
    missing.population.reset();
    missing.npcWorld.reset();
    rejects([&] { prepareVoicePhone(content, missing, Test::companyInternal); });
}
void checkDrawing(SDL_Renderer &renderer, TimedRemoteForm &page) {
    const SDL_Rect clip{12, 13, 20, 30};
    check(SDL_SetRenderClipRect(&renderer, &clip));
    page.draw();
    SDL_Rect retained{};
    check(SDL_GetRenderClipRect(&renderer, &retained));
    require(SDL_RenderClipEnabled(&renderer) && SDL_RectsEqual(&clip, &retained), "Phone draw changed its caller's clip");
    check(SDL_SetRenderClipRect(&renderer, nullptr));
}

void calls(SDL_Renderer &renderer, const CatalogLoginData &shared, GameSession &session,
           const fs::path &root, const fs::path &base, const std::string &script, std::string name) {
    ButtonManager buttons;
    MessageBox messages(shared.data, buttons, shared.assets->fonts, *shared.content, "en", 1024, 768);
    double now = 0;
    std::unique_ptr<ContentSet> selected;
    std::unique_ptr<TimedRemoteForm> page;
    Snapshots<std::shared_ptr<Button>> controls;
    const auto control = [&](std::string_view id) {
        const auto button = buttons.get(id);
        require(bool(button), "Missing call control");
        return button;
    };
    const auto call = [&]() -> TimedRemoteForm & {
        require(bool(page), "Missing phone page");
        return *page;
    };
    std::optional<SessionState> before;
    bool answered = false;
    ScriptProgram suite(script, "phone", {
        {"connect", {Boolean}, Nil, [&](Args a) -> ScriptValue {
            const bool connected = std::get<bool>(a[0]);
            std::vector<std::string> route{"127.0.0.1"};
            if (connected) route.insert(route.end(), {Test::companyPublic, Test::companyInternal});
            auto change = session.prepareConnection(std::move(route), connected, *shared.content);
            session.commitConnection(change);
            return {};
        }},
        {"open", {Integer, Integer, Number}, Nil, [&](Args a) -> ScriptValue {
            require(!page, "Previous call still open");
            session.state()->npcWorld->people[0].status = number(a[1]);
            before = *session.state();
            now = std::get<double>(a[2]);
            const auto facts = prepareVoicePhone(*shared.content, *session.state(), session.state()->route.back());
            answered = facts.answered;
            auto binding = TimedFormSession::bind(shared, "phone.call", facts.address,
                PhonePresentation::inputs(facts, number(a[0])));
            page = std::make_unique<TimedRemoteForm>(renderer, ViewSource(shared, *shared.content), buttons, messages,
                std::move(binding), TimedFormSession::lifetime(session, session.state()->route), [&] { return now; });
            checkDrawing(renderer, *page);
            return {};
        }},
        {"close", {}, Boolean, [&](Args) {
            const auto retained = call().registrations();
            page.reset();
            require(std::ranges::none_of(retained, [&](const auto &b) { return buttons.contains(b); }),
                    "Retained phone control survived its page");
            return session.state()->sameWorld(*before);
        }},
        {"start", {}, Nil, [&](Args) -> ScriptValue {
            call().start();
            return {};
        }},
        {"answered", {}, Boolean, [&](Args) { return answered; }},
        {"animating", {}, Boolean, [&](Args) { return call().animating(); }},
        {"wake_delay", {}, Integer, [&](Args) { return std::int64_t(call().nextWakeDelay().value_or(-1)); }},
        {"redraw_requested", {}, Boolean, [&](Args) { return call().takeRedrawRequest(); }},
        {"phase", {}, String, [&](Args) { return std::string(call().tag()); }},
        {"recording", {}, String, [&](Args) -> std::string {
            const auto value = PhonePresentation::observe(&call());
            if (!value) return "absent";
            require(value->address == Test::companyInternal, "Wrong recorder source");
            if (value->stage == VoicePhoneObservation::Stage::Speaking) return "speaking";
            if (value->stage == VoicePhoneObservation::Stage::HungUp) return "hung-up";
            return "other";
        }},
        {"time", {Number}, Nil, [&](Args a) -> ScriptValue {
            now = std::get<double>(a[0]);
            return {};
        }},
        {"update", {Integer}, Nil, [&](Args a) -> ScriptValue {
            call().update(number(a[0]));
            return {};
        }},
        {"hidden_update", {}, Nil, [&](Args) -> ScriptValue {
            ButtonManager::Replacement hidden(buttons, call().registrations());
            call().update();
            return {};
        }},
        {"sounds", {}, String, [&](Args) {
            std::string result;
            for (const auto &command : call().takeSoundCommands()) {
                const auto &sound = std::get<PlaySound>(command);
                require(sound.gain == 1, "Unexpected call volume");
                if (!result.empty()) result += " ";
                result += sound.resource;
            }
            return result;
        }},
        {"reload", {String, Integer}, Boolean, [&](Args a) {
            std::unique_ptr<ContentSet> next;
            if (!text(a[0]).empty())
                next = std::make_unique<ContentSet>(ContentSet::load({base, root / leaf(text(a[0]))}, &shared.data));
            try {
                call().reload(next ? *next : *shared.content, number(a[1]));
            } catch (const std::exception &) {
                return false;
            }
            selected = std::move(next);
            return true;
        }},
        {"modal", {}, Boolean, [&](Args) { return messages.visible(); }},
        {"count", {}, Integer, [&](Args) { return std::int64_t(call().registrations().size()); }},
        {"caption", {String}, String, [&](Args a) { return control(text(a[0]))->caption; }},
        {"control", {String}, Integer, [&](Args a) { return controls.capture(control(text(a[0]))); }},
        {"bounds", {String, Integer, Integer, Integer, Integer}, Boolean, [&](Args a) {
            const auto rect = control(text(a[0]))->bounds;
            return rect.x == number(a[1]) && rect.y == number(a[2]) && rect.w == number(a[3]) && rect.h == number(a[4]);
        }},
        {"capture", {String, String}, Nil, [&](Args a) -> ScriptValue {
            clear(renderer, shared.assets->theme);
            call().draw();
            auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
            check(bool(pixels));
            const auto &theme = shared.assets->theme;
            const auto ink = theme.color("DefaultText").rgb();
            require(hasInk(*pixels, {80, 60, 350, 25}, theme.color("MenuText").rgb()), "Phone title has no visible pixels");
            require(hasInk(*pixels, {80, 80, 350, 20}, ink), "Phone subtitle has no visible pixels");
            require(hasInk(*pixels, control(text(a[1]))->bounds, ink), "Phone transcript has no visible pixels");
            if (!text(a[0]).empty()) check(SDL_SaveBMP(pixels.get(), utf8(root / (leaf(text(a[0])) + ".bmp")).c_str()));
            check(SDL_RenderPresent(&renderer));
            return {};
        }},
    }, {.hostCalls = 4096});
    const std::array<ScriptValue, 1> args{name};
    std::get<std::monostate>(suite.invoke("calls", args));
}

void desktopCall(SDL_Renderer &renderer, SDL_Window &window, const CatalogLoginData &shared, GameSession &session,
                 const fs::path &root, const std::string &script, const std::string &name, const std::string &development) {
    session.state()->speed = 1;
    Desktop desktop(renderer, shared, session, *session.state(), 0, Desktop::Entry::Restored);
    desktop.start(0);
    std::uint32_t now = 1000;
    DesktopInput input{&renderer, &window, &desktop, now, {}};
    auto host = input.bindings(shared.assets->theme, root, development);
    Snapshots<std::optional<AccessLogBank>> logs;
    Snapshots<std::vector<std::uint8_t>> records;
    const auto log = [&](const std::string &address) -> const std::optional<AccessLogBank> & {
        const auto *computer = session.state()->findComputer(address);
        require(computer, "Missing phone route computer");
        return computer->logs;
    };
    host.insert(host.end(), {
        {"link", {String}, Integer, [&](Args a) -> std::int64_t {
            const auto &links = session.state()->links;
            return std::ranges::find(links, text(a[0])) - links.begin();
        }},
        {"connected", {}, Boolean, [&](Args) { return session.state()->connected; }},
        {"pause", {}, Nil, [&](Args) -> ScriptValue {
            session.state()->speed = 0;
            return {};
        }},
        {"wake_delay", {}, Integer, [&](Args) { return std::int64_t(desktop.nextWakeDelay().value_or(-1)); }},
        {"redraw_on_timeout", {}, Boolean, [&](Args) {
            const auto activity = desktop.frameActivity();
            const std::array<ScriptValue, 7> args{
                std::string("desktop"), desktop.animating(), activity.live, activity.connected,
                activity.remoteOnDemand, activity.inspection, activity.taskWindows,
            };
            return shared.content->activateView("hacker-elite:frontend-redraw")->invoke("redraw", args);
        }},
        {"redraw_requested", {}, Boolean, [&](Args) { return desktop.takeRedrawRequest(); }},
        {"wait", {Integer}, Nil, [&](Args a) -> ScriptValue {
            SDL_Delay(static_cast<std::uint32_t>(number(a[0])));
            return {};
        }},
        {"authorized", {}, Boolean, [&](Args) { return bool(session.remotePrincipal()); }},
        {"record", {}, Integer, [&](Args) { return records.capture(encodeSessionRecord(*session.state(), *shared.content)); }},
        {"route", {}, String, [&](Args) {
            std::string path;
            for (const auto &address : session.state()->route) {
                if (!path.empty()) path += " ";
                path += address;
            }
            return path;
        }},
        {"logs", {String}, Integer, [&](Args a) { return logs.capture(log(text(a[0]))); }},
        {"log_count", {String}, Integer, [&](Args a) {
            const auto &bank = log(text(a[0]));
            return std::int64_t(bank ? bank->entries().size() : 0);
        }},
        {"last_log", {String, Integer, String, String}, Boolean, [&](Args a) {
            const auto &bank = log(text(a[0]));
            if (!bank || bank->entries().empty()) return false;
            const auto &pair = bank->entries().back();
            return pair.visible && pair.original == pair.visible && pair.visible->type == number(a[1]) &&
                (text(a[2]).empty() || pair.visible->source == text(a[2])) &&
                (text(a[3]).empty() || pair.visible->data[0] == text(a[3]));
        }},
    });
    ScriptProgram suite(script, "desktop phone", std::move(host), {.hostCalls = 1024});
    const std::array<ScriptValue, 1> args{name};
    std::get<std::monostate>(suite.invoke("desktop", args));
}

struct Case {
    std::string name, pack, manifest;
};

std::vector<Case> cases(const std::string &script) {
    std::vector<Case> tests;
    ScriptProgram suite(script, "phone cases", {
        {"scenario", {String, String, String}, Nil, [&](Args a) -> ScriptValue {
            tests.push_back({leaf(text(a[0])), leaf(text(a[1])), text(a[2])});
            return {};
        }},
    });
    std::get<std::monostate>(suite.invoke("cases"));
    return tests;
}

void captionCues(SDL_Renderer &renderer, const CatalogLoginData &shared) {
    ButtonManager buttons;
    MessageBox messages(shared.data, buttons, shared.assets->fonts, *shared.content, "en", 1024, 768);
    constexpr auto target = "caption-cues:window";
    const ViewSource source(shared, *shared.content);
    double now = 0;
    std::string variant = "original";
    bool live = true;
    int starts = 0;
    class SyntheticLifetime final : public TimedRemoteForm::Lifetime {
    public:
        SyntheticLifetime(const bool &live, int &starts) : _live(live), _starts(starts) {}
        void start() noexcept override { ++_starts; }
        bool current() const noexcept override { return _live; }

    private:
        const bool &_live;
        int &_starts;
    };
    const auto newForm = [&] {
        const auto ready = shared.content->catalogs().lookup("en", "caption-cues:ready");
        TimedRemoteForm::Binding binding{"status", "example", {},
            [&](const ContentSet &, std::string_view operation, std::string_view snapshot) {
                require(operation == "status" && snapshot.empty(), "Unexpected synthetic view input");
                return TimedRemoteForm::View{target, variant, "status"};
            }, ready, ready};
        return std::make_unique<TimedRemoteForm>(renderer, source, buttons, messages, std::move(binding),
            std::make_unique<SyntheticLifetime>(live, starts), [&] { return now; });
    };
    const auto caption = [&] {
        const auto button = buttons.get("status");
        require(bool(button), "Synthetic caption control was retired unexpectedly");
        return button->caption;
    };
    auto form = newForm();
    require(caption() == "Waiting" && form->tag() == "ready" && !form->nextWakeDelay(),
            "Prepared form exposed a deadline before publication");
    form->start();
    form->start();
    require(starts == 1 && form->nextWakeDelay() == 10, "Publication did not activate the scope exactly once");
    now = 10;
    form->update();
    require(caption() == "Waiting" && !form->takeRedrawRequest(), "Cue advanced at exact equality");
    now = 11;
    form->update();
    require(caption() == "Working" && form->tag() == "busy" && form->nextWakeDelay() == 10,
            "Due cue did not publish the next state once");

    variant = "incompatible";
    rejects([&] { form->reload(*shared.content, 11); });
    require(caption() == "Working" && form->nextWakeDelay() == 10, "Rejected reload changed the accepted cue");
    variant = "replacement";
    form->reload(*shared.content, 11);
    require(caption() == "Working again" && form->nextWakeDelay() == 10 && form->takeRedrawRequest(),
            "Reload did not preserve the accepted cue, deadline and redraw");
    auto sounds = form->takeSoundCommands();
    require(sounds.size() == 1 && std::get<PlaySound>(sounds.front()).resource == "sounds/fixture.wav" &&
                form->takeSoundCommands().empty(), "Reload replayed or lost the queued sample");

    now = 99;
    form->update();
    require(messages.visible() && caption() == "Working again" && form->tag() == "busy" && !form->nextWakeDelay() &&
                form->takeRedrawRequest() && form->takeSoundCommands().empty(), "Invalid advance leaked presentation work");
    messages.close();
    form->reload(*shared.content, 99);
    ++now;
    form->update();
    require(caption() == "Finished" && form->tag() == "done" && !form->nextWakeDelay() &&
                form->takeRedrawRequest() && form->takeSoundCommands().empty(), "Silent terminal cue did not complete");

    form.reset();
    now = 0;
    variant = "original";
    form = newForm();
    form->start();
    now = 11;
    form->update();
    require(caption() == "Working", "Retirement fixture did not reach the queued cue");
    live = false;
    now = 22;
    form->update();
    require(!form->current() && form->tag() == "busy" && !form->nextWakeDelay() &&
                !form->takeRedrawRequest() && form->takeSoundCommands().empty(), "Inactive scope published a cue");
    rejects([&] { form->reload(*shared.content, 22); });
}

void frontendWake(SDL_Renderer &renderer, SDL_Window &window, CatalogLoginData &shared,
                  const OnboardingProfile &profile, const fs::path &root, const std::string &script) {
    const auto resources = shared.resources->reader();
    const auto map = loadSessionMask(*shared.content, resources, profile.gateway.defcon);
    const CompanyWorldSource worldSource{[&] { return map; },
        [&](std::string_view key) { return resources.read(key); }};
    const auto opening = prepareSession(*shared.sessions, *shared.content, profile,
        [&](ScriptCancellation stop) {
            return createSession(*shared.content, profile, map, SessionRandom(12345),
                                 std::move(stop), SessionCreationFacts::PendingWorld);
        }, {}, &worldSource, resources);
    auto state = *opening.state();
    require(state.population && !state.population->people.empty(), "Wake fixture has no generated people");
    const auto phone = state.population->people.front().phone;
    require(!phone.empty(), "Wake fixture has no generated phone");
    state.links.insert(state.links.begin(), phone);
    state.bootComplete = true;
    shared.sessions->save(state, *shared.content);
    Frontend frontend(window, renderer, shared, 0);
    require(frontend.login(), "Wake fixture did not open Login");
    frontend.update(1200);

    fs::copy_file(root / "phone-wake" / "earlier.json", root / "phone-wake" / "manifest.json",
                  fs::copy_options::overwrite_existing);
    SDL_Event key{};
    key.type = SDL_EVENT_KEY_DOWN;
    key.key.windowID = SDL_GetWindowID(&window);
    key.key.key = SDLK_F5;
    frontend.event(key, 1201);
    require(frontend.waitTimeout(1202) == 7 && !frontend.failed(), "Frontend wake replacement did not reload");

    require(frontend.login()->input.replace("userid_name", "Agent"), "Cannot select the saved phone profile");
    key.key.key = SDLK_RETURN;
    frontend.event(key, 1203);
    auto *desktop = frontend.desktop();
    require(desktop, "Wake fixture did not restore Desktop");
    std::uint32_t now = 1204;
    DesktopInput input{&renderer, &window, desktop, now, {}};
    auto bindings = input.bindings(shared.assets->theme, root, "");
    bindings.insert(bindings.end(), {
        {"phone_link", {}, Integer, [&](Args) -> std::int64_t {
            const auto &links = frontend.session()->links;
            return std::ranges::find(links, phone) - links.begin();
        }},
        {"remote_delay", {}, Integer, [&](Args) { return std::int64_t(desktop->nextWakeDelay().value_or(-1)); }},
        {"redraw_requested", {}, Boolean, [&](Args) { return frontend.takeRedrawRequest(); }},
        {"wait_timeout", {Integer}, Integer, [&](Args args) {
            return std::int64_t(frontend.waitTimeout(number(args[0])).value_or(-1));
        }},
        {"wait", {Integer}, Nil, [&](Args args) -> ScriptValue {
            SDL_Delay(static_cast<std::uint32_t>(number(args[0])));
            return {};
        }},
        {"update_frontend", {}, Nil, [&](Args) -> ScriptValue {
            frontend.update(++now);
            return {};
        }},
    });
    ScriptProgram suite(script, "frontend phone wake", std::move(bindings));
    std::get<std::monostate>(suite.invoke("frontend_wake"));
    require(!frontend.failed(), "Phone wake journey reported a frontend failure");
}

void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         const fs::path &file, std::string_view selected) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    auto window = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>(
        SDL_CreateWindow("Voice phone", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    auto renderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>(
        SDL_CreateRenderer(window.get(), std::getenv("HE_PHONE_RENDERER")), SDL_DestroyRenderer);
    check(bool(renderer));
    std::cout << "Renderer: " << SDL_GetRendererName(renderer.get()) << std::endl;
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto bytes = Detail::readFile(file, maxScriptSourceBytes);
    const std::string script(bytes.begin(), bytes.end());
    bool ran = false;
    for (const auto &[name, pack, manifest] : cases(script)) {
        if (!selected.empty() && selected != name) continue;
        ran = true;
        std::cout << "Checking " << name << std::endl;
        const auto home = root / (name + "-profiles");
        fs::create_directory(home);
        std::vector<std::string> args{"test",     "--login",    "macos",    utf8(root),   utf8(data),
                                      utf8(base), "--profiles", utf8(home), "--fallback", utf8(font)};
        args.insert(args.end(), {"--pack", utf8(root / pack)});
        if (!manifest.empty()) {
            fs::copy_file(root / pack / (leaf(manifest) + ".json"), root / pack / "manifest.json",
                          fs::copy_options::overwrite_existing);
            args.insert(args.end(), {"--dev-pack", utf8(base)});
        }
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(int(argv.size()), argv.data(), 1);
        if (name == "caption-cues") {
            captionCues(*renderer, *shared);
            continue;
        }
        if (name == "default")
            policy(*shared, base, root, script);
        OnboardingProfile profile{{"Agent", "phone-private-marker"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() &&
                    shared->onboarding->complete(profile).succeeded(),
                "Cannot create phone profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        if (name == "frontend-wake") {
            frontendWake(*renderer, *window, *shared, profile, root, script);
            continue;
        }
        GameSession session;
        auto opening = prepareSession(
            *shared->sessions, *shared->content, profile,
            [&](ScriptCancellation token) {
                auto s = createSession(*shared->content, profile,
                                       Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                       SessionRandom(42), token);
                phoneFacts(s);
                return s;
            },
            {}, nullptr, shared->resources->reader());
        session.publish(opening, *shared->content);
        session.state()->bootComplete = true;
        calls(*renderer, *shared, session, root, base, script, name);
        desktopCall(*renderer, *window, *shared, session, root, script, name, manifest.empty() ? "" : pack);
    }
    require(ran, "Unknown phone scenario");
    std::cout << "Selected phone scenarios passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
    SDL_SetMainReady();
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 6 && argc != 7)
            throw std::runtime_error("Expected fixture/data/base/font/script and optional case");
        run(argv[1], argv[2], argv[3], argv[4], argv[5], argc == 7 ? utf8(argv[6]) : "");
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
