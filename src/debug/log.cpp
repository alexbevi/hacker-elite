// SPDX-License-Identifier: GPL-3.0-or-later
#include "debug/log.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <stdexcept>

namespace HackerElite::Debug {
namespace {
constexpr Definition definitions[]{
#define HE_DEBUG_COMPONENT(id, name, description) {Component::id, name, description},
#include "debug/components.def"
#undef HE_DEBUG_COMPONENT
};
static_assert(std::size(definitions) == static_cast<unsigned>(Component::Count));
static_assert(std::size(definitions) < 64);
consteval bool validRegistry() {
    for (std::size_t i = 0; i < std::size(definitions); ++i) {
        if (definitions[i].name.empty()) return false;
        for (const char c : definitions[i].name) if (c < 'a' || c > 'z') return false;
        for (std::size_t j = 0; j < i; ++j)
            if (definitions[i].name == definitions[j].name) return false;
    }
    return true;
}
static_assert(validRegistry(), "Debug component names must be unique lowercase identifiers");
constexpr int componentWidth = [] {
    std::size_t width = 0;
    for (const auto &entry : definitions) width = std::max(width, entry.name.size());
    return static_cast<int>(width);
}();
struct Output {
    std::atomic<unsigned> verbosity{0};
    std::atomic<std::uint64_t> components{allComponents};
    std::mutex mutex;
};
Output &output() { static Output value; return value; }

void select(std::string_view names, Configuration &configuration) {
    do {
        const auto comma = names.find(',');
        const auto name = names.substr(0, comma);
        const auto component = findComponent(name);
        if (!component) throw std::invalid_argument("Unknown debug component '" + std::string(name) + "'; see --help");
        configuration.components |= std::uint64_t{1} << static_cast<unsigned>(*component);
        if (comma == names.npos) break;
        names.remove_prefix(comma + 1);
    } while (true);
}
} // namespace

std::span<const Definition> registry() noexcept { return definitions; }
std::optional<Component> findComponent(std::string_view name) noexcept {
    for (const auto &entry : definitions) if (entry.name == name) return entry.component;
    return {};
}
std::string_view componentName(Component component) noexcept {
    const auto index = static_cast<unsigned>(component);
    return index < std::size(definitions) ? definitions[index].name : std::string_view{};
}
Arguments parseArguments(std::span<const std::string> arguments) {
    if (arguments.empty()) throw std::invalid_argument("Missing executable argument");
    Arguments result;
    result.remaining.push_back(arguments.front());
    bool selected = false, all = false;
    unsigned verbosity = 0;
    for (std::size_t i = 1; i < arguments.size(); ++i) {
        const std::string_view option = arguments[i];
        if (option.starts_with("-v") && !option.starts_with("--")) {
            if (option.find_first_not_of('v', 1) != option.npos || option.size() - 1 > maxLevel - verbosity)
                throw std::invalid_argument("Debug verbosity accepts only -v through -vvvvv");
            verbosity += static_cast<unsigned>(option.size() - 1);
        } else if (option == "--debug" || option.starts_with("--debug=")) {
            if (!selected) result.configuration.components = 0;
            selected = true;
            std::optional<std::string_view> names;
            if (option.starts_with("--debug=")) names = option.substr(8);
            else if (i + 1 < arguments.size() && !arguments[i + 1].starts_with('-')) names = arguments[++i];
            if (names) {
                select(*names, result.configuration);
                if (all) result.configuration.components = allComponents;
            } else {
                all = true;
                result.configuration.components = allComponents;
            }
        } else {
            result.remaining.emplace_back(option);
        }
    }
    result.configuration.verbosity = verbosity ? verbosity : selected ? 1 : 0;
    return result;
}
void configure(Configuration configuration) {
    if (configuration.verbosity > maxLevel || (configuration.components & ~allComponents))
        throw std::invalid_argument("Invalid debug level or component mask");
    output().components.store(configuration.components, std::memory_order_relaxed);
    output().verbosity.store(configuration.verbosity, std::memory_order_relaxed);
}
bool enabled(Component component, unsigned level) noexcept {
    const auto index = static_cast<unsigned>(component);
    if (!level || level > maxLevel || index >= std::size(definitions)) return false;
    return level <= output().verbosity.load(std::memory_order_relaxed) &&
           (output().components.load(std::memory_order_relaxed) & (std::uint64_t{1} << index));
}
namespace {
void writeRecord(Component component, bool error, std::string_view message) noexcept {
    const auto index = static_cast<unsigned>(component);
    if (index >= std::size(definitions)) return;
    try {
        std::array<char, maxMessageBytes * 4 + 4> escaped{};
        std::size_t used = 0;
        const auto append = [&](char value) { escaped[used++] = value; };
        auto limit = std::min(message.size(), maxMessageBytes);
        if (limit < message.size())
            while (limit && (static_cast<unsigned char>(message[limit]) & 0xc0) == 0x80) --limit;
        constexpr char hex[] = "0123456789abcdef";
        for (const unsigned char c : message.substr(0, limit)) {
            if (c == '\n' || c == '\r' || c == '\t' || c == '\\') {
                append('\\'); append(c == '\n' ? 'n' : c == '\r' ? 'r' : c == '\t' ? 't' : '\\');
            } else if (c < 32 || c == 127) {
                append('\\'); append('x'); append(hex[c >> 4]); append(hex[c & 15]);
            } else append(static_cast<char>(c));
        }
        if (limit < message.size()) { append('.'); append('.'); append('.'); }
        auto &state = output();
        const std::lock_guard lock(state.mutex);
        std::fprintf(stderr, "[%-*s] %s%s\n", componentWidth, definitions[index].name.data(),
                     error ? "error: " : "", escaped.data());
    } catch (...) {
        // A diagnostic output failure cannot unwind a game operation.
    }
}
} // namespace
void writeText(Component component, unsigned level, std::string_view message) noexcept {
    if (enabled(component, level)) writeRecord(component, false, message);
}
void writeError(Component component, std::string_view message) noexcept { writeRecord(component, true, message); }
void write(Component component, unsigned level, const char *format, ...) noexcept {
    if (!enabled(component, level)) return;
    std::array<char, maxMessageBytes + 5> message{};
    va_list arguments;
    va_start(arguments, format);
    const int length = std::vsnprintf(message.data(), message.size(), format, arguments);
    va_end(arguments);
    if (length < 0) writeText(component, level, "Diagnostic formatting failed");
    else writeText(component, level, std::string_view(message.data(), std::min<std::size_t>(length, message.size() - 1)));
}
} // namespace HackerElite::Debug
