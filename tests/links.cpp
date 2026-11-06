// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/links.h"
#include <algorithm>
#include "app/catalog_login_options.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "ui/hud_header.h"
#include <SDL3/SDL_main.h>
#include <iostream>
#include <map>
namespace {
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
    throw std::runtime_error("Expected Links rejection");
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
std::string utf8(const fs::path &p) {
    const auto s = p.u8string();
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
Rgb pixel(const Surface &image, int x, int y) {
    Uint8 r, g, b, a;
    check(SDL_ReadSurfacePixel(image.get(), x, y, &r, &g, &b, &a));
    return {r, g, b};
}
bool same(Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; }
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font, bool filterOnly) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite Links", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto sharedData = [&](std::string_view variant = {}, std::string locale = "en") {
        const auto selectedBase = variant == "native-names" ? root / "native-names" : base;
        std::vector<std::string> args{"test",       "--login",          "macos",      utf8(root),
                                      utf8(data),   utf8(selectedBase), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font),         "--locale",   locale};
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        if (!variant.empty() && variant != "native-names")
            shared->content = std::make_unique<const ContentSet>(ContentSet::load(
                {base, root / (variant == "names" ? "names" : "links-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned next = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Links" + std::to_string(++next), "links-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create Links fixture");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared.content);
        session.state()->bootComplete = true;
    };
    const auto input = [&](Links &links, ButtonManager &buttons, std::string_view id, Uint32 type, std::uint32_t now) {
        auto b = buttons.get(id);
        require(bool(b), "Missing Links control");
        SDL_Event e{};
        e.type = type;
        float x, y;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &x, &y));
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
        links.event(e, now);
    };
    Theme theme;
    theme.load("NAME: Links fixture\nAUTHOR: Hacker Elite\nCOMMENT: Original fixture\nBackground 0.1 0.2 "
               "0.3\nDefaultText 1 1 1\nDarkPanelA 0.2 0.3 0.4\nDarkPanelB 0.4 0.5 0.6\nPanelHighlightBorder 1 0 1\n");
    const auto draw = [&](LinksView &view, const Links &links) {
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        check(SDL_SetRenderDrawColor(renderer.get(), 10, 20, 30, 255));
        check(SDL_RenderClear(renderer.get()));
        const SDL_Rect old{1, 2, 3, 4};
        check(SDL_SetRenderClipRect(renderer.get(), &old));
        check(SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_ADD));
        view.draw(links);
        SDL_Rect after{};
        check(SDL_GetRenderClipRect(renderer.get(), &after));
        SDL_BlendMode blend;
        check(SDL_GetRenderDrawBlendMode(renderer.get(), &blend));
        require(SDL_RenderClipEnabled(renderer.get()) && after.x == 1 && after.y == 2 && after.w == 3 && after.h == 4 &&
                    blend == SDL_BLENDMODE_ADD,
                "Links lost clip/blend state");
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        check(SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_NONE));
        Surface image(SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
        check(bool(image));
        return image;
    };

    if (filterOnly) {
        const auto fill = [](SessionState &model) {
            const auto seed = *model.findHost("128.185.0.4");
            while (model.links.size() < 42) {
                auto host = seed;
                host.address = "filter-" + std::to_string(model.links.size());
                model.links.push_back(host.address);
                model.hosts.push_back(std::move(host));
            }
        };
        const auto key = [&](Links &links, SDL_Keycode value) {
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.windowID = SDL_GetWindowID(window.get());
            event.key.key = value;
            links.event(event, 100);
        };
        const auto type = [&](Links &links, const std::string &value) {
            SDL_Event event{};
            event.type = SDL_EVENT_TEXT_INPUT;
            event.text.windowID = SDL_GetWindowID(window.get());
            event.text.text = value.c_str();
            check(SDL_PushEvent(&event));
            while (SDL_PollEvent(&event))
                if (event.type == SDL_EVENT_TEXT_INPUT)
                    links.event(event, 100);
        };
        const auto edit = [&](Links &links, ButtonManager &buttons, const std::string &value) {
            buttons.highlight(buttons.get("linksscreen_filtertext"));
            key(links, SDLK_ESCAPE);
            if (!value.empty())
                type(links, value);
            require(buttons.get("linksscreen_filtertext")->caption == value, "Filter editor rejected fixture text");
        };
        const auto first = [](ButtonManager &buttons) { return buttons.get("linksscreen_link 0")->caption; };
        {
            auto shared = sharedData();
            GameSession session;
            prepare(*shared, session);
            auto &model = *session.state();
            fill(model);
            model.validate(*shared->content);
            const auto files = snapshot(root / "active");
            auto policy = shared->content->activate("org.hackerelite.base:desktop.links");
            const auto matches = [&](std::string name, std::string pattern) {
                const std::array<ScriptValue, 2> args{std::move(name), std::move(pattern)};
                return std::get<bool>(policy->invoke("matches", args));
            };
            require(matches("Computer NAME", "nAmE") && !matches("Computer NAME", "Comp.*") &&
                        matches("Literal[.]", "[.]") && !matches("Literal[.]", ".*") &&
                        !matches("\xc3\x89NAME", "\xc3\xa9name") && matches(std::string(70, 'X') + "Needle", "needle"),
                    "Default Lua is not an ASCII-folded literal full-name predicate");
            ButtonManager buttons;
            buttons.enableTooltips(shared->data, shared->assets->fonts, "en", 768, true);
            MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024,
                                768);
            Links links(*renderer, theme, shared->data, *shared->content, "en", shared->assets->fonts, buttons,
                        messages, session, model, *shared->resources, 768);
            LinksView view(*renderer, shared->assets->fonts, theme, links);
            links.start();
            require(buttons.get("linksscreen_filter")->bounds.y == 645 &&
                        buttons.get("linksscreen_filtertext")->bounds.w == 510 &&
                        buttons.get("linksscreen_iptitle")->caption == "IP Address",
                    "Long Links geometry/catalog differs");
            auto frame = draw(view, links);
            require(same(pixel(frame, 155, 645), {255, 255, 255}), "Unfocused filter field lost its white border");
            for (unsigned i = 0; i < 4; ++i)
                input(links, buttons, "scrolldown linksscreen_scroll", SDL_EVENT_MOUSE_BUTTON_UP, i);
            input(links, buttons, "scrollbar linksscreen_scroll", SDL_EVENT_MOUSE_BUTTON_DOWN, 5);
            const auto outside = [&](Uint32 kind, float logicalY) {
                SDL_Event event{};
                event.type = kind;
                float x, y;
                check(SDL_RenderCoordinatesToWindow(renderer.get(), 651, logicalY, &x, &y));
                if (kind == SDL_EVENT_MOUSE_MOTION) {
                    event.motion.windowID = SDL_GetWindowID(window.get());
                    event.motion.x = x;
                    event.motion.y = y;
                } else {
                    event.button.windowID = SDL_GetWindowID(window.get());
                    event.button.button = SDL_BUTTON_LEFT;
                    event.button.x = x;
                    event.button.y = y;
                }
                links.event(event, 6);
            };
            outside(SDL_EVENT_MOUSE_MOTION, 900);
            require(first(buttons) == model.links[9], "Links did not observe a scrollbar drag outside the track");
            outside(SDL_EVENT_MOUSE_BUTTON_UP, 900);
            outside(SDL_EVENT_MOUSE_MOTION, 160);
            require(first(buttons) == model.links[9], "Links did not end its grab before release dispatch");
            for (unsigned i = 0; i < 5; ++i)
                buttons.activate("scrollup linksscreen_scroll");
            require(first(buttons) == model.links[4], "Long list did not scroll to its saved row");
            auto before = draw(view, links);
            key(links, SDLK_RETURN);
            auto after = draw(view, links);
            require(first(buttons) == model.links[0], "Empty filter did not reset row offset without focus");
            for (int y = 145; y < 640; ++y)
                for (int x = 650; x < 665; ++x)
                    require(same(pixel(before, x, y), pixel(after, x, y)),
                            "Valid thumb index changed during filter reset");
            const auto secondBefore = buttons.get("linksscreen_link 1")->caption;
            edit(links, buttons, "tEsT");
            require(messages.show(
                        shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"),
                        shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), 100),
                    "Cannot prepare modal input fixture");
            SDL_Event focus{};
            focus.type = SDL_EVENT_WINDOW_FOCUS_LOST;
            focus.window.windowID = SDL_GetWindowID(window.get());
            links.event(focus, 100);
            require(!SDL_TextInputActive(window.get()), "Modal Links ignored window focus loss");
            type(links, "ignored");
            messages.close();
            focus.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
            links.event(focus, 101);
            require(buttons.get("linksscreen_filtertext")->caption == "tEsT",
                    "Modal input changed the pending pattern");
            require(first(buttons) == model.links[0] && buttons.get("linksscreen_link 1")->caption == secondBefore,
                    "Typing applied the filter before its trigger");
            key(links, SDLK_RETURN);
            std::vector<std::string> selected;
            for (const auto &address : model.links)
                if (model.findHost(address)->name.key == "org.hackerelite.base:session.host.test")
                    selected.push_back(address);
            require(selected.size() > 33 && first(buttons) == selected.front(),
                    "Filter lost name folding or full-list order");
            buttons.activate("scrolldown linksscreen_scroll");
            require(first(buttons) == selected[5], "Filtering reset a still-valid scrollbar index");
            auto expected = model;
            const auto removed = selected[5];
            std::erase(expected.links, removed);
            buttons.activate("linksscreen_deletelink 0");
            require(encodeSessionRecord(model, *shared->content) == encodeSessionRecord(expected, *shared->content),
                    "Filtered deletion changed the wrong saved address or unrelated state");
            std::erase(selected, removed);
            require(first(buttons) == selected[5], "Deletion did not restore old row offset after thumb clamp");
            buttons.activate("scrollup linksscreen_scroll");
            require(first(buttons) == selected[3], "Deletion conflated restored row offset with clamped thumb index");
            buttons.activate("linksscreen_link 0");
            auto request = links.takeRequest();
            const auto found = std::ranges::find(model.links, selected[3]);
            require(request && request->address == selected[3] &&
                        request->index == std::size_t(found - model.links.begin()),
                    "Filtered quick-connect used a visible index as its saved index");
            const auto display = model.findHost(selected[3])->display;
            buttons.activate("linksscreen_showlink 0");
            require(model.findHost(selected[3])->display == (display + 1) % 3,
                    "Filtered display action targeted another host");
            edit(links, buttons, "InterNIC");
            buttons.activate("linksscreen_filter");
            const auto protectedState = encodeSessionRecord(model, *shared->content);
            buttons.activate("linksscreen_deletelink 0");
            require(first(buttons) == "458.615.48.651" &&
                        encodeSessionRecord(model, *shared->content) == protectedState,
                    "Filtered InterNIC row bypassed selected protection");
            for (const auto pattern : {"filter-35", "Uplink.*"}) {
                edit(links, buttons, pattern);
                key(links, SDLK_RETURN);
                require(first(buttons).empty(), "Filter matched an address or expanded wildcards");
            }
            edit(links, buttons, "A\u0301");
            key(links, SDLK_BACKSPACE);
            require(buttons.get("linksscreen_filtertext")->caption.empty(), "Filter backspace split a grapheme");
            key(links, SDLK_RETURN);
            require(first(buttons) == model.links.front(), "Empty edited filter did not restore the full list");
            edit(links, buttons, "test");
            key(links, SDLK_RETURN);
            while (model.links.size() > 32)
                buttons.activate("linksscreen_deletelink 0");
            require(buttons.get("linksscreen_filter") && buttons.editable("linksscreen_filtertext") &&
                        buttons.get("linksscreen_iptitle"),
                    "Shrinking below threshold destroyed established controls");
            require(snapshot(root / "active") == files, "Filtering/scrolling/deletion implicitly saved");
            shared->sessions->save(model, *shared->content);
            const auto restored = shared->sessions->load(model.profile, *shared->content);
            require(restored && restored->state.links == model.links && restored->state.links.size() == 32,
                    "Filtered viewport replaced the full persisted saved list");
            links.cancel();
            require(!SDL_TextInputActive(window.get()) && !buttons.editable("linksscreen_filtertext") &&
                        !buttons.get("linksscreen_filter") && !buttons.get("scrolldown linksscreen_scroll"),
                    "Long Links teardown retained input/scroll registrations");
        }
        for (const auto variant :
             {"filter-silent", "filter-custom", "filter-after", "filter-duplicate", "filter-wrong", "filter-budget",
              "match-wrong", "match-host", "match-budget", "filter-row-host", "full-names", "native-names", "pseudo"}) {
            const bool pseudo = variant == std::string_view("pseudo");
            const auto language = pseudo ? "en-xa" : "en";
            auto shared = sharedData(pseudo ? "" : variant, language);
            GameSession session;
            prepare(*shared, session);
            fill(*session.state());
            ButtonManager buttons;
            MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), language,
                                1024, 768);
            Links links(*renderer, theme, shared->data, *shared->content, language, shared->assets->fonts, buttons,
                        messages, session, *session.state(), *shared->resources, 768);
            links.start();
            const auto original = first(buttons);
            const auto state = encodeSessionRecord(*session.state(), *shared->content);
            const bool fullName =
                variant == std::string_view("full-names") || variant == std::string_view("native-names");
            edit(links, buttons, pseudo ? "é" : fullName ? "needle" : "ignored");
            key(links, SDLK_RETURN);
            if (variant == std::string_view("filter-silent"))
                require(first(buttons) == original && !messages.visible(), "Silent filter ran a default fallback");
            else if (variant == std::string_view("filter-custom")) {
                require(first(buttons) == session.state()->account.bank &&
                            buttons.get("linksscreen_link 1")->caption.empty(),
                        "Replacement predicate was bypassed");
                buttons.activate("linksscreen_link 0");
                const auto request = links.takeRequest();
                require(request && request->address == session.state()->account.bank &&
                            request->index == std::size_t(std::ranges::find(session.state()->links, request->address) -
                                                          session.state()->links.begin()),
                        "Custom predicate lost the saved-index mapping");
            } else if (pseudo) {
                LinksView view(*renderer, shared->assets->fonts, theme, links);
                draw(view, links);
                require(buttons.get("linksscreen_filter")->caption ==
                                shared->content->catalogs()
                                    .lookup(language, "org.hackerelite.base:links.filter.label")
                                    .message.text &&
                            buttons.get("linksscreen_filter")->caption != "Filter",
                        "Long localized Links bypassed its catalogs or failed Unicode rendering");
            } else if (fullName) {
                const auto baseSelection = ContentSet::load({base}, &shared->data);
                require(shared->content->sha256() == baseSelection.sha256() && first(buttons) == "128.185.0.4",
                        "Full-name translation changed gameplay identity or filter used the 63-byte caption");
            } else {
                require(first(buttons) == original && links.takeError() && !links.takeError() && messages.visible(),
                        "Failed filter committed rows or lost its one-shot error");
                messages.close();
                key(links, SDLK_RETURN);
                require(first(buttons) == original && !messages.visible(), "Failed filter retried or fell back");
            }
            require(state == encodeSessionRecord(*session.state(), *shared->content), "Filtering mutated the session");
            links.cancel();
            require(!SDL_TextInputActive(window.get()) && buttons.drawing().empty(),
                    "Custom filter teardown leaked input");
        }
        std::cout << "Live Links filter/scroll order, row identity, selected providers and persistence passed\n";
        return;
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        auto candidate = model;
        candidate.links.erase(candidate.links.begin());
        const auto files = snapshot(root / "active");
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en", 768, true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        Links links(*renderer, theme, shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages,
                    session, candidate, *shared->resources, 768);
        HudHeader header(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, session,
                         candidate, *shared->resources);
        LinksView view(*renderer, shared->assets->fonts, theme, links);
        require(buttons.get("linksscreen_link 0")->caption == candidate.links[0] &&
                    buttons.get("linksscreen_link 32") && !buttons.get("linksscreen_link 33") &&
                    !buttons.get("linksscreen_filter") && !buttons.get("linksscreen_iptitle"),
                "Prepared list/slot count or threshold controls differ");
        auto b = buttons.get("linksscreen_link 0");
        require(b->bounds.x == 30 && b->bounds.y == 145 && b->bounds.w == 600 && b->bounds.h == 14 &&
                    buttons.get("linksscreen_showlink 0")->bounds.x == 634,
                "Native initial Links geometry differs");
        draw(view, links);
        buttons.activate("linksscreen_deletelink 0");
        require(model.links.size() == 5 && !links.takeRequest(), "Prepared Links acted before start");
        links.start();
        links.update(0);
        auto normal = draw(view, links);
        require(same(pixel(normal, 31, 146), {98, 123, 149}) && same(pixel(normal, 31, 161), {55, 81, 106}),
                "Alternating row gradients differ");
        require(buttons.get("linksscreen_link 0")->caption == model.links[0], "Started Links did not bind live list");
        input(links, buttons, "linksscreen_link 0", SDL_EVENT_MOUSE_MOTION, 1);
        require(buttons.tooltip() == "Connect to this computer" &&
                    buttons.getCurrentButton() == buttons.get("linksscreen_link 0"),
                "Row hover lost catalog tooltip or current identity");
        auto image = draw(view, links);
        require(same(pixel(image, 30, 145), {255, 0, 255}), "Hovered row lost highlight border");
        input(links, buttons, "linksscreen_link 0", SDL_EVENT_MOUSE_BUTTON_DOWN, 2);
        image = draw(view, links);
        require(!same(pixel(image, 30, 145), {255, 0, 255}), "Pressed row retained hover border");
        input(links, buttons, "linksscreen_link 0", SDL_EVENT_MOUSE_BUTTON_UP, 3);
        SessionRandom random(model.randomSeed);
        random.draw(0, 10);
        model.randomSeed = random.state();
        auto request = links.takeRequest();
        require(request && request->index == 0 && request->address == model.links[0] && !links.takeRequest() &&
                    !model.connected,
                "Quick-connect intent mutated connection or lost RNG-safe lifetime");
        buttons.highlight(buttons.get("hud_date"));
        input(links, buttons, "linksscreen_link 0", SDL_EVENT_MOUSE_BUTTON_DOWN, 4);
        image = draw(view, links);
        require(!same(pixel(image, 30, 145), {255, 0, 255}), "Pressed-only row incorrectly drew hover border");
        input(links, buttons, "linksscreen_link 32", SDL_EVENT_MOUSE_MOTION, 5);
        input(links, buttons, "linksscreen_link 32", SDL_EVENT_MOUSE_BUTTON_DOWN, 6);
        require(buttons.state(buttons.get("linksscreen_link 32")) == ButtonState::Normal,
                "Absent row accepted pointer feedback");
        input(links, buttons, "linksscreen_deletelink 32", SDL_EVENT_MOUSE_MOTION, 7);
        input(links, buttons, "linksscreen_deletelink 32", SDL_EVENT_MOUSE_BUTTON_DOWN, 8);
        require(buttons.state(buttons.get("linksscreen_deletelink 32")) == ButtonState::Pressed,
                "Reserved delete slot lost ordinary press");
        input(links, buttons, "linksscreen_deletelink 32", SDL_EVENT_MOUSE_BUTTON_UP, 9);
        require(model.links.size() == 5, "Reserved delete slot removed data");
        const auto address = model.links[0];
        const auto find = [&]() -> SessionHost & {
            return *std::find_if(model.hosts.begin(), model.hosts.end(),
                                 [&](const auto &h) { return h.address == address; });
        };
        for (unsigned value = 0; value < 3; ++value) {
            find().display = value;
            links.update(10 + value);
            buttons.highlight(buttons.get("hud_date"));
            image = draw(view, links);
            const Rgb expected = value == 0 ? theme.color("Background").rgb()
                                            : Rgb{static_cast<std::uint8_t>(value == 1 ? 100 : 170), 40, 50};
            require(same(pixel(image, 635, 146), expected), "Display state selected the wrong/visible icon");
        }
        find().display = 0;
        links.update(20);
        for (unsigned value = 1; value <= 3; ++value) {
            auto expected = model;
            auto host = std::find_if(expected.hosts.begin(), expected.hosts.end(),
                                     [&](const auto &h) { return h.address == address; });
            host->display = value % 3;
            input(links, buttons, "linksscreen_showlink 0", SDL_EVENT_MOUSE_BUTTON_UP, 20 + value);
            require(encodeSessionRecord(model, *shared->content) == encodeSessionRecord(expected, *shared->content),
                    "Display cycle changed unrelated state");
            require(buttons.tooltip() == shared->content->catalogs()
                                             .lookup("en", std::string("org.hackerelite.base:links.display.") +
                                                               (value % 3 == 0   ? "hidden"
                                                                : value % 3 == 1 ? "normal"
                                                                                 : "coloured") +
                                                               ".tooltip")
                                             .message.text,
                    "Display tooltip was not updated immediately");
        }
        auto expanded = buttons.add("worldmap_largemap", {0, 0, 1, 1});
        buttons.activate("linksscreen_deletelink 0");
        buttons.activate("linksscreen_showlink 0");
        buttons.activate("linksscreen_link 0");
        require(model.links.size() == 5 && find().display == 0 && !links.takeRequest(),
                "Expanded map did not guard Links actions");
        buttons.remove(expanded);
        buttons.activate("linksscreen_deletelink 3");
        require(model.links[3] == "458.615.48.651", "Default provider deleted protected InterNIC");
        auto expected = model;
        expected.links.erase(expected.links.begin());
        buttons.activate("linksscreen_deletelink 0");
        require(encodeSessionRecord(model, *shared->content) == encodeSessionRecord(expected, *shared->content) &&
                    buttons.get("linksscreen_link 0")->caption == model.links[0] &&
                    buttons.get("linksscreen_link 4")->caption.empty(),
                "Delete did not preserve host/routes/codes or reflow rows");
        image = draw(view, links);
        require(same(pixel(image, 20, 206), theme.color("Background").rgb()), "Absent icon was not cleared");
        buttons.activate("linksscreen_link 0");
        std::swap(model.links[0], model.links[1]);
        require(!links.takeRequest(), "Reordered list delivered stale quick-connect");
        const auto protectedState = encodeSessionRecord(model, *shared->content);
        buttons.activate("linksscreen_deletelink 0");
        require(encodeSessionRecord(model, *shared->content) == protectedState, "Stale row removed a different host");
        links.update(30);
        require(snapshot(root / "active") == files, "Links actions implicitly saved profiles");
        // Explicit storage round-trip proves the existing schema carries these mutations.
        shared->sessions->save(model, *shared->content);
        const auto restored = shared->sessions->load(model.profile, *shared->content);
        require(restored && encodeSessionRecord(restored->state, *shared->content) ==
                                encodeSessionRecord(model, *shared->content),
                "Existing save schema lost Links mutations");
        messages.show(shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"),
                      shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), 40);
        auto title = buttons.get("msgbox_title");
        buttons.activate("linksscreen_deletelink 0");
        require(encodeSessionRecord(model, *shared->content) == encodeSessionRecord(restored->state, *shared->content),
                "Links bypassed shared modal");
        links.cancel();
        require(buttons.get("msgbox_title") == title && buttons.get("hud_date") && !buttons.get("linksscreen_link 0"),
                "Links teardown removed sibling controls/dialog");
        auto replacement = buttons.add("linksscreen_link 0", {0, 0, 1, 1});
        links.cancel();
        require(buttons.contains(replacement), "Links removed replacement registration");
    }
    for (const auto variant : {"silent", "redirect", "remove-protected", "custom", "duplicate", "wrong", "after",
                               "negative", "large", "budget", "foreign"}) {
        auto shared = sharedData(variant, "en-xa");
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en-xa", 768, false);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en-xa", 1024,
                            768);
        auto token = std::make_shared<std::atomic_bool>(false);
        Links links(*renderer, theme, shared->data, *shared->content, "en-xa", shared->assets->fonts, buttons, messages,
                    session, *session.state(), *shared->resources, 768, false, token);
        LinksView view(*renderer, shared->assets->fonts, theme, links);
        links.start();
        const auto files = snapshot(root / "active");
        const auto before = encodeSessionRecord(*session.state(), *shared->content);
        const std::string name = variant;
        buttons.activate(name == "remove-protected" ? "linksscreen_deletelink 3" : "linksscreen_link 0");
        if (name == "silent")
            require(!links.takeRequest() && before == encodeSessionRecord(*session.state(), *shared->content),
                    "Silent provider fell back");
        else if (name == "redirect")
            require(!links.takeRequest() && session.state()->findHost(session.state()->links[0])->display == 2,
                    "Selected redirect used default connect");
        else if (name == "remove-protected")
            require(session.state()->links.size() == 4 &&
                        std::find(session.state()->links.begin(), session.state()->links.end(), "458.615.48.651") ==
                            session.state()->links.end(),
                    "C++ duplicated default protected-link policy");
        else if (name == "custom") {
            messages.update(20000);
            require(messages.text() == "Choisissez encore" && !links.takeRequest(),
                    "Provider-owned deferred message bypassed");
            messages.close();
            buttons.activate("linksscreen_link 0");
            require(bool(links.takeRequest()), "Retained selected VM state reset");
            buttons.activate("linksscreen_link 0");
            require(messages.visible(), "Retained custom rule did not reopen its message");
            links.cancel();
            require(!messages.visible(), "Links cancellation retained its own modal");
        } else {
            require(!links.takeRequest() && before == encodeSessionRecord(*session.state(), *shared->content) &&
                        links.takeError() && !links.takeError(),
                    "Bad provider committed effects or lost one-shot error");
            messages.close();
            buttons.activate("linksscreen_link 0");
            require(!links.takeRequest() && !messages.visible(), "Failed provider retried/fell back");
        }
        draw(view, links);
        require(snapshot(root / "active") == files, "Custom Links wrote profiles");
        token->store(true);
        require(!links.takeRequest(), "Cancelled Links delivered a request");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        for (const auto variant : {"module", "feature", "signature", "schema"}) {
            rejects([&] {
                auto selected = ContentSet::load({base, root / ("links-" + std::string(variant))}, &shared->data);
                Links links(*renderer, theme, shared->data, selected, "en", shared->assets->fonts, buttons, messages,
                            session, *session.state(), *shared->resources, 768);
            });
            require(buttons.drawing().empty(), "Invalid Links contract leaked controls");
        }
        auto collision = buttons.add("linksscreen_showlink 32", {0, 0, 1, 1});
        rejects([&] {
            Links links(*renderer, theme, shared->data, *shared->content, "en", shared->assets->fonts, buttons,
                        messages, session, *session.state(), *shared->resources, 768);
        });
        require(buttons.drawing().size() == 1 && buttons.contains(collision),
                "Control collision changed registrations");
        buttons.remove(collision);
        auto unsupported = *session.state();
        while (unsupported.links.size() < 33) {
            auto host = unsupported.hosts[1];
            host.address = "fixture-" + std::to_string(unsupported.links.size());
            unsupported.links.push_back(host.address);
            unsupported.hosts.push_back(std::move(host));
        }
        unsupported.validate(*shared->content);
        const auto arrow = root / "graphics/up_c.tif", parkedArrow = root / "parked-arrow.tif";
        fs::rename(arrow, parkedArrow);
        rejects([&] {
            Links links(*renderer, theme, shared->data, *shared->content, "en", shared->assets->fonts, buttons,
                        messages, session, unsupported, *shared->resources, 768);
        });
        require(buttons.drawing().empty() && !buttons.editable("linksscreen_filtertext"),
                "Failed scrollbar preparation published controls or editable roles");
        fs::rename(parkedArrow, arrow);
        {
            Links links(*renderer, theme, shared->data, *shared->content, "en", shared->assets->fonts, buttons,
                        messages, session, unsupported, *shared->resources, 768);
            LinksView view(*renderer, shared->assets->fonts, theme, links);
            require(buttons.get("linksscreen_filter") && buttons.editable("linksscreen_filtertext"),
                    "Threshold did not prepare filter controls");
            draw(view, links);
        }
        require(buttons.drawing().empty() && !buttons.editable("linksscreen_filtertext"),
                "Threshold teardown retained controls or editable roles");
        const auto image = root / "graphics/add_c.tif", parked = root / "parked-links.tif";
        fs::rename(image, parked);
        rejects([&] {
            Links links(*renderer, theme, shared->data, *shared->content, "en", shared->assets->fonts, buttons,
                        messages, session, *session.state(), *shared->resources, 768);
        });
        require(buttons.drawing().empty(), "Missing icon leaked controls");
        fs::rename(parked, image);
        auto token = std::make_shared<std::atomic_bool>(false);
        Links links(*renderer, theme, shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages,
                    session, *session.state(), *shared->resources, 480, false, token);
        LinksView view(*renderer, shared->assets->fonts, theme, links);
        require(buttons.get("linksscreen_link 13") && !buttons.get("linksscreen_link 14") &&
                    buttons.get("linksscreen_link 0")->bounds.w == 375,
                "480px geometry differs");
        links.start();
        buttons.activate("linksscreen_link 0");
        token->store(true);
        require(!links.takeRequest(), "Cancellation retained pending connection");
        links.cancel();
        Links broken(*renderer, theme, shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages,
                     session, *session.state(), *shared->resources, 480);
        broken.start();
        buttons.activate("linksscreen_link 0");
        const auto savedLinks = session.state()->links;
        session.state()->links.resize(14, savedLinks.front());
        broken.update(1);
        require(!broken.takeRequest() && broken.takeError(), "Failed refresh retained a queued request");
        session.state()->links = savedLinks;
        messages.close();
        buttons.activate("linksscreen_link 0");
        require(!broken.takeRequest() && !messages.visible(), "Failed Links refresh retried or fell back");
        broken.cancel();
        Links current(*renderer, theme, shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages,
                      session, *session.state(), *shared->resources, 768);
        LinksView currentView(*renderer, shared->assets->fonts, theme, current);
        current.start();
        buttons.activate("linksscreen_link 0");
        auto opening =
            prepareSession(*shared->sessions, *shared->content, session.state()->profile,
                           [](ScriptCancellation) -> SessionState { throw std::runtime_error("Unexpected creation"); });
        rejects([&] { session.publish(opening, *shared->content, std::make_shared<std::atomic_bool>(true)); });
        require(bool(current.takeRequest()), "Cancelled publication retired live Links");
        buttons.activate("linksscreen_link 0");
        session.publish(opening, *shared->content);
        require(!current.takeRequest(), "Same-agent republication retained old Links intent");
        auto retired = draw(currentView, current);
        require(same(pixel(retired, 31, 146), {10, 20, 30}), "Retired Links fell back to candidate");
        session.reset();
        buttons.activate("linksscreen_deletelink 0");
        require(!current.takeRequest(), "Reset Links dispatched");
    }
    {
        auto shared = sharedData("names");
        auto original = ContentSet::load({base}, &shared->data);
        require(shared->content->sha256() == original.sha256(), "Name-only contribution changed gameplay identity");
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto &model = *session.state();
        const auto oldAddress = model.links.front();
        const std::string unicodeAddress = "\xc3\xa9";
        const auto rename = [&](std::string &value) {
            if (value == oldAddress)
                value = unicodeAddress;
        };
        const auto addresses = [&](auto &values) {
            for (auto &value : values)
                rename(value);
        };
        for (auto &host : model.hosts)
            rename(host.address);
        addresses(model.links);
        addresses(model.route);
        addresses(model.savedRoute);
        for (auto &code : model.codes)
            rename(code.address);
        for (auto &message : model.messages) {
            addresses(message.links);
            for (auto &code : message.codes)
                rename(code.address);
        }
        for (auto &mission : model.missions) {
            addresses(mission.links);
            rename(mission.target);
        }
        model.validate(*shared->content);
        Links links(*renderer, theme, shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages,
                    session, *session.state(), *shared->resources, 768);
        LinksView view(*renderer, shared->assets->fonts, theme, links);
        links.start();
        auto localized = draw(view, links);
        require(same(pixel(localized, 631, 151), {10, 20, 30}), "Localized name escaped horizontal clipping");
        require(buttons.get("linksscreen_link 0")->caption == unicodeAddress, "UTF-8 address changed in presentation");
        require(formatSessionText(*shared->content, "en", session.state()->findHost(session.state()->links[0])->name)
                        .size() > 63,
                "Long translated name was truncated in session data");
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout
        << "Initial Links geometry/rendering, selected actions, scoped mutations and publication lifetime passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5 && argc != 6)
            return 2;
        const auto path = [](const char *x) {
            std::string_view s(x);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]),
            argc == 6 && std::string_view(argv[5]) == "--filter-only");
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
