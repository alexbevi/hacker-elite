// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite::Debug {
enum class Component {
#define HE_DEBUG_COMPONENT(id, name, description) id,
#include "debug/components.def"
#undef HE_DEBUG_COMPONENT
    Count
};
struct Definition { Component component; std::string_view name, description; };
std::span<const Definition> registry() noexcept;
std::optional<Component> findComponent(std::string_view name) noexcept;
std::string_view componentName(Component component) noexcept;
constexpr unsigned maxLevel = 5;
constexpr std::size_t maxMessageBytes = 2048;
constexpr std::uint64_t allComponents = (std::uint64_t{1} << static_cast<unsigned>(Component::Count)) - 1;
struct Configuration { unsigned verbosity = 0; std::uint64_t components = allComponents; };
struct Arguments { Configuration configuration; std::vector<std::string> remaining; };
// Includes argv[0]. Removes only debug options, before existing launch parsers run.
Arguments parseArguments(std::span<const std::string> arguments);
// Configure before starting workers. Output remains valid through worker teardown.
void configure(Configuration configuration);
bool enabled(Component component, unsigned level) noexcept;
void writeText(Component component, unsigned level, std::string_view message) noexcept;
void writeError(Component component, std::string_view message) noexcept;
#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 3, 4)))
#endif
void write(Component component, unsigned level, const char *format, ...) noexcept;
} // namespace HackerElite::Debug

// The guard keeps argument construction and formatting out of disabled channels.
#define HE_DEBUG(level, component, ...) \
    do { \
        const auto heDebugComponent = (component); \
        const auto heDebugLevel = (level); \
        if (::HackerElite::Debug::enabled(heDebugComponent, heDebugLevel)) { \
            try { ::HackerElite::Debug::write(heDebugComponent, heDebugLevel, __VA_ARGS__); } catch (...) {} \
        } \
    } while (false)
