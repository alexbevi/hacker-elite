// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/theme.h"
#include "resources/detail.h"

#include <algorithm>
#include <cmath>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {

std::string_view trimLeft(std::string_view value) {
    const auto first = value.find_first_not_of(" \t\v\f");
    return first == value.npos ? std::string_view{} : value.substr(first);
}

std::string_view takeLine(std::string_view &bytes) {
    const auto end = bytes.find_first_of("\r\n");
    const auto line = bytes.substr(0, end);
    if (end == bytes.npos) {
        bytes = {};
    } else {
        const auto skip = bytes[end] == '\r' && end + 1 < bytes.size() && bytes[end + 1] == '\n' ? 2 : 1;
        bytes.remove_prefix(end + skip);
    }
    return line;
}

std::string header(std::string_view &bytes, std::string_view prefix) {
    const auto line = trimLeft(takeLine(bytes));
    if (!line.starts_with(prefix))
        throw std::runtime_error("Theme graphics/theme.txt: expected " + std::string(prefix));
    return std::string(trimLeft(line.substr(prefix.size())));
}

} // namespace

Rgb ThemeColor::rgb() const {
    const auto channel = [](float value) {
        if (!std::isfinite(value))
            throw std::invalid_argument("Theme color: nonfinite channel");
        return static_cast<std::uint8_t>(std::clamp(value, 0.0f, 1.0f) * 255.0f + 0.5f);
    };
    return {channel(red), channel(green), channel(blue)};
}

void Theme::load(std::string_view bytes) {
    if (bytes.size() > Detail::maxResourceBytes || bytes.find('\0') != bytes.npos)
        throw std::runtime_error("Theme graphics/theme.txt: invalid size or embedded NUL");
    Theme parsed(*this);
    parsed._name = header(bytes, "NAME:");
    parsed._author = header(bytes, "AUTHOR:");
    parsed._description = header(bytes, "COMMENT:");
    while (!bytes.empty()) {
        const auto line = trimLeft(takeLine(bytes));
        if (line.empty() || line.front() == ';')
            continue;
        std::istringstream row{std::string(line)};
        row.imbue(std::locale::classic());
        std::string name;
        ThemeColor color;
        if (!(row >> name >> color.red >> color.green >> color.blue)
            || !std::isfinite(color.red) || !std::isfinite(color.green) || !std::isfinite(color.blue))
            throw std::runtime_error("Theme graphics/theme.txt: invalid RGB row '" + name + "'");
        parsed._colors[std::move(name)] = color;
    }
    *this = std::move(parsed);
}

const ThemeColor &Theme::color(std::string_view name) const {
    const auto found = _colors.find(name);
    if (found != _colors.end())
        return found->second;
    static const ThemeColor black;
    return black;
}

} // namespace HackerElite
