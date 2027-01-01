// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/task_registry.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

union SDL_Event;

namespace HackerElite {
class Button;
class ContentSet;
enum class TaskInputSlot { None, Document, FileTool, AddressEditor };
enum class TaskWindowAction { Select, Close };
enum class TaskWindowCommand { Select, Raise, SelectAndRaise, Close };
using TaskWindowActionHandler = std::function<bool(const ContentSet &, TaskWindowAction)>;

struct TaskWindowService {
    std::string_view phase;
    std::string_view diagnostic{};
};

class TaskWindow {
public:
    virtual ~TaskWindow() = default;
    virtual TaskHandle task() const = 0;
    virtual bool active() const = 0;
    virtual bool animating() const { return false; }
    virtual bool followsPointer() const { return false; }
    virtual void onFocusSelection() {}
    virtual TaskWindowService updateService() const { return {}; }
    virtual void serviceUpdate(std::uint32_t, bool) {}
    virtual std::string_view inputPreparationPhase() const { return {}; }
    virtual void prepareInput(std::uint32_t) {}
    virtual TaskInputSlot inputSlot() const { return TaskInputSlot::None; }
    virtual bool inputEvent(const SDL_Event &, std::uint32_t) { return false; }
    virtual bool capturingPointer() const { return false; }
    virtual void pointerEvent(const SDL_Event &, bool) {}
    std::string_view capability() const { return _capability; }
    std::string_view role() const { return _role; }
    void setRouting(std::string capability, std::string role) noexcept {
        _capability = std::move(capability);
        _role = std::move(role);
    }
    const ContentSet &actionSelection(const ContentSet &fallback) const {
        return _actionSelection ? *_actionSelection : fallback;
    }
    void setActionSelection(std::shared_ptr<const ContentSet> selection) noexcept {
        _actionSelection = std::move(selection);
    }
    virtual void draw() = 0;
    virtual void raise() = 0;

private:
    std::string _capability, _role;
    std::shared_ptr<const ContentSet> _actionSelection;
};
class ReloadableTaskWindow : public TaskWindow {
public:
    virtual std::string_view layoutView() const = 0;
    virtual bool ownsLayoutControl(const std::shared_ptr<Button> &button) const = 0;
    virtual void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) = 0;
};
} // namespace HackerElite
