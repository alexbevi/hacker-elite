// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/hud_cpu.h"
#include "app/catalog_login_options.h"
#include "content/content_set.h"
#include "resources/detail.h"
#include "ui/text_renderer.h"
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
    throw std::runtime_error("Expected CPU presentation rejection");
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
Rgb pixel(const Surface &image, int x, int y) {
    Uint8 r, g, b, a;
    check(SDL_ReadSurfacePixel(image.get(), x, y, &r, &g, &b, &a));
    return {r, g, b};
}
bool same(Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; }
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite CPU", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    std::vector<std::string> args{"test",     "--login",  "macos",      utf8(root),
                                  utf8(data), utf8(base), "--fallback", utf8(font)};
    std::vector<char *> argv;
    for (auto &s : args)
        argv.push_back(s.data());
    auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
    const auto files = snapshot(root / "active");
    constexpr Rgb background{10, 20, 30};
    const SDL_Rect area{330, 0, 220, 32};
    const auto clear = [&] {
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        check(SDL_SetRenderDrawColor(renderer.get(), 10, 20, 30, 255));
        check(SDL_RenderClear(renderer.get()));
    };
    const auto capture = [&] {
        Surface image(SDL_RenderReadPixels(renderer.get(), &area), SDL_DestroySurface);
        check(bool(image));
        return image;
    };
    const auto available = [](TaskHandle) { return true; };
    ButtonManager buttons;
    auto unrelated = buttons.add("retained", {0, 100, 20, 20});
    {
        HudCpu cpu(*renderer, ViewSource(*shared, *shared->content), buttons);
        require(buttons.get("svb_mask")->bounds.x == 332 && buttons.get("svb_mask")->bounds.h == 11 &&
                    buttons.get("svb_titlebar")->caption == "CPU usage" &&
                    buttons.get("svb_scalebar")->caption == "0...........50...........100",
                "Native CPU metadata differs");
        buttons.highlight(unrelated);
        buttons.requestTooltip("retained", 0);
        for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up}) {
            buttons.pointer(action, 337, 2);
            buttons.pointer(action, 337, 16);
            buttons.pointer(action, 333, 12);
        }
        require(buttons.highlighted() == unrelated && buttons.tooltip() == "retained" &&
                    buttons.state(buttons.get("svb_scalebar")) == ButtonState::Normal,
                "Passive CPU controls changed hover/press/tooltip");
        clear();
        const SDL_Rect clip{1, 2, 3, 4};
        check(SDL_SetRenderClipRect(renderer.get(), &clip));
        cpu.draw();
        SDL_Rect restored{};
        check(SDL_GetRenderClipRect(renderer.get(), &restored));
        require(SDL_RenderClipEnabled(renderer.get()) && restored.x == 1 && restored.y == 2 && restored.w == 3 &&
                    restored.h == 4,
                "CPU view did not restore caller clip");
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        auto actual = capture();
        clear();
        TextRenderer reference(*renderer, shared->assets->fonts.get(FontRole::Small));
        reference.drawLegacy("CPU usage", 337, 7, {255, 255, 255});
        reference.drawLegacy("0...........50...........100", 337, 18, {255, 255, 255});
        auto expected = capture();
        unsigned white = 0, outsideScale = 0;
        for (int y = 0; y < area.h; ++y)
            for (int x = 0; x < area.w; ++x) {
                const auto e = pixel(expected, x, y), a = pixel(actual, x, y);
                const int globalX = x + area.x;
                const bool gradient = globalX >= 335 && globalX < 435 && y >= 15 && y < 20;
                if (!gradient || !same(e, background))
                    require(same(a, e), "Native CPU text baseline, clipping or untouched background differs");
                if (same(a, {255, 255, 255})) {
                    ++white;
                    if (y >= 10 && y < 15)
                        ++outsideScale;
                }
            }
        require(white && outsideScale, "Scale glyphs were clipped to five-pixel control");
        auto duplicate = buttons.get("svb_titlebar");
        rejects([&] { HudCpu other(*renderer, ViewSource(*shared, *shared->content), buttons); });
        require(buttons.get("svb_titlebar") == duplicate, "Duplicate CPU construction changed controls");
        cpu.cancel();
        auto replacement = buttons.add("svb_titlebar", {0, 0, 1, 1});
        cpu.cancel();
        require(buttons.contains(replacement) && buttons.contains(unrelated) && !buttons.get("svb_mask"),
                "CPU teardown removed replacement/unrelated controls");
        clear();
        cpu.draw();
        require(same(pixel(capture(), 10, 2), background), "Cancelled CPU view still paints");
        buttons.remove(replacement);
    }
    for (const auto variant : {"empty", "localized", "multiline"}) {
        const auto content = ContentSet::load({base, root / ("cpu-" + std::string(variant))}, &shared->data);
        require(content.canonical() == shared->content->canonical() && content.sha256() == shared->content->sha256(),
                "CPU catalog contribution changed gameplay identity");
        if (std::string_view(variant) == "multiline") {
            rejects([&] { HudCpu cpu(*renderer, ViewSource(*shared, content), buttons); });
            require(buttons.drawing().size() == 1, "Invalid CPU caption leaked controls");
            continue;
        }
        HudCpu cpu(*renderer, ViewSource(*shared, content), buttons);
        clear();
        cpu.draw();
        auto image = capture();
        if (std::string_view(variant) == "empty") {
            require(same(pixel(image, 5, 15), {0, 0, 104}) && same(pixel(image, 104, 15), {0, 0, 176}) &&
                        same(pixel(image, 5, 19), {0, 0, 165}) && same(pixel(image, 104, 19), {0, 0, 115}),
                    "Fixed opposed-corner CPU gradient differs");
            require(same(pixel(image, 4, 15), background) && same(pixel(image, 105, 15), background),
                    "CPU scale gained a border");
        } else {
            require(buttons.get("svb_titlebar")->caption.size() == 120, "Localized CPU caption lost UTF-8 bytes");
            unsigned ink = 0;
            for (int y = 0; y < 10; ++y)
                for (int x = 0; x < area.w; ++x) {
                    auto c = pixel(image, x, y);
                    if (x + area.x >= 435)
                        require(same(c, background), "Localized CPU title spilled horizontally");
                    else if (same(c, {255, 255, 255}))
                        ++ink;
                }
            require(ink, "Localized CPU title was not shaped/rendered");
        }
    }
    {
        ViewSource french(*shared, *shared->content);
        french.locale = "fr";
        HudCpu fallback(*renderer, french, buttons);
        clear();
        fallback.draw();
        check(SDL_RenderPresent(renderer.get()));
    }
    const TaskRecord tutorial{{1, 1}, "Tutorial", 1.f, {}};
    for (const auto variant : {"localized", "multiline"}) {
        const auto content = ContentSet::load({base, root / ("cpu-task-" + std::string(variant))}, &shared->data);
        require(content.canonical() == shared->content->canonical() && content.sha256() == shared->content->sha256(),
                "Task caption contribution changed gameplay identity");
        HudCpu cpu(*renderer, ViewSource(*shared, content), buttons);
        if (std::string_view(variant) == "multiline") {
            const std::array previous{TaskRecord{{1, 2}, "Other", 1.f, {}}};
            cpu.synchronize(previous, 0);
            const auto retained = buttons.get("svb_priority 0");
            const auto count = buttons.drawing().size();
            const std::array next{previous.front(), tutorial};
            rejects([&] { cpu.synchronize(next, 100); });
            require(buttons.get("svb_priority 0") == retained && !buttons.get("svb_priority_mask 1") &&
                        buttons.drawing().size() == count,
                    "Invalid task caption changed the retained row or leaked controls");
            buttons.activate("svb_priority 0");
            const auto request = cpu.takeTaskRequest(available);
            require(request && request->task == previous.front().handle &&
                        request->action == HudCpu::TaskRequest::Action::Show,
                    "Invalid task caption damaged retained task routing");
            continue;
        }
        cpu.synchronize(std::span(&tutorial, 1), 0);
        require(buttons.get("svb_priority 0")->caption == "école",
                "Tutorial CPU caption bypassed the selected catalog");
        buttons.activate("svb_priority 0");
        const auto request = cpu.takeTaskRequest(available);
        require(request && request->task == tutorial.handle && request->action == HudCpu::TaskRequest::Action::Show,
                "Translated task caption changed task routing");
        clear();
        cpu.draw();
        auto image = capture();
        unsigned ink = 0;
        for (int y = 23; y < area.h; ++y)
            for (int x = 5; x < 105; ++x)
                if (same(pixel(image, x, y), {255, 255, 255}))
                    ++ink;
        require(ink, "Translated Tutorial caption was not rendered at zero allocation width");
    }
    {
        const auto content = ContentSet::load({base, root / "compact-cpu"}, &shared->data);
        require(content.sha256() == shared->content->sha256(), "Meter layout changed gameplay identity");
        HudCpu cpu(*renderer, ViewSource(*shared, content), buttons);
        const std::array tasks{tutorial, TaskRecord{{1, 2}, "Other", 1.f, {.5, 0}}};
        cpu.synchronize(tasks, 0);
        const auto second = buttons.get("task 1");
        require(second && second->bounds.x == 450 && second->bounds.y == 32 &&
                    !buttons.get("svb_titlebar") && !buttons.get("svb_priority 0"), "Replacement layout ignored");
        cpu.synchronize(tasks, 100);
        require(cpu.animating() && second->bounds.w == 40, "Replacement resize ignored");
        cpu.synchronize(tasks, 200);
        require(!cpu.animating() && second->bounds.w == 80, "Replacement width did not settle");
        buttons.activate("task 1");
        const auto change = cpu.takeTaskRequest(available);
        require(change && change->task == tasks[1].handle && change->action == HudCpu::TaskRequest::Action::IncreasePriority,
                "Replacement did not route the meter to its task");
        const std::array broken{TaskRecord{{1, 3}, "Broken", 1.f, {}}};
        rejects([&] { cpu.synchronize(broken, 210); });
        require(buttons.get("task 1") == second, "Composition failure lost the previous rows");
        buttons.activate("open 1");
        cpu.synchronize(std::span(tasks).last(1), 220);
        require(!cpu.takeTaskRequest(available) && !buttons.contains(second), "Retired control dispatched a queued action");
        buttons.activate("open 0");
        ButtonManager retired;
        ButtonManager::Replacement attach(retired, {});
        const std::array detached{second};
        attach.attach(detached);
        attach.commit();
        retired.activate(second->id());
        const auto open = cpu.takeTaskRequest(available);
        require(open && open->task == tasks[1].handle && open->action == HudCpu::TaskRequest::Action::Show,
                "Retired control displaced the current task request");
        buttons.activate("task 0");
        cpu.cancel();
        require(!cpu.takeTaskRequest(available) && !cpu.animating(), "Cancelled CPU retained work");
    }
    require(buttons.drawing().size() == 1 && buttons.contains(unrelated), "CPU destruction left controls behind");
    require(snapshot(root / "active") == files, "CPU presentation changed profiles/session storage");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "CPU baselines, unclipped English, localized clipping, passive ownership and stable gameplay identity "
                 "passed\n";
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
