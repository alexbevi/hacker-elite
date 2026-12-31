// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/application.h"
#include "engine/event_pump.h"
#include "engine/pointer_input.h"
#include "engine/sdl_display.h"
#include "content/sha256.h"
#include "scripts/program.h"
#include "ui/text_renderer.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cstring>
#include <iostream>
#include <memory>
#include <sstream>
#include <type_traits>

namespace {
using namespace HackerElite::Engine;
using HackerElite::Rgb;
using HackerElite::TextRenderer;

void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}

using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
using Textures = std::map<std::string, Texture, std::less<>>;

std::uint32_t bmpWord(std::string_view bytes, std::size_t offset) {
    std::uint32_t value;
    std::memcpy(&value, bytes.data() + offset, sizeof(value));
    return SDL_Swap32LE(value);
}

bool supportedBmp(std::string_view bytes) {
    constexpr std::uint32_t headerSize = 54;
    if (bytes.size() < headerSize || !bytes.starts_with("BM") ||
        bmpWord(bytes, 10) != headerSize || bmpWord(bytes, 14) != 40 ||
        bmpWord(bytes, 26) != 0x00180001 || bmpWord(bytes, 30) != 0)
        return false;
    const auto width = bmpWord(bytes, 18);
    const auto height = bmpWord(bytes, 22);
    if (width < 1 || width > 2048 || height < 1 || height > 2048) return false;
    const auto rowBytes = (width * 3 + 3) & ~3u;
    return bytes.size() == headerSize + rowBytes * height;
}

Textures loadTextures(SDL_Renderer *renderer, const Pack &pack) {
    Textures textures;
    for (const auto &[id, bytes] : pack.images) {
        if (!supportedBmp(bytes)) throw std::runtime_error("Unsupported BMP for entry image " + id);
        auto *io = SDL_IOFromConstMem(bytes.data(), bytes.size());
        check(io != nullptr);
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(SDL_LoadBMP_IO(io, true), SDL_DestroySurface);
        check(bool(surface));
        Texture texture(SDL_CreateTextureFromSurface(renderer, surface.get()), SDL_DestroyTexture);
        check(bool(texture));
        check(SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_NEAREST));
        textures.emplace(id, std::move(texture));
    }
    return textures;
}

using TextRenderers = std::map<std::string, TextRenderer, std::less<>>;

void drawText(SDL_Renderer *renderer, TextRenderer &text, const TextDraw &item) {
    const auto &bounds = item.bounds;
    const SDL_Rect clip{bounds.x, bounds.y, bounds.w, bounds.h};
    const Rgb color{static_cast<std::uint8_t>(item.rgb >> 16), static_cast<std::uint8_t>(item.rgb >> 8),
                    static_cast<std::uint8_t>(item.rgb)};
    check(SDL_SetRenderClipRect(renderer, &clip));
    text.drawShaped(std::span(&item.run, 1), item.x, item.baseline, color);
    check(SDL_SetRenderClipRect(renderer, nullptr));
}

