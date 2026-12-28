// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include <array>

namespace HackerElite {
enum class TaskTargetResponse { Keep, Complete, Reject, Deliver, DeliverAndTrace };

TaskTargetResponse selectTaskTargetResponse(const ContentSet &content, const ScriptCancellation &cancellation,
                                           std::string_view policy, const std::string &feature,
                                           const std::array<ScriptValue, 3> &args);
} // namespace HackerElite
