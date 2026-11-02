// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog_pack.h"
#include "resources/detail.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <set>
#include <stdexcept>
#include <vector>

namespace HackerElite {
namespace {

using Json = nlohmann::json;
constexpr std::size_t maxManifestBytes = 1024 * 1024;
constexpr std::size_t maxCatalogBytes = 8 * 1024 * 1024;
constexpr std::size_t maxPackBytes = 64 * 1024 * 1024;

[[noreturn]] void fail(const std::string &context, const std::string &message) {
    throw std::runtime_error(context + ": " + message);
}

bool lower(char c) { return c >= 'a' && c <= 'z'; }
bool digit(char c) { return c >= '0' && c <= '9'; }

std::vector<std::string_view> split(std::string_view text, char separator) {
    std::vector<std::string_view> parts;
    while (true) {
        const auto end = text.find(separator);
        parts.push_back(text.substr(0, end));
        if (end == text.npos)
            return parts;
        text.remove_prefix(end + 1);
    }
}

bool identifier(std::string_view text, bool pack) {
    if (text.empty() || text.size() > 128)
        return false;
    const auto parts = split(text, '.');
    if (pack && parts.size() < 2)
        return false;
    return std::all_of(parts.begin(), parts.end(), [pack](auto part) {
        return !part.empty() && lower(part.front())
            && std::all_of(part.begin(), part.end(), [pack](char c) {
                return lower(c) || digit(c) || c == '-' || (!pack && c == '_');
            }) && (!pack || part.back() != '-');
    });
}

bool localeId(std::string_view text) {
    if (text.size() > 32)
        return false;
    const auto parts = split(text, '-');
    if (parts.front().size() < 2 || parts.front().size() > 3
        || !std::all_of(parts.front().begin(), parts.front().end(), lower))
        return false;
    std::size_t next = 1;
    if (next < parts.size() && parts[next].size() == 4
        && std::all_of(parts[next].begin(), parts[next].end(), lower))
        ++next;
    if (next < parts.size()) {
        const auto region = parts[next++];
        if (!((region.size() == 2 && std::all_of(region.begin(), region.end(), lower))
              || (region.size() == 3 && std::all_of(region.begin(), region.end(), digit))))
            return false;
    }
    return next == parts.size();
}

bool releaseVersion(std::string_view text) {
    const auto parts = split(text, '.');
    return parts.size() == 3 && std::all_of(parts.begin(), parts.end(), [](auto part) {
        return !part.empty() && part.size() <= 9 && (part.size() == 1 || part.front() != '0')
            && std::all_of(part.begin(), part.end(), digit);
    });
}

void fields(const Json &value, std::initializer_list<std::string_view> required, const std::string &context) {
    if (!value.is_object())
        fail(context, "expected object");
    for (const auto name : required)
        if (!value.contains(std::string(name)))
            fail(context, "missing field '" + std::string(name) + "'");
    for (const auto &[name, unused] : value.items()) {
        (void)unused;
        if (std::find(required.begin(), required.end(), name) == required.end())
            fail(context, "unsupported field '" + name + "'");
    }
}

std::string text(const Json &value, const std::string &context, std::size_t limit, bool allowEmpty = false) {
    if (!value.is_string())
        fail(context, "expected string");
    auto result = value.get<std::string>();
    if ((!allowEmpty && result.empty()) || result.size() > limit || result.find('\0') != result.npos)
        fail(context, "invalid string size or embedded NUL");
    return result;
}

void version(const Json &value, const std::string &context) {
    if (!value.is_number_unsigned() || value.get<std::uint64_t>() != 1)
        fail(context, "unsupported format_version; expected integer 1");
}

bool portableComponent(std::string_view part) {
    if (part.empty() || part == "." || part == ".." || part.back() == '.'
        || !std::all_of(part.begin(), part.end(), [](char c) {
            return lower(c) || digit(c) || c == '-' || c == '_' || c == '.';
        }))
        return false;
    const auto stem = part.substr(0, part.find('.'));
    if (stem == "con" || stem == "prn" || stem == "aux" || stem == "nul")
        return false;
    return !(stem.size() == 4 && (stem.starts_with("com") || stem.starts_with("lpt"))
             && stem.back() >= '1' && stem.back() <= '9');
}

std::filesystem::path containedFile(const std::filesystem::path &root, std::string_view name) {
    const auto context = "Pack file '" + std::string(name) + "'";
    const auto parts = split(name, '/');
    if (name.size() > 240 || parts.size() > 16)
        fail(context, "path exceeds portable limits");
    auto path = root;
    for (const auto part : parts) {
        if (!portableComponent(part))
            fail(context, "expected lowercase relative portable path");
        unsigned matches = 0;
        bool exact = false;
        // Check actual spelling even on hosts whose filesystem ignores case.
        for (const auto &entry : std::filesystem::directory_iterator(path)) {
            const auto actual = Detail::pathString(entry.path().filename());
            auto folded = actual;
            for (char &c : folded)
                if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
            if (folded == part) {
                ++matches;
                exact = actual == part;
            }
        }
        if (matches != 1 || !exact)
            fail(context, "missing, ambiguous or differently cased component '" + std::string(part) + "'");
        path /= std::string(part);
        if (std::filesystem::is_symlink(std::filesystem::symlink_status(path)))
            fail(context, "symlink below pack root");
        const auto relative = std::filesystem::canonical(path).lexically_relative(root);
        if (relative.empty() || *relative.begin() == "..")
            fail(context, "path escapes pack root");
    }
    if (!std::filesystem::is_regular_file(path))
        fail(context, "expected regular file");
    return path;
}

Json readJson(const std::filesystem::path &root, std::string_view name, std::size_t limit, std::size_t &total) {
    const auto path = containedFile(root, name);
    const auto bytes = Detail::readFile(path, std::min(limit, maxPackBytes - total));
    total += bytes.size();
    std::vector<std::set<std::string>> keys;
    try {
        return Json::parse(bytes, [&](int depth, Json::parse_event_t event, Json &parsed) {
            if (depth > 32)
                throw std::runtime_error("JSON nesting exceeds 32 levels");
            if (event == Json::parse_event_t::object_start)
                keys.emplace_back();
            else if (event == Json::parse_event_t::object_end)
                keys.pop_back();
            else if (event == Json::parse_event_t::key && !keys.back().insert(parsed.get<std::string>()).second)
                throw std::runtime_error("duplicate JSON key '" + parsed.get<std::string>() + "'");
            return true;
        });
    } catch (const Json::parse_error &error) {
        fail(Detail::pathString(path), "invalid JSON or UTF-8 at byte " + std::to_string(error.byte)
             + " (parse_error " + std::to_string(error.id) + ")");
    } catch (const std::exception &error) {
        fail(Detail::pathString(path), error.what());
    }
}

} // namespace

CatalogPack CatalogPack::load(const std::filesystem::path &directory) {
    const auto root = std::filesystem::canonical(directory);
    std::size_t total = 0;
    const auto manifest = readJson(root, "manifest.json", maxManifestBytes, total);
    const auto context = Detail::pathString(root) + "/manifest.json";
    fields(manifest, {"format_version", "requires", "id", "version", "title", "default_locale", "catalogs", "provenance"}, context);
    version(manifest.at("format_version"), context);
    if (manifest.at("requires") != Json::array({"catalogs-v1"}))
        fail(context, "requires must be exactly [\"catalogs-v1\"]; other features are unsupported");
    CatalogPack pack;
    auto &identity = pack._identity;
    identity.id = text(manifest.at("id"), context + " id", 128);
    if (!identifier(identity.id, true))
        fail(context, "invalid pack id '" + identity.id + "'");
    identity.version = text(manifest.at("version"), context + " version", 32);
    if (!releaseVersion(identity.version))
        fail(context, "expected three decimal release version components");
    identity.title = text(manifest.at("title"), context + " title", 1024);
    identity.defaultLocale = text(manifest.at("default_locale"), context + " default_locale", 32);
    if (!localeId(identity.defaultLocale))
        fail(context, "invalid default locale '" + identity.defaultLocale + "'");
    const auto &provenance = manifest.at("provenance");
    fields(provenance, {"author", "license", "source"}, context + " provenance");
    identity.author = text(provenance.at("author"), context + " author", 4096);
    identity.license = text(provenance.at("license"), context + " license", 1024);
    identity.source = text(provenance.at("source"), context + " source", 4096);
    const auto &catalogs = manifest.at("catalogs");
    if (!catalogs.is_object() || catalogs.empty() || catalogs.size() > 256 || !catalogs.contains(identity.defaultLocale))
        fail(context, "catalogs must declare the default locale and at most 256 locales");
    std::set<std::string> paths{"manifest.json"};
    for (const auto &[locale, declaration] : catalogs.items()) {
        if (!localeId(locale))
            fail(context, "invalid catalog locale '" + locale + "'");
        const auto path = text(declaration, context + " catalog path", 240);
        if (!paths.insert(path).second)
            fail(context, "catalog paths must be distinct");
        const auto label = "Pack '" + identity.id + "' catalog '" + path + "'";
        Json data;
        try {
            data = readJson(root, path, maxCatalogBytes, total);
        } catch (const std::exception &error) {
            fail(label, error.what());
        }
        fields(data, {"format_version", "locale", "messages"}, label);
        version(data.at("format_version"), label);
        if (text(data.at("locale"), label + " locale", 32) != locale)
            fail(label, "locale does not match manifest declaration '" + locale + "'");
        const auto &messages = data.at("messages");
        if (!messages.is_object() || messages.size() > 65536 || (locale == identity.defaultLocale && messages.empty()))
            fail(label, "expected at most 65536 messages; default catalog cannot be empty");
        auto &target = pack._catalogs[locale];
        for (const auto &[key, message] : messages.items()) {
            const auto entry = label + " key '" + key + "'";
            if (!identifier(key, false))
                fail(entry, "invalid local string id");
            fields(message, {"format", "text", "context"}, entry);
            if (text(message.at("format"), entry + " format", 32) != "plain")
                fail(entry, "unsupported message format; only plain is implemented");
            target.emplace(key, Message{text(message.at("text"), entry + " text", 65536, true),
                                        text(message.at("context"), entry + " context", 4096)});
        }
    }
    const auto &defaults = pack._catalogs.at(identity.defaultLocale);
    for (const auto &[locale, messages] : pack._catalogs)
        for (const auto &[key, unused] : messages) {
            (void)unused;
            if (!defaults.contains(key))
                fail("Pack '" + identity.id + "' locale '" + locale + "'", "key '" + key + "' has no default entry");
        }
    return pack;
}

CatalogText CatalogPack::lookup(std::string_view locale, std::string_view qualifiedId) const {
    const auto context = "Pack '" + _identity.id + "' key '" + std::string(qualifiedId) + "'";
    if (!localeId(locale))
        fail(context, "invalid requested locale '" + std::string(locale) + "'");
    const auto colon = qualifiedId.find(':');
    if (colon == qualifiedId.npos || qualifiedId.substr(0, colon) != _identity.id
        || !identifier(qualifiedId.substr(colon + 1), false))
        fail(context, "expected a qualified string id owned by this pack");
    const auto key = qualifiedId.substr(colon + 1);
    const auto selected = _catalogs.find(locale);
    if (selected != _catalogs.end()) {
        const auto found = selected->second.find(key);
        if (found != selected->second.end())
            return {found->second.text, found->second.context, std::string(locale), false};
    }
    const auto &defaults = _catalogs.at(_identity.defaultLocale);
    const auto found = defaults.find(key);
    if (found == defaults.end())
        fail(context, "missing from requested locale '" + std::string(locale) + "' and default '" + _identity.defaultLocale + "'");
    return {found->second.text, found->second.context, _identity.defaultLocale, locale != _identity.defaultLocale};
}

} // namespace HackerElite