void draw(SDL_Renderer *renderer, const Frame &frame, const Textures &textures, TextRenderers &text) {
    check(SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255));
    check(SDL_RenderClear(renderer));
    for (const auto &command : frame.draws) {
        std::visit([&](const auto &item) {
            const auto &bounds = item.bounds;
            const SDL_FRect area{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
            if constexpr (std::is_same_v<std::decay_t<decltype(item)>, Rectangle>) {
                const int rgb = item.rgb;
                check(SDL_SetRenderDrawColor(renderer, rgb >> 16, (rgb >> 8) & 255, rgb & 255, 255));
                check(SDL_RenderFillRect(renderer, &area));
            } else if constexpr (std::is_same_v<std::decay_t<decltype(item)>, ImageDraw>) {
                check(SDL_RenderTexture(renderer, textures.at(item.id).get(), nullptr, &area));
            } else {
                drawText(renderer, text.at(item.font), item);
            }
        }, command);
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

std::optional<Input> normalize(const SDL_Event &event, SDL_WindowID window) {
    if (classifyCloseEvent(event, window) == CloseEvent::Requested) return Input{"quit"};
    if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) return Input{"key", SDL_GetKeyName(event.key.key)};
    return {};
}

struct ReplayStep {
    std::optional<Input> input;
    bool repaint = false;
};

ReplayStep replay(const Pack &pack, const Application &app, std::uint64_t &ticks,
                  SDL_WindowID window, PointerInput &pointer) {
    std::string line, kind;
    if (!std::getline(std::cin, line)) throw std::runtime_error("Replay ended before close");
    std::istringstream stream(line);
    stream >> kind;
    if (kind == "repaint") return {std::nullopt, true};
    SDL_Event event{};
    if (kind == "wake" && app.wake) {
        ticks = *app.wake;
        return {Input{"wake"}};
    }
    if (kind == "quit") event.type = SDL_EVENT_QUIT;
    if (kind == "key") {
        std::string key;
        stream >> key;
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.key = SDL_GetKeyFromName(key.c_str());
        if (!event.key.key) throw std::runtime_error("Unknown replay key");
    }
    if (kind == "click" || (pointer.gestures() && (kind == "press" || kind == "move"))) {
        SDL_Point point{};
        if (!(stream >> point.x >> point.y)) throw std::runtime_error("Invalid replay coordinates");
        if (!pointer.gestures()) return {Input{"click", {}, point.x, point.y}};

        auto phase = PointerPhase::Release;
        if (kind == "press") phase = PointerPhase::Press;
        else if (kind == "move") phase = PointerPhase::Move;
        const bool inside = point.x >= 0 && point.y >= 0 && point.x < pack.width && point.y < pack.height;
        return {pointer.route(phase, point, inside)};
    }
    if (kind == "cancel" && pointer.gestures()) return {pointer.cancel()};
    if (auto input = normalize(event, window)) return {std::move(input)};
    throw std::runtime_error("Invalid replay event or missing wake");
}

void run(const Pack &pack, SaveFile &save, bool scripted) {
    const SdlDisplay display(pack.id.c_str(), pack.width, pack.height, scripted ? SDL_WINDOW_HIDDEN : 0,
                             SdlDisplay::Canvas{pack.width, pack.height});
    auto *window = display.window();
    const auto windowId = SDL_GetWindowID(window);
    auto *renderer = display.renderer();
    const auto textures = loadTextures(renderer, pack);
    TextRenderers text;
    for (const auto &[id, font] : pack.fonts) text.try_emplace(id, *renderer, *font);

    std::uint64_t ticks = scripted ? 0 : SDL_GetTicks();
    auto app = open(pack, save.restore(pack), ticks);
    PointerInput pointer(app.pointerEvents);
    const auto present = [&] {
        if (scripted) std::cout << frameDigest(renderer) << std::endl;
        check(SDL_RenderPresent(renderer));
    };
    const auto repaint = [&] {
        draw(renderer, *app.frame, textures, text);
        present();
    };
    repaint();
    const auto dispatch = [&](const Input &input) {
        auto next = prepare(pack, app, input, ticks);
        const bool redraw = next.frame != app.frame;
        if (redraw) draw(renderer, *next.frame, textures, text);
        if (next.closing) {
            try {
                save.commit(pack, next.world);
            } catch (const std::exception &) {
                if (scripted) throw;
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Save failed", "Could not save. The application is still open.", window);
                repaint();
                return;
            }
        }
        app = std::move(next);
        if (redraw) present();
    };
    while (!app.closing) {
        if (scripted) {
            const auto step = replay(pack, app, ticks, windowId, pointer);
            if (step.input) dispatch(*step.input);
            if (step.repaint) repaint();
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
                if (windowNeedsRedraw(next, windowId)) repaint();
                if (const auto input = pointer.fromWindow(*renderer, windowId, next))
                    dispatch(*input);
                else if (const auto input = normalize(next, windowId))
                    dispatch(*input);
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
        const auto *base = SDL_GetBasePath();
        check(base != nullptr);
        const auto directory = path(base);
        const auto localData = directory / "icu/icudt79l.dat";
        const auto installedData = (directory / "../share/hacker-elite/icu/icudt79l.dat").lexically_normal();
        const auto pack = loadPack(path(argv[1]), std::filesystem::is_regular_file(localData) ? localData : installedData);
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
