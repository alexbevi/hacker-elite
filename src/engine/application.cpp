// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/application.h"
#include "engine/entry_script.h"
#include "engine/event_queue.h"
#include "engine/record_bindings.h"
#include "engine/state_key.h"
#include "scripts/contract.h"
#include <algorithm>
#include <array>
#include <type_traits>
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
        require(validEventDeadline(date, earliest) && world.events.size() < World::maxEvents &&
                payload.size() <= PackRecord::maxTextBytes, "Invalid event or full queue");
        auto after = std::ranges::upper_bound(world.events, date, {}, &Event::deadline);
        world.events.insert(after, {std::move(name), std::move(payload), static_cast<std::uint32_t>(date)});
    });
    ScriptProgram rule(pack.simulation.code, pack.simulation.path, std::move(host));
    run(rule, entry, args);
}

void advance(const Pack &pack, World &world, std::uint32_t delta) {
    world.now += delta;
    const auto due = detachDuePrefix(world.events, world.now, &Event::deadline);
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

CanvasRect canvasRect(const Pack &pack, Args args) {
    const int x = number(args[0], 0, pack.width - 1);
    const int y = number(args[1], 0, pack.height - 1);
    const int width = number(args[2], 1, pack.width - x);
    const int height = number(args[3], 1, pack.height - y);
    return {x, y, width, height};
}

std::string hitRegion(const Frame &frame, const Input &input) {
    if (input.kind != "press" && input.kind != "move" && input.kind != "click") return {};
    for (auto region = frame.regions.rbegin(); region != frame.regions.rend(); ++region) {
        const auto &r = region->bounds;
        if (input.x >= r.x && input.x < r.x + r.w && input.y >= r.y && input.y < r.y + r.h)
            return region->id;
    }
    return {};
}

class ViewCatalog {
public:
    explicit ViewCatalog(const ContentDetail::Catalog &catalog) : _catalog(catalog) {}

    void bind(Bindings &host) {
        host.push_back(argument<std::string>("string_arg", String));
        host.push_back(argument<std::int64_t>("integer_arg", Integer));
        host.push_back(argument<double>("number_arg", Number));
        host.push_back({"format", {String}, String, [&](Args args) -> ScriptValue {
            const auto &key = std::get<std::string>(args[0]);
            const auto found = _catalog.find(key);
            require(found != _catalog.end(), "Unknown entry catalog key");
            const auto &entry = found->second;
            require(entry.formatter || _arguments.empty(), "Plain entry does not accept arguments");
            auto text = entry.formatter ? entry.formatter->format(_arguments) : entry.text;
            require(text.size() <= _remainingBytes, "Frame exceeds catalog output limit");
            _remainingBytes -= text.size();
            _arguments.clear();
            return text;
        }});
    }

    void finish() const {
        require(_arguments.empty(), "Unused view text arguments");
    }

private:
    template<class T>
    ScriptHostFunction argument(const char *operation, ScriptKind kind) {
        return {operation, {String, kind}, Nil, [this](Args values) -> ScriptValue {
            const auto &name = std::get<std::string>(values[0]);
            const auto &value = std::get<T>(values[1]);
            require(scriptIdentifier(name) && name.front() >= 'a' && name.front() <= 'z',
                    "Invalid view text argument name");
            if constexpr (std::is_same_v<T, std::string>)
                require(value.size() <= 4096, "View text argument exceeds size limit");
            require(_arguments.size() < 64 && _arguments.emplace(name, value).second,
                    "Too many or duplicate view text arguments");
            return {};
        }};
    }

    const ContentDetail::Catalog &_catalog;
    MessageArguments _arguments;
    std::size_t _remainingBytes = 65536;
};

std::shared_ptr<const Frame> compose(const Pack &pack, const Application &app) {
    auto frame = std::make_shared<Frame>();
    auto host = projection(app.world);
    ViewCatalog catalog(pack.catalog);
    catalog.bind(host);
    host.push_back({"rect", {Integer, Integer, Integer, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
        const auto bounds = canvasRect(pack, args.first<4>());
        const int rgb = number(args[4], 0, 0xffffff);
        frame->draws.emplace_back(Rectangle{bounds, rgb});
        return {};
    }});
    host.push_back({"image", {String, Integer, Integer, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
        const auto &id = std::get<std::string>(args[0]);
        require(pack.images.contains(id), "Unknown entry image");
        frame->draws.emplace_back(ImageDraw{canvasRect(pack, args.subspan(1)), id});
        return {};
    }});
    const auto findFont = [&](const std::string &id) -> const Font & {
        const auto font = pack.fonts.find(id);
        require(font != pack.fonts.end(), "Unknown entry font");
        return *font->second;
    };
    std::size_t textBytes = 4096;
    std::size_t glyphs = 4096;
    const auto shape = [&](Args args) {
        const auto &text = std::get<std::string>(args[1]);
        require(text.size() <= 512 && text.size() <= textBytes, "Frame exceeds text byte limit");
        textBytes -= text.size();
        const auto &direction = std::get<std::string>(args[2]);
        require(direction == "ltr" || direction == "rtl", "Expected a horizontal text direction");
        const auto &font = findFont(std::get<std::string>(args[0]));
        const RunProperties properties{direction == "ltr" ? TextDirection::LeftToRight : TextDirection::RightToLeft,
                                      std::get<std::string>(args[3]), std::get<std::string>(args[4])};
        auto run = font.shapeRun(text, properties);
        require(run.glyphs.size() <= glyphs, "Frame exceeds shaped glyph limit");
        glyphs -= run.glyphs.size();
        return ShapedParagraphRun{{0, text.size(), std::uint8_t(direction == "rtl"), properties.script}, std::move(run)};
    };
    host.push_back({"font_ascent", {String}, Integer, [&](Args args) -> ScriptValue {
        return std::int64_t(findFont(std::get<std::string>(args[0])).metrics().ascent);
    }});
    host.push_back({"font_height", {String}, Integer, [&](Args args) -> ScriptValue {
        return std::int64_t(findFont(std::get<std::string>(args[0])).metrics().height);
    }});
    host.push_back({"text_width", {String, String, String, String, String}, Integer, [&](Args args) -> ScriptValue {
        const auto advance = shape(args).shaped.advanceX;
        return advance / 64 + (advance % 64 > 0);
    }});
    host.push_back({"draw_text", {String, String, String, String, String, Integer, Integer, Integer,
                                  Integer, Integer, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
        const auto &id = std::get<std::string>(args[0]);
        const int x = number(args[5], -pack.width, pack.width);
        const int baseline = number(args[6], -pack.height, pack.height);
        const int rgb = number(args[7], 0, 0xffffff);
        const auto clip = canvasRect(pack, args.subspan(8));
        frame->draws.emplace_back(TextDraw{clip, id, x, baseline, rgb, shape(args)});
        return {};
    }});
    host.push_back({"region", {String, Integer, Integer, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
        const auto &id = std::get<std::string>(args[0]);
        require(validStateKey(id) && frame->regions.size() < Frame::maxHitRegions, "Invalid or full hit region list");
        require(std::ranges::find(frame->regions, id, &HitRegion::id) == frame->regions.end(),
                "Duplicate hit region ID");
        frame->regions.push_back({id, canvasRect(pack, args.subspan(1))});
        return {};
    }});
    auto view = pack.entry->activate(std::move(host));
    auto result = invokeView(*view, "compose", std::array<ScriptValue, 1>{app.screen});
    catalog.finish();
    require(std::holds_alternative<std::monostate>(result), "Expected nil result");
    return frame;
}

void route(const Pack &pack, Application &app, const Input *input, std::uint64_t ticks) {
    auto &world = app.world;
    std::optional<ViewCommand> command;
    std::uint32_t delta = 0;
    bool deferFrame = false;
    if (input && input->kind == "wake") app.wake.reset();
    auto host = projection(world);
    host.push_back({"wake", {Integer}, Nil, [&](Args args) -> ScriptValue {
        const auto delay = number(args[0], 0, INT32_MAX);
        if (delay) app.wake = ticks + delay;
        else app.wake.reset();
        return {};
    }});
    if (input) {
        host.push_back({"hit_region", {}, String, [&](Args) -> ScriptValue {
            return hitRegion(*app.frame, *input);
        }});
        host.push_back(commandBinding(command));
        host.push_back({"advance", {Integer}, Nil, [&](Args args) -> ScriptValue {
            require(!command && !delta, "Expected one simulation request");
            delta = number(args[0], 1, UINT32_MAX - world.now);
            return {};
        }});
        host.push_back({"defer_frame", {}, Nil, [&](Args) -> ScriptValue {
            deferFrame = true;
            return {};
        }});
        host.push_back({"close", {}, Nil, [&](Args) -> ScriptValue {
            app.closing = true;
            return {};
        }});
    } else {
        host.push_back({"pointer_events", {}, Nil, [&](Args) -> ScriptValue {
            app.pointerEvents = true;
            return {};
        }});
    }
    auto view = pack.entry->activate(std::move(host));
    if (input) {
        app.screen = std::get<std::string>(invokeView(*view, "handle", input->arguments(app.screen)));
    } else {
        app.screen = std::get<std::string>(invokeView(*view, "open"));
    }
    if (command) {
        require(!delta, "Expected one simulation request");
        require(validStateKey(command->name) && command->argument.size() <= PackRecord::maxTextBytes, "Invalid command");
        const std::array<ScriptValue, 3> args{command->name, command->argument, std::int64_t(world.now)};
        apply(pack, world, "command", args, world.now);
    }
    if (delta) advance(pack, world, delta);
    if (command || delta) validate(pack, world);
    if (!deferFrame) app.frame = compose(pack, app);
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
    auto next = current;
    next.closing = false;
    route(pack, next, &input, ticks);
    return next;
}
}
