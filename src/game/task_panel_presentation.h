// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "content/catalog_set.h"
#include <cstdint>
#include <memory>

namespace HackerElite {

struct TaskPanelSignalStyle {
    std::int32_t steadyBelowMs;
    float steadyLevel;
    float pulseScale;
};

struct TaskPanelStatus {
    std::string_view phase;
    MessageArguments arguments;
};

class TaskPanelCommit {
public:
    virtual ~TaskPanelCommit() = default;
    virtual void publish() noexcept = 0;
};

class TaskPanelPresentation {
public:
    virtual ~TaskPanelPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<TaskPanelCommit> prepare(const TaskPanelStatus &status, bool cue) = 0;
};

} // namespace HackerElite
