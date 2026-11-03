// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <SDL3/SDL.h>
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {

enum class PointerAction { Move, Down, Up };
enum class ButtonState { Normal, Highlighted, Pressed };

class Button {
public:
    using Callback = std::function<void(Button &)>;
    Button(const Button &) = delete;
    Button &operator=(const Button &) = delete;
    const std::string &id() const { return _id; }
    void on(PointerAction action, Callback callback);
    SDL_Rect bounds;
    std::string caption, tooltip;

private:
    friend class ButtonManager;
    Button(std::string id, SDL_Rect rect) : bounds(rect), _id(std::move(id)) {}
    std::string _id;
    std::array<std::shared_ptr<Callback>, 3> _callbacks;
};

struct ButtonPresentation {
    std::shared_ptr<const Button> button;
    ButtonState state;
};

class ButtonManager {
public:
    // Owner thread. Default callbacks borrow this stable manager.
    ButtonManager() = default;
    ButtonManager(const ButtonManager &) = delete;
    ButtonManager &operator=(const ButtonManager &) = delete;
    std::shared_ptr<Button> add(std::string id, SDL_Rect bounds);
    std::shared_ptr<Button> get(std::string_view id) const;
    bool contains(const std::shared_ptr<Button> &button) const;
    void remove(std::string_view id);
    // Identity check prevents stale screen owners from removing a replacement registration.
    void remove(const std::shared_ptr<Button> &button);
    void clear();
    bool pointer(PointerAction action, int x, int y);
    void activate(std::string_view id);
    void makeEditable(std::string_view id);
    bool editable(std::string_view id) const;
    void highlightNextEditable();
    std::shared_ptr<Button> highlighted() const { return _highlighted.lock(); }
    // Whole-second native cursor clock. Only eligible text draws advance it.
    bool cursorVisible(std::int64_t now);
    // Copies the event before SDL conversion. Only this renderer's window and left-button
    // input participate. Motion still updates hover while a button is held.
    bool event(SDL_Renderer &renderer, SDL_Event event);
    ButtonState state(const std::shared_ptr<Button> &button) const;
    std::vector<ButtonPresentation> drawing() const;
    const std::string &tooltip() const { return _tooltip; }

private:
    std::vector<std::shared_ptr<Button>> _buttons;
    std::vector<std::string> _editable;
    std::int64_t _cursorDeadline = 0;
    std::weak_ptr<Button> _highlighted, _pressed;
    std::string _tooltip;
};

} // namespace HackerElite
