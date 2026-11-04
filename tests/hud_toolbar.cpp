// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/hud_toolbar.h"
#include "app/catalog_login_options.h"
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
    throw std::runtime_error("Expected toolbar rejection");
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
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite toolbar", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto sharedData = [&](std::string_view variant = {}, std::string locale = "en") {
        std::vector<std::string> args{"test",     "--login",    "macos",    utf8(root), utf8(data),
                                      utf8(base), "--fallback", utf8(font), "--locale", locale};
        std::vector<char *> argv;
        for (auto &a : args)
            argv.push_back(a.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("toolbar-" + std::string(variant))}, &shared->data));
        return shared;
    };
    const auto pointer = [&](HudToolbar &toolbar, ButtonManager &buttons, std::string_view id, Uint32 type,
                             std::uint32_t now) {
        auto b = buttons.get(id);
        require(bool(b), "Missing toolbar control");
        SDL_Event e{};
        e.type = type;
        if (type == SDL_EVENT_MOUSE_MOTION) {
            e.motion.windowID = SDL_GetWindowID(window.get());
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.motion.x,
                                                &e.motion.y));
        } else {
            e.button.windowID = SDL_GetWindowID(window.get());
            e.button.button = SDL_BUTTON_LEFT;
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x,
                                                &e.button.y));
        }
        toolbar.event(*renderer, e, now);
    };
    const auto click = [&](HudToolbar &t, ButtonManager &b, std::string_view id, std::uint32_t now) {
        pointer(t, b, id, SDL_EVENT_MOUSE_BUTTON_UP, now);
    };
    const auto pixel = [&](HudToolbarView &view, HudToolbar &toolbar, ButtonManager &buttons, std::string_view id,
                           Rgb expected) {
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        check(SDL_SetRenderDrawColor(renderer.get(), 10, 20, 30, 255));
        check(SDL_RenderClear(renderer.get()));
        view.draw(toolbar);
        const auto b = buttons.get(id);
        SDL_Rect area{b->bounds.x + 1, b->bounds.y + 1, 1, 1};
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(), &area),
                                                                          SDL_DestroySurface);
        check(bool(image));
        Uint8 r, g, c, a;
        check(SDL_ReadSurfacePixel(image.get(), 0, 0, &r, &g, &c, &a));
        require(r == expected.r && g == expected.g && c == expected.b,
                "Toolbar bitmap state or opaque drawing differs");
    };
    const auto original = snapshot(root / "active");
    {
        auto shared = sharedData();
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en", 768, true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        HudToolbar toolbar(*shared->content, "en", buttons, messages, *shared->resources, 768, 100);
        HudToolbarView view(*renderer, toolbar);
        GameSession session;
        SessionState initial;
        initial.date = 1;
        initial.speed = 1;
        initial.route = {"127.0.0.1"};
        HudHeader header(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, session,
                         initial, *shared->resources);
        for (const auto id : {"hud_hardware", "hud_memory", "hud_status", "hud_finance", "hud_sendmail"})
            require(buttons.get(id)->bounds.x == 60 && buttons.get(id)->bounds.y == 726,
                    "Toolbar did not start overlapped at native origin");
        require(buttons.get("hud_software")->bounds.x == 3 && buttons.get("hud_software")->bounds.y == 698 &&
                    buttons.get("hud_software")->bounds.w == 53,
                "Software icon bounds differ");
        click(toolbar, buttons, "hud_hardware", 100);
        require(toolbar.takeRequest() == HudAction::SendMail,
                "Newest overlapping toolbar control did not receive input");
        toolbar.update(150);
        require(buttons.get("hud_memory")->bounds.x == 64 && buttons.get("hud_status")->bounds.x == 66 &&
                    buttons.get("hud_finance")->bounds.x == 68 && buttons.get("hud_sendmail")->bounds.x == 69,
                "Stored float movement displacement differs");
        toolbar.update(699);
        require(toolbar.animating() && buttons.get("hud_sendmail")->bounds.x == 167,
                "Toolbar completed before its final deadline");
        toolbar.update(700);
        require(!toolbar.animating() && buttons.get("hud_sendmail")->bounds.x == 168,
                "Toolbar did not snap at duration equality");
        toolbar.rebaseClock(9000);
        toolbar.update(701);
        require(buttons.get("hud_memory")->bounds.x == 87, "Late rebase restarted accepted animation");
        for (const auto &[id, action] :
             std::array{std::pair{"hud_hardware", HudAction::Hardware}, std::pair{"hud_memory", HudAction::Memory},
                        std::pair{"hud_status", HudAction::Status}, std::pair{"hud_finance", HudAction::Finance},
                        std::pair{"hud_sendmail", HudAction::SendMail}}) {
            toolbar.setSelection(HudAction::None);
            click(toolbar, buttons, id, 710);
            require(toolbar.takeRequest() == action && !toolbar.takeRequest(),
                    "Default toolbar route or one-shot intent differs");
            pixel(view, toolbar, buttons, id, {220, 0, 0});
            toolbar.setSelection(action);
            pixel(view, toolbar, buttons, id, {0, 220, 0});
            pointer(toolbar, buttons, id, SDL_EVENT_MOUSE_MOTION, 711);
            pixel(view, toolbar, buttons, id, {0, 220, 0});
            pointer(toolbar, buttons, id, SDL_EVENT_MOUSE_BUTTON_DOWN, 712);
            pixel(view, toolbar, buttons, id, {220, 0, 0});
            click(toolbar, buttons, id, 713);
            require(toolbar.takeRequest() == HudAction::None, "Selected toolbar button did not request local close");
        }
        toolbar.setSelection(HudAction::Memory);
        click(toolbar, buttons, "hud_software", 720);
        require(toolbar.takeRequest() == HudAction::Software,
                "Software menu did not issue its independent toggle intent");
        pixel(view, toolbar, buttons, "hud_memory", {0, 220, 0});
        rejects([&] { toolbar.setSelection(HudAction::Software); });
        click(toolbar, buttons, "hud_hardware", 730);
        click(toolbar, buttons, "hud_finance", 731);
        require(toolbar.takeRequest() == HudAction::Hardware, "Pending intent was overwritten before consumption");
        messages.show(shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"),
                      shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), 740);
        auto dialog = buttons.get("msgbox_title");
        buttons.activate("hud_status");
        require(!toolbar.takeRequest() && !toolbar.takeError(), "Modal blocker was bypassed");
        toolbar.cancel();
        require(buttons.get("msgbox_title") == dialog && buttons.get("hud_date") && !buttons.get("hud_hardware"),
                "Toolbar teardown removed shared header/dialog controls");
        auto replacement = buttons.add("hud_hardware", {10, 10, 1, 1});
        toolbar.cancel();
        require(buttons.contains(replacement), "Stale toolbar owner removed a replacement control");
    }
    for (const auto variant :
         {"silent", "redirect", "custom", "duplicate", "wrong", "after", "unknown", "budget", "zero"}) {
        auto shared = sharedData(variant, "en-xa");
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en-xa", 768, false);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en-xa", 1024,
                            768);
        HudToolbar toolbar(*shared->content, "en-xa", buttons, messages, *shared->resources, 768, 100);
        HudToolbarView view(*renderer, toolbar);
        if (std::string_view(variant) == "zero") {
            toolbar.update(100);
            require(toolbar.animating() && buttons.get("hud_sendmail")->bounds.x == 60,
                    "Zero duration did not normalize to one millisecond");
            toolbar.update(101);
            require(!toolbar.animating() && buttons.get("hud_sendmail")->bounds.x == 168,
                    "Custom zero duration fell back");
        } else
            toolbar.update(700);
        click(toolbar, buttons, "hud_hardware", 800);
        if (std::string_view(variant) == "silent")
            require(!toolbar.takeRequest() && !toolbar.takeError() && !messages.visible(),
                    "Silent provider invoked default navigation");
        else if (std::string_view(variant) == "redirect")
            require(toolbar.takeRequest() == HudAction::Memory, "Custom navigation was bypassed");
        else if (std::string_view(variant) == "zero")
            require(toolbar.takeRequest() == HudAction::Hardware, "Custom zero-duration activation failed");
        else if (std::string_view(variant) == "custom") {
            messages.update(20000);
            require(!toolbar.takeRequest() && messages.text() == "Cliquez encore",
                    "Custom deferred message was bypassed");
            messages.close();
            click(toolbar, buttons, "hud_hardware", 20001);
            require(toolbar.takeRequest() == HudAction::Status, "Custom second request did not retain VM state");
        } else {
            require(!toolbar.takeRequest() && toolbar.takeError() && !toolbar.takeError(),
                    "Invalid provider published staged work or lost its error");
            messages.close();
            click(toolbar, buttons, "hud_memory", 900);
            require(!toolbar.takeRequest() && !messages.visible(), "Failed provider retried or fell back");
        }
        view.draw(toolbar);
        check(SDL_RenderPresent(renderer.get()));
    }
    for (const auto variant : {"negative", "large", "fraction", "scope", "module", "feature", "signature"}) {
        auto shared = sharedData();
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto retained = buttons.add("retained", {0, 0, 1, 1});
        rejects([&] {
            const auto content = ContentSet::load({base, root / ("toolbar-" + std::string(variant))}, &shared->data);
            HudToolbar toolbar(content, "en", buttons, messages, *shared->resources, 768, 0);
        });
        require(buttons.drawing().size() == 1 && buttons.contains(retained),
                "Bad duration/module/contract leaked toolbar controls");
    }
    {
        auto shared = sharedData();
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto existing = buttons.add("hud_memory", {0, 0, 1, 1});
        rejects([&] { HudToolbar t(*shared->content, "en", buttons, messages, *shared->resources, 768, 0); });
        require(buttons.contains(existing) && buttons.drawing().size() == 1,
                "Duplicate preparation changed existing controls");
        buttons.remove(existing);
        const auto image = root / "graphics/hud/newmail_c.tif", parked = root / "parked-toolbar.tif";
        fs::rename(image, parked);
        rejects([&] { HudToolbar t(*shared->content, "en", buttons, messages, *shared->resources, 768, 0); });
        require(buttons.drawing().empty(), "Late asset failure left a partial toolbar");
        fs::rename(parked, image);
        auto token = std::make_shared<std::atomic_bool>(false);
        HudToolbar t(*shared->content, "en", buttons, messages, *shared->resources, 480, 100, token);
        t.rebaseClock(UINT32_MAX - 100);
        t.update(UINT32_MAX - 101);
        require(buttons.get("hud_sendmail")->bounds.x == 60, "Pre-start update advanced movement");
        t.update(499);
        require(!t.animating() && buttons.get("hud_sendmail")->bounds.x == 168 &&
                    buttons.get("hud_sendmail")->bounds.y == 438,
                "Wrapped clock/alternate height differs");
        click(t, buttons, "hud_status", 500);
        token->store(true);
        require(!t.takeRequest(), "Cancellation delivered an outstanding request");
    }
    {
        auto shared = sharedData();
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        HudToolbar t(*shared->content, "en", buttons, messages, *shared->resources, 768, 1000);
        t.rebaseClock(5000);
        t.update(4999, false);
        require(!t.animating() && buttons.get("hud_sendmail")->bounds.x == 168,
                "Disabled animations failed to snap before start");
    }
    require(snapshot(root / "active") == original, "Toolbar changed profile/session storage");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "Toolbar motion, selected image swaps, default/custom requests and ownership passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            return 2;
        const auto path = [](const char *x) {
            std::string_view s(x);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
