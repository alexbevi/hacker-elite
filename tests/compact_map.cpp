// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_source.h"
#include "app/view_tooltip.h"
#include "app/compact_map.h"
#include "app/catalog_login_options.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "app/hud_header.h"
#include "ui/button_background.h"
#include "ui/remote_text.h"
#include <SDL3/SDL_main.h>
#include <iostream>
#include <map>
namespace {
constexpr std::string_view compactForm = "hacker-elite:compact-map";
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F call) {
    try {
        call();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected compact map rejection");
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
std::string utf8(const fs::path &p) {
    auto s = p.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files files;
    for (const auto &e : fs::directory_iterator(root))
        files[e.path().filename()] = {Detail::readFile(e.path(), 4 * 1024 * 1024), e.last_write_time()};
    return files;
}
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
bool same(Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; }
Rgb pixel(const Surface &image, int x, int y) {
    Uint8 r, g, b, a;
    check(SDL_ReadSurfacePixel(image.get(), x, y, &r, &g, &b, &a));
    return {r, g, b};
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         const std::optional<std::pair<ResourceVariant, fs::path>> &dataset) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite compact map", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto sharedData = [&](std::string_view variant = {}, std::string locale = "en") {
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(data),   utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font), "--locale",   locale};
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("map-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned next = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session, bool defcon = true) {
        OnboardingProfile profile{{"Map" + std::to_string(++next), "map-private-key"},
                                  {3, defcon},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create map fixture");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared.content);
        auto &m = *session.state();
        m.bootComplete = true;
        m.hosts[0].location = {100, 100};
        m.hosts[1].location = {200, 100};
        m.hosts[2].location = {200, 200};
        m.route = {"127.0.0.1", m.hosts[1].address, m.hosts[2].address};
        m.connected = true;
    };
    const auto input = [&](CompactMap &map, ButtonManager &buttons, std::string_view id, Uint32 type, std::uint32_t now,
                           bool edge = false) {
        auto b = buttons.get(id);
        require(bool(b), "Missing map control");
        SDL_Event e{};
        e.type = type;
        float x, y;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + (edge ? float(b->bounds.w) : 1.f),
                                            b->bounds.y + (edge ? float(b->bounds.h) : 1.f), &x, &y));
        if (type == SDL_EVENT_MOUSE_MOTION) {
            e.motion.windowID = SDL_GetWindowID(window.get());
            e.motion.x = x;
            e.motion.y = y;
        } else {
            e.button.windowID = SDL_GetWindowID(window.get());
            e.button.button = SDL_BUTTON_LEFT;
            e.button.x = x;
            e.button.y = y;
        }
        map.event(*renderer, e, now);
    };
    const auto draw = [&](CompactMapView &view, const CompactMap &map) {
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        check(SDL_SetRenderDrawColor(renderer.get(), 10, 20, 30, 255));
        check(SDL_RenderClear(renderer.get()));
        const SDL_Rect clip{1, 2, 3, 4};
        check(SDL_SetRenderClipRect(renderer.get(), &clip));
        check(SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_ADD));
        view.draw(map);
        SDL_BlendMode restoredBlend;
        check(SDL_GetRenderDrawBlendMode(renderer.get(), &restoredBlend));
        require(restoredBlend == SDL_BLENDMODE_ADD, "Map view lost caller blend state");
        check(SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_NONE));
        SDL_Rect after{};
        check(SDL_GetRenderClipRect(renderer.get(), &after));
        require(SDL_RenderClipEnabled(renderer.get()) && after.x == 1 && after.y == 2 && after.w == 3 && after.h == 4,
                "Map view lost caller clip");
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        Surface image(SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
        check(bool(image));
        return image;
    };
    const auto checkStrip = [&](const Surface &actual, const CatalogLoginData &shared, const Button &strip,
                                ButtonState state, bool referenceEnglish) {
        const auto bounds = strip.bounds;
        const auto &fonts = shared.assets->fonts;
        const auto &theme = shared.assets->theme;
        check(SDL_SetRenderClipRect(renderer.get(), &bounds));
        ButtonBackgrounds(*renderer, theme).button(bounds, state);
        if (referenceEnglish) {
            const auto &font = fonts.get(FontRole::Small);
            const auto width = font.layoutLegacy(strip.caption).width;
            TextRenderer(*renderer, font).drawLegacy(strip.caption,
                bounds.x + bounds.w / 2 - width / 2, bounds.y + bounds.h / 2 + 2, theme.color("DefaultText").rgb());
        } else {
            const auto caption = shared.content->catalogs().lookup(shared.locale, "hacker-elite:map.disconnect.label");
            RemoteTextPainter(*renderer, fonts, theme).draw(
                prepareRemoteText(shared.data, fonts, caption, RemoteTextStyle::Button, bounds, false));
        }
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        const Surface expected(SDL_RenderReadPixels(renderer.get(), &bounds), SDL_DestroySurface);
        check(bool(expected));
        for (int y = 0; y < bounds.h; ++y)
            for (int x = 0; x < bounds.w; ++x)
                require(same(pixel(actual, bounds.x + x, bounds.y + y), pixel(expected, x, y)),
                        "Connection strip differs from the reference button paint");
        require(same(pixel(actual, bounds.x + bounds.w / 2, bounds.y - 1), {10, 20, 30}) &&
                    same(pixel(actual, bounds.x + bounds.w / 2, bounds.y + bounds.h), {10, 20, 30}),
                "Connection strip drew outside its bounds");
    };
    if (dataset) {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session, dataset->first == ResourceVariant::WindowsLinux);
        Resources retail;
        retail.load(dataset->second, dataset->first);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        CompactMap map(*renderer, ViewSource(shared->data, *shared->content, {shared->assets->fonts, shared->assets->theme},
                                                retail, "en"), buttons, messages, session,
                       *session.state(), 1024, compactForm);
        CompactMapView view(map);
        draw(view, map);
        map.start();
        map.update(0);
        auto image = draw(view, map);
        require(same(pixel(image, 725, 3), {81, 138, 215}) && same(pixel(image, 774, 52), {255, 255, 255}),
                "Retail texture frame lost border/route marker");
        buttons.activate("worldmap_smallmap");
        require(map.takeRequest() == CompactMapAction::Expand, "Retail map expansion intent failed");
        session.state()->connected = false;
        map.update(101);
        image = draw(view, map);
        require(same(pixel(image, 800, 165), {10, 20, 30}), "Retail disconnected strip remained visible");
        check(SDL_RenderPresent(renderer.get()));
        std::cout << "Retail " << (dataset->first == ResourceVariant::WindowsLinux ? "Linux DEFCON" : "macOS ordinary")
                  << " compact texture/preparation/live frames passed with synthetic session/fonts\n";
        return;
    }
    const auto script = Detail::readFile(root / "compact_map.lua", 65536);
    const auto scenario = [&](const std::string &name, CompactMap &map, CompactMapView &view,
                              ButtonManager &buttons, SessionState &model) {
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        const auto number = [](const ScriptValue &v) { return std::get<std::int64_t>(v); };
        const auto control = [&](Args a) {
            auto button = buttons.get(std::get<std::string>(a[0]));
            require(bool(button), "Unknown map control");
            return button;
        };
        ScriptProgram suite(std::string(script.begin(), script.end()), "compact_map.lua", {
            {"tick", {Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
                model.speed = number(a[1]);
                map.update(number(a[0]));
                return {};
            }},
            {"pixel", {Integer, Integer}, Integer, [&](Args a) -> std::int64_t {
                const auto c = pixel(draw(view, map), number(a[0]), number(a[1]));
                return (c.r << 16) | (c.g << 8) | c.b;
            }},
            {"pointer", {String, String, Integer}, Nil, [&](Args a) -> ScriptValue {
                static const std::map<std::string, Uint32> types{
                    {"move", SDL_EVENT_MOUSE_MOTION}, {"down", SDL_EVENT_MOUSE_BUTTON_DOWN}, {"up", SDL_EVENT_MOUSE_BUTTON_UP}};
                input(map, buttons, control(a)->id(), types.at(std::get<std::string>(a[1])), number(a[2]));
                return {};
            }},
            {"current", {String}, Boolean, [&](Args a) { return buttons.getCurrentButton() == control(a); }},
            {"caption", {String}, String, [&](Args a) { return control(a)->caption; }},
            {"tooltip", {}, String, [&](Args) { return buttons.tooltip(); }},
            {"state", {String}, String, [&](Args a) -> std::string {
                const auto state = buttons.state(control(a));
                if (state == ButtonState::Pressed) return "pressed";
                if (state == ButtonState::Highlighted) return "highlighted";
                return "normal";
            }},
            {"request", {}, String, [&](Args) -> std::string {
                const auto action = map.takeRequest();
                if (!action) return {};
                return *action == CompactMapAction::Expand ? "expand" : "disconnect";
            }},
            {"connected", {}, Boolean, [&](Args) { return model.connected; }},
            {"disconnect", {}, Nil, [&](Args) -> ScriptValue {
                model.connected = false;
                return {};
            }},
            {"remove_hop", {}, Nil, [&](Args) -> ScriptValue {
                require(model.route.size() > 1, "Cannot remove gateway");
                model.route.pop_back();
                return {};
            }}
        });
        const std::array<ScriptValue, 1> args{model.profile.gateway.defcon};
        std::get<std::monostate>(suite.invoke(name, args));
        if (auto error = map.takeError()) throw std::runtime_error(*error);
    };
    for (bool defcon : {true, false}) {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session, defcon);
        auto &m = *session.state();
        auto initial = m;
        initial.connected = false;
        const auto files = snapshot(root / "active");
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en",
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        CompactMap map(*renderer, ViewSource(*shared, *shared->content), buttons, messages, session,
                       initial, 1024, compactForm);
        HudHeader header(*renderer, *shared, buttons, messages, [](unsigned) {}, sessionHudHeader(initial));
        CompactMapView view(map);
        const Rgb imageColor = defcon ? Rgb{70, 90, 110} : Rgb{20, 40, 60};
        auto image = draw(view, map);
        require(same(pixel(image, 900, 100), imageColor) && same(pixel(image, 782, 52), imageColor),
                "Preparation used live route or wrong/blended variant");
        buttons.activate("worldmap_smallmap");
        require(!map.takeRequest(), "Prepared map acted before publication/start");
        map.start();
        map.update(0);
        image = draw(view, map);
        require(same(pixel(image, 782, 52), {255, 255, 255}) && same(pixel(image, 782, 53), {255, 255, 255}) &&
                    same(pixel(image, 783, 52), imageColor),
                "Horizontal stipple/width differs");
        require(same(pixel(image, 824, 58), {255, 255, 255}) && same(pixel(image, 825, 58), {255, 255, 255}) &&
                    same(pixel(image, 824, 59), imageColor),
                "Strip phase did not carry across steep segment");
        require(same(pixel(image, 725, 3), {81, 138, 215}) && same(pixel(image, 1020, 159), {81, 138, 215}) &&
                    same(pixel(image, 1021, 159), {10, 20, 30}),
                "Map border extent differs");
        scenario("timing", map, view, buttons, m);
        input(map, buttons, "worldmap_smallmap", SDL_EVENT_MOUSE_MOTION, 5200);
        require(buttons.tooltip() == "Global Communications" &&
                    buttons.getCurrentButton() == buttons.get("worldmap_smallmap"),
                "Map hover lost catalog tooltip or current identity");
        input(map, buttons, "worldmap_smallmap", SDL_EVENT_MOUSE_BUTTON_DOWN, 5201);
        image = draw(view, map);
        require(same(pixel(image, 725, 3), {102, 102, 204}), "Physical press did not change border");
        input(map, buttons, "worldmap_smallmap", SDL_EVENT_MOUSE_BUTTON_UP, 5202, true);
        require(map.takeRequest() == CompactMapAction::Expand && !map.takeRequest(),
                "Inclusive map edge did not emit one-shot expansion");
        input(map, buttons, "worldmap_toprightclick", SDL_EVENT_MOUSE_BUTTON_UP, 5203);
        SessionRandom random(m.randomSeed);
        random.draw(0, 10);
        m.randomSeed = random.state();
        require(map.takeRequest() == CompactMapAction::Expand, "RNG advancement invalidated map lifetime");
        if (!defcon) {
            const auto strip = buttons.get("worldmap_connect");
            checkStrip(draw(view, map), *shared, *strip, ButtonState::Normal, true);
            buttons.highlight(strip);
            checkStrip(draw(view, map), *shared, *strip, ButtonState::Highlighted, true);
            buttons.press(strip);
            checkStrip(draw(view, map), *shared, *strip, ButtonState::Pressed, true);
        }
        scenario("connected", map, view, buttons, m);
        image = draw(view, map);
        require(same(pixel(image, 783, 52), imageColor), "Disconnected map painted planned hops");
        buttons.highlight(buttons.get("hud_date"));
        m.hosts[0].location = {0, 0};
        image = draw(view, map);
        require(same(pixel(image, 724, 2), {255, 255, 255}) && same(pixel(image, 725, 3), {81, 138, 215}),
                "Marker was image-clipped or border did not draw last");
        messages.show(shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.title"),
                      shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.body"), 5300);
        auto dialog = buttons.get("msgbox_title");
        buttons.activate("worldmap_smallmap");
        require(!map.takeRequest(), "Map bypassed modal");
        map.cancel();
        require(buttons.get("msgbox_title") == dialog && buttons.get("hud_date") && !buttons.get("worldmap_smallmap"),
                "Map teardown removed shared header/dialog");
        auto replacement = buttons.add("worldmap_smallmap", {0, 0, 1, 1});
        map.cancel();
        require(buttons.contains(replacement), "Map teardown removed replacement");
        require(snapshot(root / "active") == files, "Map interaction wrote profiles/session files");
    }
    {
        auto shared = sharedData("alternate");
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en",
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        const auto invalid = ContentSet::load({base, root / "map-invalid"}, &shared->data);
        {
            CompactMap map(*renderer, ViewSource(*shared, invalid), buttons, messages, session,
                           *session.state(), 1024, compactForm);
            map.start();
            session.state()->connected = false;
            buttons.activate("panel");
            require(map.takeError() && messages.visible() && !map.takeRequest(), "Offline disconnect was accepted");
        }
        require(buttons.drawing().empty() && !messages.visible(), "Failed view leaked map controls or dialog");
        session.state()->connected = true;
        CompactMap map(*renderer, ViewSource(*shared, *shared->content), buttons, messages, session,
                       *session.state(), 1024, compactForm);
        CompactMapView view(map);
        map.start();
        scenario("replacement", map, view, buttons, *session.state());
    }
    for (const auto locale : {"fr", "de"}) {
        const bool french = std::string_view(locale) == "fr";
        auto shared = sharedData(french ? "french" : "", locale);
        const auto defaults = ContentSet::load({base}, &shared->data);
        require(shared->content->sha256() == defaults.sha256(), "Map catalogs changed gameplay identity");
        if (french)
            fs::remove_all(root / "map-french");
        GameSession session;
        prepare(*shared, session);
        const auto files = snapshot(root / "active");
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, locale,
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), false);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, locale,
                            1024, 768);
        const auto token = std::make_shared<std::atomic_bool>(false);
        CompactMap map(*renderer, ViewSource(shared->data, *shared->content, {shared->assets->fonts, shared->assets->theme},
                                                *shared->resources, locale, true), buttons, messages, session,
                       *session.state(), 1024, compactForm, token);
        CompactMapView view(map);
        map.start();
        require(buttons.get("worldmap_connect")->caption == (french ? "Déconnecter" : "Disconnect"),
                "Map caption ignored the frozen catalog");
        input(map, buttons, "worldmap_smallmap", SDL_EVENT_MOUSE_MOTION, 0);
        require(buttons.tooltip() == (french ? "Agrandir la carte" : "Global Communications"),
                "Map hover ignored the frozen catalog");
        map.update(100);
        map.update(101);
        map.update(202);
        auto image = draw(view, map);
        checkStrip(image, *shared, *buttons.get("worldmap_connect"), ButtonState::Normal, false);
        require(same(pixel(image, 783, 52), {255, 255, 255}) &&
                    !same(pixel(image, 782, 52), {255, 255, 255}),
                "Translation changed fixed stipple pacing");
        input(map, buttons, "worldmap_smallmap", SDL_EVENT_MOUSE_BUTTON_UP, 203);
        input(map, buttons, "worldmap_connect", SDL_EVENT_MOUSE_BUTTON_UP, 204);
        require(map.takeRequest() == CompactMapAction::Expand, "Pending expansion was redirected or overwritten");
        input(map, buttons, "worldmap_connect", SDL_EVENT_MOUSE_BUTTON_UP, 205);
        require(map.takeRequest() == CompactMapAction::Disconnect && session.state()->connected,
                "Translated disconnect changed intent or session state");
        session.state()->connected = false;
        map.update(206);
        input(map, buttons, "worldmap_connect", SDL_EVENT_MOUSE_BUTTON_UP, 207);
        require(!map.takeRequest() && buttons.get("worldmap_connect")->caption.empty(),
                "Translated inactive strip remained actionable");
        input(map, buttons, "worldmap_toprightclick", SDL_EVENT_MOUSE_BUTTON_UP, 208);
        token->store(true);
        require(!map.takeRequest(), "Cancellation delivered a translated map request");
        map.cancel();
        require(snapshot(root / "active") == files, "Translated map wrote storage");
    }
    for (const auto variant : {"retired-feature", "retired-target"})
        rejects([&] { auto ignored = sharedData(variant); });
    for (const auto variant : {"bad-label", "bad-map-tip", "bad-disconnect-tip"}) {
        auto shared = sharedData(variant);
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en",
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), false);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        const auto retained = buttons.add("retained", {0, 0, 1, 1});
        rejects([&] {
            CompactMap map(*renderer, ViewSource(shared->data, *shared->content, {shared->assets->fonts, shared->assets->theme},
                                                    *shared->resources, "en", true), buttons, messages, session,
                           *session.state(), 1024, compactForm);
        });
        require(buttons.drawing().size() == 1 && buttons.contains(retained) && !messages.visible(),
                "Failed map text preparation published controls or changed the shared dialog");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        rejects([&] {
            CompactMap map(*renderer, ViewSource(*shared, *shared->content), buttons, messages, session,
                           *session.state(), 1024, "hacker-elite:gateway-layout");
        });
        require(buttons.drawing().empty(), "Incompatible snapshot left map controls");
        auto duplicate = buttons.add("worldmap_connect", {0, 0, 1, 1});
        rejects([&] {
            CompactMap map(*renderer, ViewSource(*shared, *shared->content), buttons, messages, session,
                           *session.state(), 1024, compactForm);
        });
        require(buttons.contains(duplicate) && buttons.drawing().size() == 1,
                "Duplicate map changed existing controls");
        buttons.remove(duplicate);
        const auto image = root / "graphics/worldmapsmall_defcon.tif", parked = root / "parked-map.tif";
        fs::rename(image, parked);
        rejects([&] {
            CompactMap map(*renderer, ViewSource(*shared, *shared->content), buttons, messages, session,
                           *session.state(), 1024, compactForm);
        });
        require(buttons.drawing().empty(), "Missing selected image left controls or fell back");
        fs::rename(parked, image);
        auto token = std::make_shared<std::atomic_bool>(false);
        CompactMap map(*renderer, ViewSource(*shared, *shared->content), buttons, messages, session,
                       *session.state(), 640, compactForm, token);
        CompactMapView view(map);
        map.start();
        const auto b = buttons.get("worldmap_smallmap")->bounds;
        require(b.x == 452 && b.w == 185 && b.h == 98, "Alternate viewport geometry differs");
        map.update(UINT32_MAX - 50);
        map.update(49);
        auto wrapped = draw(view, map);
        require(same(pixel(wrapped, 491, 34), {255, 255, 255}), "Wrapped equality advanced stipple");
        map.update(50);
        wrapped = draw(view, map);
        require(same(pixel(wrapped, 492, 34), {255, 255, 255}) && same(pixel(wrapped, 491, 34), {70, 90, 110}),
                "Wrapped strict threshold failed to advance");
        session.state()->connected = false;
        session.state()->route = {"127.0.0.1"};
        input(map, buttons, "worldmap_smallmap", SDL_EVENT_MOUSE_BUTTON_UP, 51);
        token->store(true);
        require(!map.takeRequest(), "Cancelled map delivered pending action");
        map.cancel();
        CompactMap current(*renderer, ViewSource(*shared, *shared->content), buttons, messages, session,
                       *session.state(), 640, compactForm);
        CompactMapView currentView(current);
        current.start();
        buttons.activate("worldmap_smallmap");
        auto reopening =
            prepareSession(*shared->sessions, *shared->content, session.state()->profile,
                           [](ScriptCancellation) -> SessionState { throw std::runtime_error("Unexpected creation"); });
        const auto cancelled = std::make_shared<std::atomic_bool>(true);
        rejects([&] { session.publish(reopening, *shared->content, cancelled); });
        require(current.takeRequest() == CompactMapAction::Expand,
                "Cancelled publication invalidated live map context");
        buttons.activate("worldmap_smallmap");
        session.publish(reopening, *shared->content);
        require(!current.takeRequest(), "New publication delivered old map action with identical route");
        auto retired = draw(currentView, current);
        require(same(pixel(retired, 500, 50), {10, 20, 30}), "Old map fell back to candidate after replacement");
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "Compact variants, markers, route stipple, publication, pack actions and ownership passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5 && argc != 7)
            return 2;
        const auto path = [](const char *x) {
            std::string_view s(x);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        std::optional<std::pair<ResourceVariant, fs::path>> dataset;
        if (argc == 7) {
            const std::string_view variant(argv[5]);
            if (variant != "windows-linux" && variant != "macos")
                return 2;
            dataset =
                std::pair{variant == "macos" ? ResourceVariant::MacOS : ResourceVariant::WindowsLinux, path(argv[6])};
        }
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), dataset);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
