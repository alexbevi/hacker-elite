// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/button_background.h"
#include "ui/remote_text.h"
#include <functional>

namespace HackerElite {
struct MailPickerRow {
    std::optional<std::size_t> key;
    RemoteText label;
    std::string tooltip;
    std::uint32_t duration;
};
struct MailPickerLayout {
    std::string prefix;
    SDL_Rect anchor;
    int spacing;
};
class MailPicker {
public:
    // Shared renderer/fonts/controls outlive the picker. Labels are prepared at the anchor.
    MailPicker(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, ButtonManager &buttons,
               MailPickerLayout layout, std::vector<MailPickerRow> rows, std::uint32_t now,
               std::function<void(std::size_t)> selected);
    ~MailPicker();
    MailPicker(const MailPicker &) = delete;
    MailPicker &operator=(const MailPicker &) = delete;
    void update(std::uint32_t now);
    void draw();
    bool animating() const;
    bool registered() const;
    std::vector<std::shared_ptr<Button>> registrations() const;

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
