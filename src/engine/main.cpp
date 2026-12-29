// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/application.h"
#include "engine/event_pump.h"
#include "content/sha256.h"
#include "scripts/program.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <iostream>
#include <memory>
#include <sstream>

namespace {
using namespace HackerElite::Engine;

void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}

void draw(SDL_Renderer *renderer, const Frame &frame) {
    check(SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255));
    check(SDL_RenderClear(renderer));
    for (const auto &r : frame.rectangles) {
        check(SDL_SetRenderDrawColor(renderer, r.rgb >> 16, (r.rgb >> 8) & 255, r.rgb & 255, 255));
        const SDL_FRect area{float(r.x), float(r.y), float(r.w), float(r.h)};
        check(SDL_RenderFillRect(renderer, &area));
    }
}

std::string frameDigest(SDL_Renderer *renderer) {
    using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
    Surface pixels(SDL_RenderReadPixels(renderer, nullptr), SDL_DestroySurface);
    check(bool(pixels));
    Surface rgb(SDL_ConvertSurface(pixels.get(), SDL_PIXELFORMAT_RGB24), SDL_DestroySurface);
    check(bool(rgb));
    std::string bytes;
    for (int y = 0; y < rgb->h; ++y)
        bytes.append(static_cast<const char *>(rgb->pixels) + y * rgb->pitch, rgb->w * 3);
    return HackerElite::ContentDetail::sha256(bytes);
}

std::optional<Input> normalize(const SDL_Event &event) {
    if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) return Input{"quit"};
    if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) return Input{"key", SDL_GetKeyName(event.key.key)};
    if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_LEFT)
        return Input{"click", {}, std::int64_t(event.button.x), std::int64_t(event.button.y)};
    return {};
}

Input replay(const Application &app, std::uint64_t &ticks) {
    std::string line, kind;
    if (!std::getline(std::cin, line)) throw std::runtime_error("Replay ended before close");
    std::istringstream stream(line);
    stream >> kind;
    SDL_Event event{};
    if (kind == "wake" && app.wake) {
        ticks = *app.wake;
        return {"wake"};
    }
    if (kind == "quit") event.type = SDL_EVENT_QUIT;
    if (kind == "key") {
        std::string key;
        stream >> key;
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.key = SDL_GetKeyFromName(key.c_str());
        if (!event.key.key) throw std::runtime_error("Unknown replay key");
    }
    if (kind == "click") {
        int x, y;
        if (!(stream >> x >> y)) throw std::runtime_error("Invalid replay coordinates");
        event.type = SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.x = float(x);
        event.button.y = float(y);
    }
    if (auto input = normalize(event)) return *input;
    throw std::runtime_error("Invalid replay event or missing wake");
}

void run(const Pack &pack, SaveFile &save, bool scripted) {
    struct Lifetime {
        ~Lifetime() { SDL_Quit(); }
    } lifetime;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow(pack.id.c_str(), pack.width, pack.height, scripted ? SDL_WINDOW_HIDDEN : 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), pack.width, pack.height, SDL_LOGICAL_PRESENTATION_LETTERBOX));

    std::uint64_t ticks = scripted ? 0 : SDL_GetTicks();
    auto app = open(pack, save.restore(pack), ticks);
    const auto present = [&] {
        if (scripted) std::cout << frameDigest(renderer.get()) << std::endl;
        check(SDL_RenderPresent(renderer.get()));
    };
    draw(renderer.get(), app.frame);
    present();
    const auto dispatch = [&](const Input &input) {
        auto next = prepare(pack, app, input, ticks);
        draw(renderer.get(), next.frame);
        if (next.closing) {
            try {
                save.commit(pack, next.world);
            } catch (const std::exception &) {
                if (scripted) throw;
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Save failed", "Could not save. The application is still open.", window.get());
                draw(renderer.get(), app.frame);
                present();
                return;
            }
        }
        app = std::move(next);
        present();
    };
    while (!app.closing) {
        if (scripted) {
            dispatch(replay(app, ticks));
            continue;
        }
        SDL_Event event{};
        ticks = SDL_GetTicks();
        std::optional<int> timeout;
        if (app.wake)
            timeout = static_cast<int>(*app.wake > ticks ? *app.wake - ticks : 0);
        const auto wait = waitForEvent(event, timeout);
        if (wait == EventWait::Failed) throw std::runtime_error(SDL_GetError());
        if (wait == EventWait::Received) {
            dispatchPendingEvents(event, [&](SDL_Event &next) {
                ticks = SDL_GetTicks();
                if (next.type == SDL_EVENT_WINDOW_EXPOSED) {
                    draw(renderer.get(), app.frame);
                    present();
                }
                if (next.type == SDL_EVENT_MOUSE_BUTTON_UP)
                    check(SDL_ConvertEventToRenderCoordinates(renderer.get(), &next));
                if (const auto input = normalize(next)) dispatch(*input);
                return !app.closing;
            });
        }
        ticks = SDL_GetTicks();
        if (!app.closing && app.wake && ticks >= *app.wake) dispatch({"wake"});
    }
}
}

int main(int argc, char **argv) {
    try {
        if (argc != 3 && !(argc == 4 && std::string_view(argv[3]) == "--replay"))
            throw std::runtime_error("Expected PACK SAVE [--replay]");
        const auto path = [](std::string_view text) {
            return std::filesystem::path(std::u8string(text.begin(), text.end()));
        };
        const auto pack = loadPack(path(argv[1]));
        SaveFile save(path(argv[2]));
        run(pack, save, argc == 4);
        return 0;
    } catch (const HackerElite::ScriptError &) {
        std::cerr << "Pack script failed\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
    }
    return 1;
}
