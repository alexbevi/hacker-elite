// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/world_map_viewport.h"
#include "ui/view_image.h"
#include "ui/scaled_image.h"
#include "app/view_canvas.h"
#include "resources/detail.h"
#include "scripts/program.h"
#include <SDL3/SDL_main.h>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace HackerElite;
namespace {
constexpr WorldMapViewport::Settings bundledCamera{{594, 315}, 1.f, 4.f};

void require(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F action) {
    try {
        action();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Invalid map input was accepted");
}
void point(SDL_Point actual, int x, int y) { require(actual.x == x && actual.y == y, "Unexpected map coordinates"); }
void scroll(const WorldMapViewport &camera, float x, float y) {
    require(std::abs(camera.scroll().x - x) < 0.0000001f && std::abs(camera.scroll().y - y) < 0.0000001f,
            "Unexpected camera scroll");
}
void geometry() {
    WorldMapViewport camera({23, 50, 978, 519}, bundledCamera);
    point(camera.project({0, 0}), 23, 50);
    point(camera.project({593, 314}), 999, 567);
    for (const int width : {-1, 0, 1, 32768, std::numeric_limits<int>::max()})
        rejects([&] { WorldMapViewport invalid({23, 50, width, 519}, bundledCamera); });
    for (const auto location : {WorldPoint{-1, 0}, {594, 0}, {0, -1}, {0, 315}})
        rejects([&] { camera.project(location); });

    camera.setZoom(2);
    scroll(camera, .25f, .25f);
    point(camera.scaledSize(), 1956, 1038);
    point(camera.imageOrigin(), 489, 259);
    camera.setZoom(4);
    scroll(camera, .375f, .375f);
    camera.scrollBy(-100, 100);
    scroll(camera, 0, .75f);
    camera.setZoom(999);
    require(camera.zoom() == 4, "Maximum zoom changed");
    camera.setZoom(-999);
    scroll(camera, 0, 0);
    require(camera.zoom() == 1, "Minimum zoom changed");

    camera.setZoom(3.3f);
    // Exact rational/f32-store calculations of the recovered projection stages.
    // Collapsing the intermediate float gives x=186/349 instead of 185/348.
    point(camera.project({237, 157}), 185, 306);
    point(camera.project({267, 314}), 348, 1160);
    point(camera.project({0, 0}), -1101, -546);
    for (const auto value : {std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(),
                             -std::numeric_limits<float>::infinity()}) {
        const auto before = camera.scroll();
        rejects([&] { camera.setZoom(value); });
        rejects([&] { camera.scrollBy(1, value); });
        rejects([&] { camera.scrollBy(value, 1); });
        require(camera.zoom() == 3.3f && camera.scroll().x == before.x && camera.scroll().y == before.y,
                "Rejected camera mutation changed live state");
    }
}
void customCamera() {
    constexpr SDL_Rect bounds{23, 50, 978, 519};
    WorldMapViewport configured(bounds, {{800, 400}, 1.5f, 2.f});
    require(configured.zoom() == 1.5f, "Camera did not start at its minimum zoom");
    point(configured.projectUnzoomed({400, 200}), 512, 309);
    rejects([&] { configured.project({800, 399}); });

    WorldMapViewport previous(bounds, bundledCamera);
    previous.setZoom(3.f);
    previous.scrollBy(.05f, -.05f);
    configured.restoreView(previous);
    require(configured.zoom() == 2.f, "Restored zoom did not clamp to the replacement range");
    scroll(configured, .30f, .20f);
    point(configured.projectUnzoomed({400, 200}), 512, 309);
    configured.setZoom(1.f);
    require(configured.zoom() == 1.5f, "Zoom did not respect the configured minimum");

    rejects([&] { WorldMapViewport invalid(bounds, {{0, 400}, 1.f, 2.f}); });
    rejects([&] { WorldMapViewport invalid(bounds, {{800, 400}, 2.f, 1.f}); });
    rejects([&] { WorldMapViewport invalid(bounds, {{800, 400}, 1.f, 10.f}); });
}

void edgePan(const std::filesystem::path &script) {
    const auto bytes = Detail::readFile(script, maxScriptSourceBytes);
    std::optional<SDL_FPoint> requested;
    ScriptProgram program(std::string(bytes.begin(), bytes.end()), "map_edge_pan.lua", {
        {"scroll", {ScriptKind::Number, ScriptKind::Number}, ScriptKind::Nil,
         [&](std::span<const ScriptValue> args) -> ScriptValue {
             require(!requested, "Pan requested scroll more than once");
             requested = SDL_FPoint{static_cast<float>(std::get<double>(args[0])),
                                    static_cast<float>(std::get<double>(args[1]))};
             return {};
         }},
    });
    const auto policy = [&](SDL_Rect bounds, SDL_Point pointer, std::uint32_t elapsed) {
        requested.reset();
        const std::array<ScriptValue, 5> args{
            std::int64_t(pointer.x - bounds.x), std::int64_t(pointer.y - bounds.y),
            std::int64_t(bounds.w), std::int64_t(bounds.h), std::int64_t(elapsed)};
        require(std::holds_alternative<std::monostate>(program.invoke("select", args)),
                "Bundled pan rule did not return nil");
        return requested;
    };
    struct PanReplay {
        WorldMapViewport camera;
        const decltype(policy) &select;
        std::uint32_t last = 0;

        PanReplay(SDL_Rect bounds, const decltype(policy) &rule) : camera(bounds, bundledCamera), select(rule) {}

        bool pan(SDL_Point pointer, std::uint32_t now) {
            const auto delta = select(camera.bounds(), pointer, now - last);
            if (!delta)
                return false;
            last = now;
            return camera.scrollBy(delta->x, delta->y);
        }
    };
    PanReplay pan({23, 50, 978, 519}, policy);
    pan.camera.setZoom(2);
    require(!pan.pan({1001, 569}, 20), "Pan accepted at exactly 20ms");
    require(pan.pan({1001, 569}, 21), "Inclusive right/bottom pan failed");
    scroll(pan.camera, .27257144f, .26485714f);
    require(!pan.pan({1001, 569}, 41), "Pan boundary was not retained");
    require(!pan.pan({512, 309}, 42), "Centre pointer moved camera");
    require(!pan.pan({1001, 569}, 62), "Centre pointer did not refresh pan clock");
    require(!pan.pan({1002, 569}, 63), "Outside pointer panned");
    require(pan.pan({1001, 569}, 63), "Outside pointer refreshed pan clock");
    const auto before = pan.camera.scroll();
    require(pan.pan({1001, 569}, 100000), "Delayed pan failed");
    scroll(pan.camera, before.x + .02257143f, before.y + .014857143f);
    auto copy = pan;
    require(!copy.pan({23, 50}, 100020), "Copied pan clock lost its boundary");
    require(copy.pan({23, 50}, 100021), "Inclusive left/top pan failed");
    scroll(pan.camera, before.x + .02257143f, before.y + .014857143f);
    scroll(copy.camera, before.x, before.y);
    require(copy.pan({1001, 309}, 0xfffffff0U), "Pre-wrap pan failed");
    require(copy.pan({1001, 309}, 5), "Source SDL clock wrap failed");
    PanReplay minimum({23, 50, 978, 519}, policy);
    require(!minimum.pan({1001, 569}, 21), "Minimum zoom scrolled");
    minimum.camera.setZoom(2);
    require(!minimum.pan({1001, 569}, 41), "Clamped pan did not refresh clock");
    PanReplay threshold({23, 50, 1000, 531}, policy);
    threshold.camera.setZoom(2);
    // Stored-double 0.42 * 1000 is just below 420 before double rounding.
    require(threshold.pan({943, 315}, 21), "Pan threshold rounded up before truncation");
    scroll(threshold.camera, .250285714f, .25f);
}
using Colour = std::array<int, 3>;
using Frame = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
Frame read(SDL_Renderer &renderer) {
    Frame frame(SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
    check(bool(frame));
    return frame;
}
void pixel(SDL_Surface &frame, int x, int y, Colour expected) {
    Uint8 r, g, b, a;
    check(SDL_ReadSurfacePixel(&frame, x, y, &r, &g, &b, &a));
    require(Colour{r, g, b} == expected,
            ("Unexpected pixel at " + std::to_string(x) + "," + std::to_string(y)).c_str());
}
void clear(SDL_Renderer &renderer) {
    check(SDL_SetRenderDrawColor(&renderer, 3, 5, 7, 255));
    check(SDL_RenderClear(&renderer));
}
void rendering(SDL_Renderer &renderer, const std::filesystem::path &root, bool defcon, bool reject) {
    WorldMapViewport camera({23, 50, 978, 519}, bundledCamera);
    std::unique_ptr<ScaledImage> scaled;
    {
        Resources resources;
        resources.load(root, ResourceVariant::MacOS);
        const auto load = [&](bool alternate) {
            std::size_t bytes = 0;
            return loadViewImage(resources, alternate ? "worldmaplarge_defcon.tif" : "worldmaplarge.tif", 100, 0, bytes);
        };
        if (reject) {
            rejects([&] { ScaledImage invalid(renderer, load(defcon), camera.scaledSize()); });
            return;
        }
        scaled = std::make_unique<ScaledImage>(renderer, load(defcon), camera.scaledSize());
        // The other variant is deliberately corrupt; it must not be read above.
        rejects([&] { ScaledImage invalid(renderer, load(!defcon), camera.scaledSize()); });
    }
    const std::array<ViewCanvas::SurfaceElement, 2> drawing{
        SDL_Rect{0, 0, camera.bounds().w, camera.bounds().h},
        ViewCanvas::PanelBorder{{0, 0, camera.bounds().w, camera.bounds().h}, {81, 138, 215}},
    };
    const auto draw = [&](const WorldMapViewport &viewport) {
        ViewCanvas::drawSurface(renderer, scaled->texture(viewport.scaledSize()), viewport.bounds(),
                                viewport.imageOrigin(), drawing);
    };
    std::filesystem::remove_all(root / "graphics");
    const std::array<Colour, 4> colours =
        defcon ? std::array<Colour, 4>{{{40, 20, 80}, {60, 30, 100}, {80, 40, 120}, {100, 50, 140}}}
               : std::array<Colour, 4>{{{100, 20, 10}, {20, 100, 30}, {30, 40, 120}, {120, 100, 20}}};
    clear(renderer);
    draw(camera);
    auto frame = read(renderer);
    pixel(*frame, 200, 150, colours[0]);
    pixel(*frame, 800, 150, colours[1]);
    pixel(*frame, 200, 450, colours[2]);
    pixel(*frame, 800, 450, colours[3]);
    pixel(*frame, 23, 150, {81, 138, 215});
    pixel(*frame, 200, 50, {81, 138, 215});
    pixel(*frame, 22, 150, {3, 5, 7});
    pixel(*frame, 200, 569, {3, 5, 7});
    require(!SDL_RenderClipEnabled(&renderer), "Draw enabled caller clip");

    auto candidate = camera;
    candidate.setZoom(2);
    rejects([&] { draw(candidate); });
    rejects([&] { scaled->prepare({32768, 32}); });
    draw(camera);
    scaled->prepare(candidate.scaledSize());
    camera = candidate;
    clear(renderer);
    draw(camera);
    frame = read(renderer);
    pixel(*frame, 200, 150, colours[0]);
    pixel(*frame, 800, 450, colours[3]);
    camera.scrollBy(1, -1);
    clear(renderer);
    draw(camera);
    frame = read(renderer);
    pixel(*frame, 200, 150, colours[1]);
    pixel(*frame, 800, 450, colours[1]);

    candidate = camera;
    candidate.setZoom(4);
    candidate.scrollBy(1, 1);
    scaled->prepare(candidate.scaledSize());
    camera = candidate;
    clear(renderer);
    const SDL_Rect clip{100, 100, 100, 100};
    check(SDL_SetRenderClipRect(&renderer, &clip));
    check(SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_ADD));
    check(SDL_SetRenderDrawColorFloat(&renderer, .1f, .2f, .3f, .4f));
    draw(camera);
    SDL_Rect actual;
    SDL_BlendMode blend;
    float r, g, b, a;
    check(SDL_GetRenderClipRect(&renderer, &actual));
    check(SDL_GetRenderDrawBlendMode(&renderer, &blend));
    check(SDL_GetRenderDrawColorFloat(&renderer, &r, &g, &b, &a));
    require(SDL_RenderClipEnabled(&renderer) && SDL_RectsEqual(&clip, &actual) && blend == SDL_BLENDMODE_ADD &&
                r == .1f && g == .2f && b == .3f && a == .4f,
            "Draw changed caller render state");
    frame = read(renderer);
    pixel(*frame, 150, 150, colours[3]);
    pixel(*frame, 99, 150, {3, 5, 7});
    pixel(*frame, 200, 150, {3, 5, 7});
    const SDL_Rect outside{0, 0, 10, 10};
    check(SDL_SetRenderClipRect(&renderer, &outside));
    draw(camera);
    check(SDL_GetRenderClipRect(&renderer, &actual));
    require(SDL_RectsEqual(&outside, &actual), "Empty intersection changed clip");
    check(SDL_SetRenderClipRect(&renderer, nullptr));
    frame = read(renderer);
    pixel(*frame, 5, 5, {3, 5, 7});
    check(SDL_RenderPresent(&renderer));
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("Usage: world-map-viewport-contract ROOT ordinary|defcon draw|reject PAN_SCRIPT");
        geometry();
        customCamera();
        const std::string_view script(argv[4]);
        edgePan(std::filesystem::path(std::u8string(script.begin(), script.end())));
        check(SDL_Init(SDL_INIT_VIDEO));
        struct Quit {
            ~Quit() { SDL_Quit(); }
        } quit;
        std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
            SDL_CreateWindow("Expanded map viewport check", 1024, 768, 0), SDL_DestroyWindow);
        check(bool(window));
        std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
            SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
        check(bool(renderer));
        std::cout << "Renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
        const std::string root(argv[1]);
        rendering(*renderer, std::filesystem::path(std::u8string(root.begin(), root.end())),
                  std::string_view(argv[2]) == "defcon", std::string_view(argv[3]) == "reject");
        std::cout << "Expanded map viewport checks passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Expanded map viewport: " << error.what() << '\n';
        return 1;
    }
}
