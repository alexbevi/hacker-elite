// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "engine/record.h"
#include "scripts/program.h"

namespace HackerElite {
using ScheduleEvent = std::function<void(std::string, std::string, std::int64_t)>;

std::vector<ScriptHostFunction> recordReaders(const PackRecord &record);
std::vector<ScriptHostFunction> recordBindings(PackRecord &record, bool &writing, ScheduleEvent schedule);
}
