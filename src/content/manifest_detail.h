// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "content/content_pack.h"
#include <nlohmann/json.hpp>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite::ContentDetail {
using Json = nlohmann::json;

struct PackManifest {
    std::filesystem::path root;
    std::string context, id;
    Json source;
    std::set<std::string> features;
    std::optional<PackLoadContract::FeaturePrerequisites::Rules> prerequisites;
    std::string prerequisitePath;
    std::size_t bytes = 0;

    void validatePrerequisites(const PackLoadContract::FeaturePrerequisites::Rules &rules) const;
};

[[noreturn]] inline void fail(const std::string &context, const std::string &message) {
    throw std::runtime_error(context + ": " + message);
}

inline bool lower(char c) { return c >= 'a' && c <= 'z'; }
inline bool digit(char c) { return c >= '0' && c <= '9'; }

inline std::vector<std::string_view> split(std::string_view text, char separator) {
    std::vector<std::string_view> parts;
    while (true) {
        const auto end = text.find(separator);
        parts.push_back(text.substr(0, end));
        if (end == text.npos)
            return parts;
        text.remove_prefix(end + 1);
    }
}

inline bool identifier(std::string_view text, bool pack) {
    if (text.empty() || text.size() > 128)
        return false;
    const auto parts = split(text, '.');
    return std::all_of(parts.begin(), parts.end(), [pack](auto part) {
        return !part.empty() && lower(part.front())
            && std::all_of(part.begin(), part.end(), [pack](char c) {
                return lower(c) || digit(c) || c == '-' || (!pack && c == '_');
            }) && (!pack || part.back() != '-');
    });
}

inline void fields(const Json &value, std::initializer_list<std::string_view> required, const std::string &context,
            std::initializer_list<std::string_view> optional = {}, std::string_view extension = {}) {
    if (!value.is_object())
        fail(context, "expected object");
    for (const auto name : required)
        if (!value.contains(std::string(name)))
            fail(context, "missing field '" + std::string(name) + "'");
    for (const auto &[name, unused] : value.items()) {
        (void)unused;
        if (!extension.empty() && name == extension) continue;
        if (std::find(required.begin(), required.end(), name) == required.end()
            && std::find(optional.begin(), optional.end(), name) == optional.end())
            fail(context, "unsupported field '" + name + "'");
    }
}

inline std::string text(const Json &value, const std::string &context, std::size_t limit, bool allowEmpty = false) {
    if (!value.is_string())
        fail(context, "expected string");
    auto result = value.get<std::string>();
    if ((!allowEmpty && result.empty()) || result.size() > limit || result.find('\0') != result.npos)
        fail(context, "invalid string size or embedded NUL");
    return result;
}

inline void version(const Json &value, const std::string &context) {
    if (!value.is_number_unsigned() || value.get<std::uint64_t>() != 1)
        fail(context, "unsupported format_version; expected integer 1");
}

Catalog readCatalog(const Json &data, const std::string &locale, const std::string &label,
                    bool supportsFormatting, const std::function<const IcuData *()> &dataOwner);

} // namespace HackerElite::ContentDetail
