// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/record.h"
#include "scripts/program.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace HackerElite {

class BehaviorInstance;
class ContentSet;

std::uint32_t statefulPackSchema(const ContentSet &content, std::string_view target);

struct StatefulPackEvent {
    std::string_view name, payload;
    std::uint32_t deadline;
};

class StatefulPackHandler {
public:
    StatefulPackHandler(const ContentSet &content, std::string_view target, PackRecord &record,
                        std::function<void(std::string, std::string, std::uint32_t)> schedule,
                        ScriptCancellation cancellation);
    ~StatefulPackHandler();
    StatefulPackHandler(const StatefulPackHandler &) = delete;
    StatefulPackHandler &operator=(const StatefulPackHandler &) = delete;

    void migrate(std::uint32_t schema, std::uint32_t now);
    void dispatch(StatefulPackEvent event, std::uint32_t now);
    void validate();
    void accept(std::string_view name, std::string_view payload);

private:
    void write(std::string_view entry, std::span<const ScriptValue> args);

    PackRecord &_record;
    ScriptCancellation _cancellation;
    std::int64_t _earliest = 0;
    bool _writing = false;
    std::unique_ptr<BehaviorInstance> _rule;
};

}
