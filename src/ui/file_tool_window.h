// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/task_window.h"
#include "game/session_file_tool.h"
#include "resources/resources.h"
#include "ui/button_manager.h"
#include "ui/text_renderer.h"

namespace HackerElite {
// Native signed width, including masked x87 integer-indefinite for a zero divisor.
std::int32_t fileTaskProgressWidth(std::int32_t required, std::int32_t completed, std::int32_t extent = 120);
class MessageBox;
class Theme;
struct FileToolWindowOptions {
    std::function<void(FileToolCommand)> execute;
    std::function<std::optional<TaskWindowCommand>(const ContentSet &, TaskWindowAction)> resolveAction;
    std::function<void()> raise;
    std::function<void(const SessionState &, const std::function<void()> &)> publishWorld;
    std::function<void(std::optional<std::string_view>, const FileBank &, const std::function<void()> &)> publishFileBank;
    std::function<void(std::string_view, const std::string &)> reportViewFailure;
    MessageBox *messages = nullptr;
    const Theme *theme = nullptr;
};
class FileToolWindow : public ReloadableTaskWindow {
  public:
    // The Desktop owns the task lifetime and supplies published state. Destruction hides the window.
    FileToolWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                     const FontSet &fonts, const Resources &resources, ButtonManager &buttons, FileToolState state,
                     std::uint32_t now, bool localized, FileToolWindowOptions options, std::string layoutTarget,
                     std::shared_ptr<const ContentSet> accepted);
    std::string_view layoutView() const override;
    ~FileToolWindow() override;
    FileToolWindow(const FileToolWindow &) = delete;
    FileToolWindow &operator=(const FileToolWindow &) = delete;
    TaskHandle task() const override;
    std::shared_ptr<FileToolPresentation> presentation() const;
    void synchronize(std::optional<FileToolInteraction> state) noexcept;
    bool active() const override;
    bool ownsLayoutControl(const std::shared_ptr<Button> &button) const override;
    void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;
    bool animating() const override;
    void setEventTime(std::uint32_t now) noexcept;
    bool event(const SDL_Event &event);
    void update(std::uint32_t now, bool inputBlocked);
    void draw() override;
    void raise() override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
