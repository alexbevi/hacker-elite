// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/links.h"
#include <algorithm>
#include <array>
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
void rules(const fs::path &root, const fs::path &dataPath, const fs::path &base) {
    IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    WorldLinkPolicy policy(content);
    require(!policy.canRemove("458.615.48.651") && policy.canRemove("128.185.0.4"), "Native link protection differs");
    for (const auto &address : {std::string{}, std::string(24, 'x'), std::string("a\0b", 3), std::string("a\nb")})
        rejects([&] { policy.canRemove(address); });
    require(policy.canRemove("128.185.0.4"), "Invalid caller address poisoned the policy");
    const auto selected = ContentSet::load({base, root / "links-remove-protected"}, &data);
    WorldLinkPolicy custom(selected);
    require(custom.canRemove("458.615.48.651") && !custom.canRemove("128.185.0.4"), "Example link policy fell back");
    for (const auto *name : {"module", "feature", "signature", "schema", "requires", "retired-feature", "retired-filter-feature", "retired-target"})
        rejects([&] {
            const auto invalid = ContentSet::load({base, root / ("links-" + std::string(name))}, &data);
            WorldLinkPolicy rule(invalid);
        });
    for (const auto *name : {"wrong", "nil", "host", "budget", "error"}) {
        const auto invalid = ContentSet::load({base, root / ("links-" + std::string(name))}, &data);
        WorldLinkPolicy rule(invalid);
        rejects([&] { rule.canRemove("128.185.0.4"); });
        rejects([&] { rule.canRemove("458.615.48.651"); });
    }
    auto token = std::make_shared<std::atomic_bool>(false);
    WorldLinkPolicy cancelled(content, token);
    token->store(true);
    rejects([&] { cancelled.canRemove("128.185.0.4"); });
    token->store(false);
    rejects([&] { cancelled.canRemove("128.185.0.4"); });
    std::cout << "Default/custom host-free link policy, contracts and latched failures passed\n";
}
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
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (!variant.empty() && variant != "native-names")
            shared->content = std::make_unique<const ContentSet>(ContentSet::load(
                {base, root / (variant == "names" ? "names" : "links-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned next = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session, ScriptCancellation cancellation = {}) {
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
        }, cancellation);
        session.publish(opening, *shared.content, cancellation);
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

    if (!filterOnly) {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        const std::string expired = "123.45.67.89";
        auto &model = *session.state();
        require(!model.findHost(expired), "Expired bookmark unexpectedly resolves");
        model.links.insert(model.links.begin(), expired);
        while (model.links.size() < 14) {
            auto host = model.hosts[1];
            host.address = "expired-fixture-" + std::to_string(model.links.size());
            model.links.push_back(host.address);
            model.hosts.push_back(std::move(host));
        }
        auto invalid = model;
        invalid.links.push_back(expired);
        rejects([&] { invalid.validate(*shared->content); });
        invalid = model;
        invalid.links.front() = "bad\naddress";
        rejects([&] { invalid.validate(*shared->content); });
        invalid = model;
        invalid.route.push_back(expired);
        rejects([&] { invalid.validate(*shared->content); });
        session.save(*shared->sessions, *shared->content);
        auto opening = prepareSession(*shared->sessions, *shared->content, model.profile,
            [](ScriptCancellation) -> SessionState { throw std::runtime_error("Unexpected creation"); });
        GameSession restored;
        restored.publish(opening, *shared->content);
        const auto before = encodeSessionRecord(*restored.state(), *shared->content);
        require(restored.state()->links == model.links, "Restore lost expired bookmark");

        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en", 480, true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        Links links(*renderer, theme, shared->data, *shared->content, "en", shared->assets->fonts, buttons,
                    messages, restored, *restored.state(), *shared->resources, 480);
        LinksView view(*renderer, shared->assets->fonts, theme, links);
        links.start();
        links.update(1);
        const auto frame = draw(view, links);
        const auto first = buttons.get("linksscreen_link 0");
        require(first->caption == expired, "Expired bookmark lost its raw address");
        const auto status = shared->content->catalogs().lookup("en", "org.hackerelite.base:links.expired").message.text;
        require(status == "This link has expired", "Expired bookmark lost its status caption");
        const auto &font = shared->assets->fonts.get(FontRole::Small);
        const auto glyphs = font.layoutLegacy(status).glyphs;
        for (const auto &position : glyphs) {
            const auto &glyph = font.glyph(position.codepoint);
            const auto ink = std::ranges::find(glyph.mask, 255);
            if (ink == glyph.mask.end())
                continue;
            const auto offset = ink - glyph.mask.begin();
            const int x = 150 + position.x + static_cast<int>(offset % glyph.width);
            const int y = 155 + position.y + static_cast<int>(offset / glyph.width);
            require(same(pixel(frame, x, y), {255, 255, 255}), "Expired bookmark status did not render");
        }
        input(links, buttons, "linksscreen_link 0", SDL_EVENT_MOUSE_MOTION, 2);
        input(links, buttons, "linksscreen_showlink 0", SDL_EVENT_MOUSE_MOTION, 3);
        buttons.activate("linksscreen_showlink 0");
        buttons.activate("linksscreen_link 0");
        require(!links.takeRequest() && !links.takeError() && !messages.visible() &&
                    encodeSessionRecord(*restored.state(), *shared->content) == before,
                "Expired bookmark entered the dialler, map, or an error path");

        auto filter = buttons.get("linksscreen_filtertext");
        filter->caption = "This link has expired";
        buttons.activate("linksscreen_filter");
        require(first->caption.empty() && !links.takeError(), "Name filter matched the expired status");
        filter->caption.clear();
        buttons.activate("linksscreen_filter");
        require(first->caption == expired, "Clearing filter lost the expired bookmark");

        auto expected = *restored.state();
        expected.links.erase(expected.links.begin());
        buttons.activate("linksscreen_deletelink 0");
        const auto after = encodeSessionRecord(*restored.state(), *shared->content);
        require(after == encodeSessionRecord(expected, *shared->content) && first->caption == expected.links.front(),
                "Deleting an expired bookmark affected unrelated state or left a stale row");
        restored.save(*shared->sessions, *shared->content);
        const auto loaded = shared->sessions->load(model.profile, *shared->content);
        expected.generation = restored.state()->generation;
        require(loaded && encodeSessionRecord(loaded->state, *shared->content) ==
                              encodeSessionRecord(expected, *shared->content),
                "Expired bookmark deletion did not persist");
    }

    if (!filterOnly) {
        {
            auto shared = sharedData();
            GameSession session;
            prepare(*shared, session);
            const auto before = encodeSessionRecord(*session.state(), *shared->content);
            require(!session.prepareLinkRemoval(3, "458.615.48.651"), "Default core operation removed InterNIC");
            rejects([&] { session.prepareLinkRemoval(0, session.state()->links[1]); });
            require(encodeSessionRecord(*session.state(), *shared->content) == before, "Denied/stale removal changed state");
            auto stale = session.prepareLinkRemoval(0, session.state()->links[0]);
            require(bool(stale), "Default removal was not prepared");
            std::swap(session.state()->links[0], session.state()->links[1]);
            rejects([&] { session.commitLinkRemoval(*stale); });
            std::swap(session.state()->links[0], session.state()->links[1]);
            rejects([&] { session.commitLinkRemoval(*stale); });
            auto prepared = session.prepareLinkRemoval(0, session.state()->links[0]);
            SessionLinkRemoval moved(std::move(*prepared));
            rejects([&] { session.commitLinkRemoval(*prepared); });
            const auto remaining = moved.links();
            require(encodeSessionRecord(*session.state(), *shared->content) == before, "Preparation changed live links");
            session.commitLinkRemoval(moved);
            require(session.state()->links == remaining, "Prepared deletion changed another address/order");
            rejects([&] { session.commitLinkRemoval(moved); });
            auto foreign = session.prepareLinkRemoval(0, session.state()->links[0]);
            GameSession other;
            prepare(*shared, other);
            const auto otherBefore = encodeSessionRecord(*other.state(), *shared->content);
            rejects([&] { other.commitLinkRemoval(*foreign); });
            require(encodeSessionRecord(*other.state(), *shared->content) == otherBefore, "Foreign candidate changed a session");
            const auto address = session.state()->links[0];
            const auto beforeDisplay = session.state()->findHost(address)->display;
            const auto revision = session.revision();
            const auto displayBefore = encodeSessionRecord(*session.state(), *shared->content);
            const auto nextDisplay = (beforeDisplay + 1) % 3;
            rejects([&] { session.setHostDisplay(address, revision, nextDisplay, (beforeDisplay + 2) % 3); });
            require(encodeSessionRecord(*session.state(), *shared->content) == displayBefore,
                    "Mismatched display mode mutated the live session");
            auto reset = session.prepareLinkRemoval(0, session.state()->links[0]);
            session.reset();
            rejects([&] { session.commitLinkRemoval(*reset); });
            auto token = std::make_shared<std::atomic_bool>(false);
            prepare(*shared, session, token);
            const auto *replacementHost = session.state()->findHost(address);
            const auto &replacementLinks = session.state()->links;
            require(replacementHost && replacementHost->display == beforeDisplay &&
                        std::ranges::find(replacementLinks, address) != replacementLinks.end(),
                    "Replacement is missing the saved link with the original display mode");
            const auto replacement = encodeSessionRecord(*session.state(), *shared->content);
            rejects([&] { session.setHostDisplay(address, revision, beforeDisplay, nextDisplay); });
            require(encodeSessionRecord(*session.state(), *shared->content) == replacement,
                    "Stale display request mutated the replacement session");
            auto cancelled = session.prepareLinkRemoval(0, session.state()->links[0]);
            const auto active = encodeSessionRecord(*session.state(), *shared->content);
            token->store(true);
            rejects([&] { session.commitLinkRemoval(*cancelled); });
            token->store(false);
            rejects([&] { session.commitLinkRemoval(*cancelled); });
            rejects([&] { session.prepareLinkRemoval(0, session.state()->links[0]); });
            require(encodeSessionRecord(*session.state(), *shared->content) == active, "Cancellation changed live links");
        }
        {
            auto shared = sharedData("later-error");
            GameSession session;
            prepare(*shared, session);
            auto prepared = session.prepareLinkRemoval(0, session.state()->links[0]);
            const auto before = encodeSessionRecord(*session.state(), *shared->content);
            rejects([&] { session.prepareLinkRemoval(3, "458.615.48.651"); });
            rejects([&] { session.commitLinkRemoval(*prepared); });
            require(encodeSessionRecord(*session.state(), *shared->content) == before, "Policy failure committed an old candidate");
        }
        {
            auto shared = sharedData("remove-protected");
            GameSession session;
            prepare(*shared, session);
            auto prepared = session.prepareLinkRemoval(3, "458.615.48.651");
            require(bool(prepared), "Custom game policy needs a view to authorize removal");
            session.commitLinkRemoval(*prepared);
            const auto remaining = session.state()->links;
            session.save(*shared->sessions, *shared->content);
            auto opening = prepareSession(*shared->sessions, *shared->content, session.state()->profile,
                [](ScriptCancellation) -> SessionState { throw std::runtime_error("Unexpected creation"); });
            GameSession restored;
            restored.publish(opening, *shared->content);
            require(restored.state()->links == remaining, "Custom link deletion did not survive save/reload");
            const auto address = std::ranges::find(remaining, "128.185.0.4");
            require(address != remaining.end() && !restored.prepareLinkRemoval(std::size_t(address - remaining.begin()), *address),
                    "Restored session lost its selected custom protection");
        }
        std::cout << "Game-owned removal preparation, stale/move/cancel guards and custom save/reload passed\n";
    }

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
        for (const auto variant : {"full-names", "native-names", "fallback", "bad-name", "byte-names"}) {
            const bool fallback = variant == std::string_view("fallback");
            const auto language = fallback ? "fr" : "en";
            const bool badName = variant == std::string_view("bad-name");
            auto shared = sharedData(fallback || badName ? "" : variant, language);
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
            if (variant == std::string_view("byte-names")) {
                for (const auto &[pattern, expected] : std::array<std::pair<std::string, std::string>, 4>{{
                        {"[.]", "128.185.0.4"}, {".*", ""}, {"éname", ""}, {"ÉnAmE", "128.185.0.4"}}}) {
                    edit(links, buttons, pattern);
                    key(links, SDLK_RETURN);
                    require(first(buttons) == expected, "C++ filter changed literal or ASCII-only byte matching");
                }
                require(state == encodeSessionRecord(*session.state(), *shared->content), "Filtering changed saved state");
                continue;
            }
            edit(links, buttons, fallback ? "é" : fullName ? "needle" : "ignored");
            auto host = std::ranges::find(session.state()->hosts, session.state()->links.front(), &SessionHost::address);
            const auto source = host->name;
            if (badName) host->name.key = "org.hackerelite.base:missing.links.name";
            key(links, SDLK_RETURN);
            if (fallback) {
                LinksView view(*renderer, shared->assets->fonts, theme, links);
                draw(view, links);
                require(buttons.get("linksscreen_filter")->caption ==
                                shared->content->catalogs()
                                    .lookup(language, "org.hackerelite.base:links.filter.label")
                                    .message.text &&
                            buttons.get("linksscreen_filter")->caption == "Filter",
                        "Long localized Links bypassed its catalogs or failed Unicode rendering");
            } else if (fullName) {
                const auto baseSelection = ContentSet::load({base}, &shared->data);
                require(shared->content->sha256() == baseSelection.sha256() && first(buttons) == "128.185.0.4",
                        "Full-name translation changed gameplay identity or filter used the 63-byte caption");
            } else {
                host->name = source;
                require(first(buttons) == original && links.takeError() && !links.takeError() && messages.visible(),
                        "Failed filter committed rows or lost its one-shot error");
                messages.close();
                key(links, SDLK_RETURN);
                require(first(buttons) == original && !messages.visible(), "Failed C++ filter retried");
            }
            require(state == encodeSessionRecord(*session.state(), *shared->content), "Filtering mutated the session");
            links.cancel();
            require(!SDL_TextInputActive(window.get()) && buttons.drawing().empty(),
                    "Filter teardown leaked input");
        }
        std::cout << "C++ Links filter/scroll order, row identity, localization and failure isolation passed\n";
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
        HudHeader header(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, [](unsigned) {},
                         sessionHudHeader(candidate), *shared->resources);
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
    for (const auto variant : {"deny", "remove-protected", "error", "wrong", "nil", "host", "budget"}) {
        auto shared = sharedData(variant, "fr");
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "fr", 768, false);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "fr", 1024, 768);
        auto token = std::make_shared<std::atomic_bool>(false);
        Links links(*renderer, theme, shared->data, *shared->content, "fr", shared->assets->fonts, buttons, messages,
                    session, *session.state(), *shared->resources, 768, false, token);
        LinksView view(*renderer, shared->assets->fonts, theme, links);
        links.start();
        buttons.activate("linksscreen_link 0");
        require(bool(links.takeRequest()), "Removal policy controlled C++ connect flow");
        const auto beforeDisplay = session.state()->findHost(session.state()->links[0])->display;
        buttons.activate("linksscreen_showlink 0");
        require(session.state()->findHost(session.state()->links[0])->display == (beforeDisplay + 1) % 3,
                "Removal policy controlled C++ display flow");
        const auto files = snapshot(root / "active");
        const auto before = encodeSessionRecord(*session.state(), *shared->content);
        const std::string name = variant;
        buttons.activate(name == "remove-protected" ? "linksscreen_deletelink 3" : "linksscreen_deletelink 0");
        if (name == "deny")
            require(before == encodeSessionRecord(*session.state(), *shared->content) && !links.takeError(),
                    "Denied deletion fell back or changed state");
        else if (name == "remove-protected")
            require(session.state()->links.size() == 4 && std::ranges::find(session.state()->links, "458.615.48.651") == session.state()->links.end(),
                    "C++ duplicated default protected-link policy");
        else {
            require(before == encodeSessionRecord(*session.state(), *shared->content) && links.takeError() && !links.takeError(),
                    "Bad policy committed deletion or lost one-shot error");
            messages.close();
            buttons.activate("linksscreen_deletelink 0");
            require(!messages.visible(), "Failed Links page retried");
        }
        draw(view, links);
        require(snapshot(root / "active") == files, "Links action wrote profiles");
        links.cancel();
        if (name == "deny")
            require(!session.prepareLinkRemoval(0, session.state()->links[0]), "Page cancellation changed game-owned policy");
        else if (name != "remove-protected")
            rejects([&] { session.prepareLinkRemoval(0, session.state()->links[0]); });
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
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
        << "C++ Links geometry/rendering/actions, selected removal and publication lifetime passed\n";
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
        rules(path(argv[1]), path(argv[2]), path(argv[3]));
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]),
            argc == 6 && std::string_view(argv[5]) == "--filter-only");
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
