// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/task_window.h"
#include <algorithm>
#include <memory>
#include <ranges>
#include <vector>

namespace HackerElite {
class TaskWindows {
    template<class Predicate>
    auto matching(Predicate predicate) const {
        return _windows
             | std::views::filter([predicate](const auto &window) { return predicate(*window); })
             | std::views::transform([](const auto &window) { return window.get(); });
    }

public:
    TaskWindows() {
        _windows.reserve(TaskCpuPolicy::maxTasks);
        _stacking.reserve(TaskCpuPolicy::maxTasks);
    }

    void add(std::unique_ptr<TaskWindow> window) {
        _stacking.push_back(window.get());
        try {
            _windows.push_back(std::move(window));
        } catch (...) {
            _stacking.pop_back();
            throw;
        }
    }

    TaskWindow *find(TaskHandle task) const {
        const auto found = std::ranges::find_if(_windows, [task](const auto &window) { return window->task() == task; });
        return found == _windows.end() ? nullptr : found->get();
    }

    TaskWindow *layoutOwner(const std::shared_ptr<Button> &control) const {
        const auto found = std::ranges::find_if(_windows, [&](const auto &window) {
            return window->ownsLayoutControl(control);
        });
        return found == _windows.end() ? nullptr : found->get();
    }

    template<class Window>
    auto ofType() const {
        return _windows
             | std::views::transform([](const auto &window) { return dynamic_cast<Window *>(window.get()); })
             | std::views::filter([](const auto *window) { return window != nullptr; });
    }

    void prepareInput(std::string_view phase, std::uint32_t now) {
        for (auto *window : matching([phase](const TaskWindow &window) {
            return window.inputPreparationPhase() == phase;
        })) {
            window->prepareInput(now);
        }
    }

    auto inputWindows(TaskInputSlot slot) const {
        return matching([slot](const TaskWindow &window) { return window.inputSlot() == slot; });
    }

    auto updating(std::string_view phase) const {
        return matching([phase](const TaskWindow &window) { return window.updateService().phase == phase; });
    }

    auto pointerCaptures() const {
        return matching([](const TaskWindow &window) { return window.capturingPointer() && window.active(); });
    }

    bool empty() const { return _windows.empty(); }
    TaskHandle frontTask() const { return _stacking.empty() ? TaskHandle{} : _stacking.back()->task(); }

    bool animating() const {
        return std::ranges::any_of(_windows, [](const auto &window) { return window->animating(); });
    }

    void draw() {
        for (auto *window : _stacking)
            window->draw();
    }

    void raise() {
        for (auto *window : _stacking)
            window->raise();
    }

    enum class StackPlacement { Front, Back };

    void place(TaskHandle task, StackPlacement placement) {
        auto *window = find(task);
        const auto found = std::ranges::find(_stacking, window);
        if (found == _stacking.end()) return;
        if (placement == StackPlacement::Front)
            std::rotate(found, found + 1, _stacking.end());
        else
            std::rotate(_stacking.begin(), found, found + 1);
    }

    void remove(TaskHandle task) {
        eraseIf([task](const TaskWindow &window) { return window.task() == task; });
    }

    void removeInactive(std::string_view phase) {
        eraseIf([phase](const TaskWindow &window) {
            return window.updateService().phase == phase && !window.active();
        });
    }

    void clear() {
        _stacking.clear();
        _windows.clear();
    }

private:
    template<class Predicate>
    void eraseIf(Predicate predicate) {
        for (auto it = _windows.begin(); it != _windows.end();) {
            if (!predicate(**it)) {
                ++it;
                continue;
            }
            std::erase(_stacking, it->get());
            it = _windows.erase(it);
        }
    }

    std::vector<std::unique_ptr<TaskWindow>> _windows;
    // Raising changes stacking without changing service order.
    std::vector<TaskWindow *> _stacking;
};
} // namespace HackerElite
