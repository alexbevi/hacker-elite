// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/desktop.h"
#include "scripts/program.h"
#include <algorithm>

namespace HackerElite::Test::Scenario {
inline void check(bool value) {
    if (!value) throw std::runtime_error(SDL_GetError());
}
inline void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
inline std::string utf8(const std::filesystem::path &path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}
using Args = std::span<const ScriptValue>;
using enum ScriptKind;
inline const std::string &text(const ScriptValue &v) { return std::get<std::string>(v); }
inline std::int64_t number(const ScriptValue &v) { return std::get<std::int64_t>(v); }

inline std::string leaf(std::string name) {
    if (name.empty() || name == "." || name == ".." || name.find_first_not_of(
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-") != name.npos)
        throw std::invalid_argument("Expected a fixture name");
    return name;
}

template<class T>
class Snapshots {
    std::vector<T> values;
public:
    const T &at(std::size_t id) const { return values.at(id - 1); }
    std::int64_t capture(T value) {
        auto it = std::ranges::find(values, value);
        if (it != values.end()) return it - values.begin() + 1;
        values.push_back(std::move(value));
        return values.size();
    }
};

struct DesktopInput {
    SDL_Renderer *renderer;
    SDL_Window *window;
    Desktop *desktop;
    std::uint32_t &now;
    Snapshots<std::shared_ptr<Button>> controls;

    auto button(const std::string &id) {
        auto b = desktop->buttons().get(id);
        if (!b) throw std::runtime_error("Missing " + id + ": " + desktop->takeError().value_or("no controller error"));
        return b;
    }

    void point(float x, float y, bool release) {
        SDL_Event motion{};
        motion.type = SDL_EVENT_MOUSE_MOTION;
        motion.motion.windowID = SDL_GetWindowID(window);
        check(SDL_RenderCoordinatesToWindow(renderer, x, y, &motion.motion.x, &motion.motion.y));
        desktop->event(motion, ++now);
        if (release) mouseButton(motion.motion.x, motion.motion.y, false);
    }

    void mouse(const std::string &id, bool down) {
        const auto b = button(id);
        const float x = b->bounds.x + 1.f, y = b->bounds.y + 1.f;
        if (down) point(x, y, false);
        float windowX, windowY;
        check(SDL_RenderCoordinatesToWindow(renderer, x, y, &windowX, &windowY));
        mouseButton(windowX, windowY, down);
    }

    void mouseButton(float x, float y, bool down) {
        SDL_Event event{};
        event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.windowID = SDL_GetWindowID(window);
        event.button.button = SDL_BUTTON_LEFT;
        event.button.x = x;
        event.button.y = y;
        desktop->event(event, ++now);
    }

    void textInput(const std::string &value, bool foreign) {
        SDL_Event event{};
        event.type = SDL_EVENT_TEXT_INPUT;
        event.text.windowID = SDL_GetWindowID(window) + foreign;
        event.text.text = value.c_str();
        desktop->event(event, ++now);
    }

    auto frame() {
        desktop->draw();
        auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
            SDL_RenderReadPixels(renderer, nullptr), SDL_DestroySurface);
        check(bool(pixels));
        return pixels;
    }

    template<class Match>
    std::int64_t count(Args a, Match match) {
        auto pixels = frame();
        std::int64_t total = 0;
        for (int y = number(a[1]); y < number(a[1]) + number(a[3]); ++y) {
            for (int x = number(a[0]); x < number(a[0]) + number(a[2]); ++x) {
                Uint8 r, g, b, alpha;
                check(SDL_ReadSurfacePixel(pixels.get(), x, y, &r, &g, &b, &alpha));
                if (match(r, g, b)) ++total;
            }
        }
        return total;
    }

    std::vector<ScriptHostFunction> bindings(const Theme &theme, const std::filesystem::path &root,
                                             const std::string &development) {
        return {
            {"select_manifest", {String, String}, Nil, [&root](Args a) -> ScriptValue {
                const auto pack = root / leaf(text(a[0]));
                std::filesystem::copy_file(pack / (leaf(text(a[1])) + ".json"), pack / "manifest.json",
                                           std::filesystem::copy_options::overwrite_existing);
                return {};
            }},
            {"manifest", {String}, Nil, [&root, development](Args a) -> ScriptValue {
                require(!development.empty(), "No development pack");
                const auto name = leaf(text(a[0])) + ".json";
                const auto pack = root / development;
                std::filesystem::copy_file(std::filesystem::exists(pack / name) ? pack / name : root / name, pack / "manifest.json",
                                           std::filesystem::copy_options::overwrite_existing);
                return {};
            }},
            {"contains", {String, String}, Boolean, [](Args a) {
                return text(a[0]).find(text(a[1])) != std::string::npos;
            }},
            {"point_at", {String}, Nil, [this](Args a) -> ScriptValue {
                const auto bounds = button(text(a[0]))->bounds;
                point(bounds.x + 1.f, bounds.y + 1.f, false);
                return {};
            }},
            {"mouse", {String, Boolean}, Nil, [this](Args a) -> ScriptValue {
                mouse(text(a[0]), std::get<bool>(a[1]));
                return {};
            }},
            {"focus_lost", {}, Nil, [this](Args) -> ScriptValue {
                SDL_Event event{};
                event.type = SDL_EVENT_WINDOW_FOCUS_LOST;
                event.window.windowID = SDL_GetWindowID(window);
                desktop->event(event, ++now);
                return {};
            }},
            {"preedit", {String, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                SDL_Event event{};
                event.type = SDL_EVENT_TEXT_EDITING;
                event.edit.windowID = SDL_GetWindowID(window);
                event.edit.text = text(a[0]).c_str();
                event.edit.start = number(a[1]);
                event.edit.length = number(a[2]);
                desktop->event(event, ++now);
                return {};
            }},
            {"text_input", {String}, Nil, [this](Args a) -> ScriptValue {
                textInput(text(a[0]), false);
                return {};
            }},
            {"foreign_text", {String}, Nil, [this](Args a) -> ScriptValue {
                textInput(text(a[0]), true);
                return {};
            }},
            {"tooltip", {String}, String, [this](Args a) { return button(text(a[0]))->tooltip; }},
            {"sound_events", {String}, String, [this](Args a) {
                std::string events;
                for (const auto &command : desktop->takeSoundCommands()) {
                    if (std::visit([](const auto &sound) { return sound.resource; }, command) != text(a[0])) continue;
                    if (!events.empty()) events += " ";
                    events += std::holds_alternative<CacheSound>(command) ? "cache" : "play";
                }
                return events;
            }},
            {"sounds", {String, Integer}, Integer, [this](Args a) -> std::int64_t {
                return std::ranges::count_if(desktop->takeSoundCommands(), [&](const auto &command) {
                    const auto *sound = std::get_if<PlaySound>(&command);
                    return sound && sound->resource == text(a[0]) &&
                           (number(a[1]) < 0 || sound->gain == number(a[1]) / 100.f);
                });
            }},
            {"key", {String, Boolean}, Nil, [this](Args a) -> ScriptValue {
                SDL_Event event{};
                event.type = SDL_EVENT_KEY_DOWN;
                event.key.windowID = SDL_GetWindowID(window) + std::get<bool>(a[1]);
                auto key = text(a[0]);
                if (key.starts_with("Ctrl+Shift+")) {
                    event.key.mod = SDL_KMOD_CTRL | SDL_KMOD_SHIFT;
                    key.erase(0, 11);
                } else if (key.starts_with("Ctrl+Alt+")) {
                    event.key.mod = SDL_KMOD_CTRL | SDL_KMOD_ALT;
                    key.erase(0, 9);
                } else if (key.starts_with("Shift+Alt+")) {
                    event.key.mod = SDL_KMOD_SHIFT | SDL_KMOD_ALT;
                    key.erase(0, 10);
                } else if (key.starts_with("Shift+")) {
                    event.key.mod = SDL_KMOD_SHIFT;
                    key.erase(0, 6);
                } else if (key.starts_with("Alt+")) {
                    event.key.mod = SDL_KMOD_ALT;
                    key.erase(0, 4);
                } else if (key.starts_with("Ctrl+")) {
                    event.key.mod = SDL_KMOD_CTRL;
                    key.erase(0, 5);
                }
                event.key.key = SDL_GetKeyFromName(key.c_str());
                check(event.key.key != SDLK_UNKNOWN);
                desktop->event(event, ++now);
                return {};
            }},
            {"advance", {Integer}, Nil, [this](Args a) -> ScriptValue {
                now += number(a[0]);
                desktop->update(now);
                desktop->draw();
                check(SDL_RenderPresent(renderer));
                return {};
            }},
            {"tick", {Integer}, Nil, [this](Args a) -> ScriptValue {
                desktop->update(now += number(a[0]));
                return {};
            }},
            {"find_control", {String, String}, String, [this](Args a) -> std::string {
                for (const auto &row : desktop->buttons().drawing())
                    if (row.button->id().starts_with(text(a[0])) && row.button->caption.starts_with(text(a[1])))
                        return row.button->id();
                return {};
            }},
            {"unlocked", {}, Integer, [this](Args) -> std::int64_t {
                auto *grid = desktop->currentCypher();
                if (!grid) return -1;
                return grid->unlocked();
            }},
            {"lock_cells", {Integer}, Nil, [this](Args a) -> ScriptValue {
                auto *grid = desktop->currentCypher();
                require(grid, "No current challenge");
                grid->lockCypher(number(a[0]));
                return {};
            }},
            {"exists", {String}, Boolean, [this](Args a) { return bool(desktop->buttons().get(text(a[0]))); }},
            {"control", {String}, Integer, [this](Args a) { return controls.capture(button(text(a[0]))); }},
            {"caption", {String}, String, [this](Args a) { return button(text(a[0]))->caption; }},
            {"bounds", {String, String}, Integer, [this](Args a) -> std::int64_t {
                auto rect = button(text(a[0]))->bounds;
                const auto &axis = text(a[1]);
                if (axis == "x") return rect.x;
                if (axis == "y") return rect.y;
                if (axis == "w") return rect.w;
                if (axis == "h") return rect.h;
                throw std::invalid_argument("Unknown dimension");
            }},
            {"activate_retired", {Integer}, Nil, [this](Args a) -> ScriptValue {
                const auto &old = controls.at(number(a[0]));
                require(!desktop->buttons().contains(old), "Control is still active");
                ButtonManager retired;
                ButtonManager::Replacement attachment(retired, {});
                const std::array buttons{old};
                attachment.attach(buttons);
                attachment.commit();
                retired.activate(old->id());
                return {};
            }},
            {"activate", {String}, Nil, [this](Args a) -> ScriptValue {
                desktop->buttons().activate(text(a[0]));
                return {};
            }},
            {"reserve", {String}, Nil, [this](Args a) -> ScriptValue {
                desktop->buttons().add(text(a[0]), {0, 0, 1, 1});
                return {};
            }},
            {"release", {String}, Nil, [this](Args a) -> ScriptValue {
                desktop->buttons().remove(text(a[0]));
                return {};
            }},
            {"interact", {String, String}, Nil, [this](Args a) -> ScriptValue {
                auto &buttons = desktop->buttons();
                if (text(a[0]) == "reset") buttons.resetInteraction();
                else if (text(a[0]) == "hover") buttons.highlight(button(text(a[1])));
                else if (text(a[0]) == "press") buttons.press(button(text(a[1])));
                else throw std::invalid_argument("Unknown interaction");
                return {};
            }},
            {"rgb", {Integer, Integer}, Integer, [this](Args a) -> std::int64_t {
                Uint8 r, g, b, alpha;
                check(SDL_ReadSurfacePixel(frame().get(), number(a[0]), number(a[1]), &r, &g, &b, &alpha));
                return (r << 16) | (g << 8) | b;
            }},
            {"color", {String}, Integer, [&theme](Args a) -> std::int64_t {
                const auto c = theme.color(text(a[0])).rgb();
                return (c.r << 16) | (c.g << 8) | c.b;
            }},
            {"modal", {}, Boolean, [this](Args) { return desktop->messages().visible(); }},
            {"dismiss", {}, Nil, [this](Args) -> ScriptValue {
                desktop->messages().close();
                return {};
            }},
            {"diagnostic", {}, String, [this](Args) { return desktop->takeError().value_or(""); }},
            {"ink", {Integer, Integer, Integer, Integer, Integer}, Integer, [this](Args a) {
                const auto level = number(a[4]);
                return count(a, [=](int r, int g, int b) { return r > level && g > level && b > level; });
            }},
            {"pixels", {Integer, Integer, Integer, Integer, String}, Integer, [this, &theme](Args a) {
                const auto color = theme.color(text(a[4])).rgb();
                return count(a, [=](int r, int g, int b) {
                    return std::abs(r - color.r) <= 3 && std::abs(g - color.g) <= 3 && std::abs(b - color.b) <= 3;
                });
            }},
            {"capture", {String}, Nil, [this, &root](Args a) -> ScriptValue {
                check(SDL_SaveBMP(frame().get(), utf8(root / (leaf(text(a[0])) + ".bmp")).c_str()));
                return {};
            }}
        };
    }
};
} // namespace HackerElite::Test::Scenario
