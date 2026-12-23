// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/application.h"
#include "engine/record_bindings.h"
#include "engine/state_key.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite::Engine {
namespace {
using Args = std::span<const ScriptValue>;
using Bindings = std::vector<ScriptHostFunction>;
using enum ScriptKind;

void require(bool condition, const char *reason) {
    if (!condition) throw std::runtime_error(reason);
}
std::int64_t number(const ScriptValue &value, std::int64_t min, std::int64_t max) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= min && n <= max, "Value outside supported range");
    return n;
}
void run(ScriptProgram &program, const char *entry, Args args) {
    require(std::holds_alternative<std::monostate>(program.invoke(entry, args)), "Expected nil result");
}

void validate(const Pack &pack, const World &world) {
    ScriptProgram rule(pack.simulation.code, pack.simulation.path, recordReaders(world.record));
    static const std::array<std::string, 5> exports{"migrate", "validate", "accepts", "command", "dispatch"};
    rule.requireExports(exports);
    require(std::get<bool>(rule.invoke("validate")), "Invalid pack record");
    for (const auto &event : world.events) {
        const std::array<ScriptValue, 2> args{event.name, event.payload};
        require(std::get<bool>(rule.invoke("accepts", args)), "Unrecognized scheduled event");
    }
}

void apply(const Pack &pack, World &world, const char *entry, Args args, std::int64_t earliest) {
    bool writing = true;
    auto host = recordBindings(world.record, writing, [&](std::string name, std::string payload, std::int64_t date) {
        require(date > 0 && date >= earliest && date <= UINT32_MAX && world.events.size() < World::maxEvents &&
                payload.size() <= PackRecord::maxTextBytes, "Invalid event or full queue");
        auto after = std::ranges::upper_bound(world.events, date, {}, &Event::deadline);
        world.events.insert(after, {std::move(name), std::move(payload), static_cast<std::uint32_t>(date)});
    });
    ScriptProgram rule(pack.simulation.code, pack.simulation.path, std::move(host));
    run(rule, entry, args);
}

void advance(const Pack &pack, World &world, std::uint32_t delta) {
    world.now += delta;
    const auto end = std::ranges::lower_bound(world.events, world.now, {}, &Event::deadline);
    std::vector<Event> due(world.events.begin(), end);
    world.events.erase(world.events.begin(), end);
    for (const auto &event : due) {
        const std::array<ScriptValue, 4> args{event.name, event.payload, std::int64_t(event.deadline), std::int64_t(world.now)};
        apply(pack, world, "dispatch", args, std::int64_t(event.deadline) + 1);
    }
}

Bindings projection(const World &world) {
    auto host = recordReaders(world.record);
    host.push_back({"now", {}, Integer, [&](Args) { return std::int64_t(world.now); }});
    host.push_back({"deadline", {}, Integer, [&](Args) {
        return std::int64_t(world.events.empty() ? 0 : world.events.front().deadline);
    }});
    return host;
}

Frame compose(const Pack &pack, const Application &app) {
    Frame frame;
    auto host = projection(app.world);
    host.push_back({"rect", {Integer, Integer, Integer, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
        const int x = number(args[0], 0, pack.width - 1);
        const int y = number(args[1], 0, pack.height - 1);
        const int width = number(args[2], 1, pack.width - x);
        const int height = number(args[3], 1, pack.height - y);
        const int rgb = number(args[4], 0, 0xffffff);
        frame.rectangles.push_back({x, y, width, height, rgb});
        return {};
    }});
    ScriptProgram view(pack.entry.code, pack.entry.path, std::move(host));
    run(view, "compose", std::array<ScriptValue, 1>{app.screen});
    return frame;
}

struct Command {
    std::string name, payload;
};

void route(const Pack &pack, Application &app, const Input *input, std::uint64_t ticks) {
    auto &world = app.world;
    std::optional<Command> command;
    std::uint32_t delta = 0;
    if (input && input->kind == "wake") app.wake.reset();
    auto host = projection(world);
    host.push_back({"wake", {Integer}, Nil, [&](Args args) -> ScriptValue {
        const auto delay = number(args[0], 0, INT32_MAX);
        if (delay) app.wake = ticks + delay;
        else app.wake.reset();
        return {};
    }});
    if (input) {
        host.push_back({"command", {String, String}, Nil, [&](Args args) -> ScriptValue {
            require(!command && !delta, "Expected one simulation request");
            command.emplace(std::get<std::string>(args[0]), std::get<std::string>(args[1]));
            require(validStateKey(command->name) && command->payload.size() <= PackRecord::maxTextBytes, "Invalid command");
            return {};
        }});
        host.push_back({"advance", {Integer}, Nil, [&](Args args) -> ScriptValue {
            require(!command && !delta, "Expected one simulation request");
            delta = number(args[0], 1, UINT32_MAX - world.now);
            return {};
        }});
        host.push_back({"close", {}, Nil, [&](Args) -> ScriptValue {
            app.closing = true;
            return {};
        }});
    }
    ScriptProgram view(pack.entry.code, pack.entry.path, std::move(host));
    if (input) {
        const std::array<ScriptValue, 5> args{app.screen, input->kind, input->key, input->x, input->y};
        app.screen = std::get<std::string>(view.invoke("handle", args));
    } else {
        static const std::array<std::string, 3> exports{"open", "handle", "compose"};
        view.requireExports(exports);
        app.screen = std::get<std::string>(view.invoke("open"));
    }
    if (command) {
        const std::array<ScriptValue, 3> args{command->name, command->payload, std::int64_t(world.now)};
        apply(pack, world, "command", args, world.now);
    }
    if (delta) advance(pack, world, delta);
    if (command || delta) validate(pack, world);
    app.frame = compose(pack, app);
}
}

Application open(const Pack &pack, World world, std::uint64_t ticks) {
    if (world.record.schema < pack.schema) {
        const std::array<ScriptValue, 2> args{std::int64_t(world.record.schema), std::int64_t(world.now)};
        apply(pack, world, "migrate", args, world.now);
        world.record.schema = pack.schema;
    }
    validate(pack, world);
    Application app;
    app.world = std::move(world);
    route(pack, app, nullptr, ticks);
    return app;
}

Application prepare(const Pack &pack, const Application &current, const Input &input, std::uint64_t ticks) {
    Application next{current.world, current.screen, {}, current.wake};
    route(pack, next, &input, ticks);
    return next;
}
}
