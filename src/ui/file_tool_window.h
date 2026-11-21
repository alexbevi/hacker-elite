// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/button_manager.h"
#include "ui/text_renderer.h"

namespace HackerElite {
// Native signed width, including masked x87 integer-indefinite for a zero divisor.
std::int32_t fileTaskProgressWidth(std::int32_t required, std::int32_t completed);
enum class FileToolKind { Copier, Deleter, Decrypter, LogDeleter, LogUndeleter, LogModifier };
class MessageBox;
class Theme;
struct FileToolWindowOptions {
    FileToolKind kind = FileToolKind::Copier;
    std::function<void(const SessionState &, const std::function<void()> &)> publishWorld;
    std::function<void(std::optional<std::string_view>, const FileBank &, const std::function<void()> &)> publishFileBank;
    MessageBox *messages = nullptr;
    const Theme *theme = nullptr;
};
class FileToolWindow {
  public:
    // Services, session and objects borrowed by publishWorld outlive the view. Destruction hides it;
    // Close removes its task. Captions/movement are separate from game counters.
    FileToolWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                     const FontSet &fonts, const Resources &resources, ButtonManager &buttons, GameSession &session,
                     TaskHandle task, std::uint32_t now, bool localized, FileToolWindowOptions options = {});
    ~FileToolWindow();
    FileToolWindow(const FileToolWindow &) = delete;
    FileToolWindow &operator=(const FileToolWindow &) = delete;
    TaskHandle task() const;
    bool active() const;
    bool animating() const;
    void setEventTime(std::uint32_t now) noexcept;
    bool event(const SDL_Event &event);
    void update(std::uint32_t now, bool inputBlocked);
    void draw();
    void raise();

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
