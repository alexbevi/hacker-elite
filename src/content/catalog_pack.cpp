// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog_pack.h"
#include "content/json_detail.h"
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

void fields(const Json &value, std::initializer_list<std::string_view> required, const std::string &context,
            std::initializer_list<std::string_view> optional = {}) {
    if (!value.is_object())
        fail(context, "expected object");
    for (const auto name : required)
        if (!value.contains(std::string(name)))
            fail(context, "missing field '" + std::string(name) + "'");
    for (const auto &[name, unused] : value.items()) {
        (void)unused;
        if (std::find(required.begin(), required.end(), name) == required.end()
            && std::find(optional.begin(), optional.end(), name) == optional.end())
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
    return ContentDetail::parseJson(bytes, Detail::pathString(path));
}

} // namespace

CatalogPack CatalogPack::load(const std::filesystem::path &directory, const IcuData *icuData) {
    const auto root = std::filesystem::canonical(directory);
    std::size_t total = 0;
    const auto manifest = readJson(root, "manifest.json", maxManifestBytes, total);
    const auto context = Detail::pathString(root) + "/manifest.json";
    fields(manifest, {"format_version", "requires", "id", "version", "title", "default_locale", "catalogs", "provenance"}, context, {"dependencies", "translations"});
    version(manifest.at("format_version"), context);
    const auto &requirements = manifest.at("requires");
    if (!requirements.is_array() || requirements.empty() || requirements.size() > 3)
        fail(context, "requires must declare supported catalog features");
    std::set<std::string> features;
    for (const auto &value : requirements) {
        const auto feature = text(value, context + " required feature", 32);
        if ((feature != "catalogs-v1" && feature != "translations-v1" && feature != "messageformat-v1") || !features.insert(feature).second)
            fail(context, "unsupported or duplicate required feature '" + feature + "'");
    }
    if (!features.contains("catalogs-v1"))
        fail(context, "requires must include catalogs-v1");
    const bool translations = features.contains("translations-v1");
    if (translations) {
        if (!manifest.contains("dependencies") || !manifest.contains("translations"))
            fail(context, "translations-v1 requires dependencies and translations fields");
    } else if (manifest.contains("dependencies") || manifest.contains("translations")) {
        fail(context, "dependencies/translations fields require translations-v1");
    }
    CatalogPack pack;
    auto &identity = pack._identity;
    identity.id = text(manifest.at("id"), context + " id", 128);
    if (!identifier(identity.id, true))
        fail(context, "invalid pack id '" + identity.id + "'");
    identity.version = text(manifest.at("version"), context + " version", 32);
    if (!releaseVersion(identity.version))
        fail(context, "expected three decimal release version components");
    identity.title = text(manifest.at("title"), context + " title", 1024);
    const auto &provenance = manifest.at("provenance");
    fields(provenance, {"author", "license", "source"}, context + " provenance");
    identity.author = text(provenance.at("author"), context + " author", 4096);
    identity.license = text(provenance.at("license"), context + " license", 1024);
    identity.source = text(provenance.at("source"), context + " source", 4096);
    const auto &catalogs = manifest.at("catalogs");
    if (!catalogs.is_object() || catalogs.size() > 256)
        fail(context, "catalogs must be an object with at most 256 locales");
    if (catalogs.empty()) {
        if (!translations || !manifest.at("default_locale").is_null())
            fail(context, "only translation-only packs may use empty catalogs and null default_locale");
    } else {
        identity.defaultLocale = text(manifest.at("default_locale"), context + " default_locale", 32);
        if (!localeId(identity.defaultLocale) || !catalogs.contains(identity.defaultLocale))
            fail(context, "catalogs must declare a valid default locale");
    }
    std::set<std::string> paths{"manifest.json"};
    const auto readCatalog = [&](const std::string &locale, const Json &declaration) {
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
        if (!messages.is_object() || messages.size() > 65536)
            fail(label, "expected at most 65536 messages");
        std::map<std::string, Entry, std::less<>> target;
        for (const auto &[key, message] : messages.items()) {
            const auto entry = label + " key '" + key + "'";
            if (!identifier(key, false))
                fail(entry, "invalid local string id");
            fields(message, {"format", "text", "context"}, entry, {"arguments"});
            const auto kind = text(message.at("format"), entry + " format", 32);
            Entry value;
            value.context = text(message.at("context"), entry + " context", 4096);
            const auto pattern = text(message.at("text"), entry + " text", 65536, true);
            if (kind == "plain") {
                if (message.contains("arguments"))
                    fail(entry, "plain entries cannot declare arguments");
                value.text = pattern;
            } else if (kind == "icu-mf1") {
                if (!features.contains("messageformat-v1"))
                    fail(entry, "icu-mf1 requires messageformat-v1");
                if (!message.contains("arguments") || !message.at("arguments").is_object()
                    || message.at("arguments").size() > 64)
                    fail(entry, "icu-mf1 requires an arguments object with at most 64 names");
                for (const auto &[name, declaration] : message.at("arguments").items()) {
                    const auto type = text(declaration, entry + " argument '" + name + "'", 16);
                    ArgumentType parsed;
                    if (type == "string") parsed = ArgumentType::String;
                    else if (type == "integer") parsed = ArgumentType::Integer;
                    else if (type == "number") parsed = ArgumentType::Number;
                    else fail(entry, "unsupported argument type '" + type + "'");
                    value.signature.emplace(name, parsed);
                }
                if (!icuData)
                    fail(entry, "formatted catalogs require an explicit ICU data owner");
                try {
                    value.formatter.emplace(*icuData, locale, pattern, value.signature);
                } catch (const std::exception &error) {
                    fail(entry, error.what());
                }
            } else {
                fail(entry, "unsupported message format '" + kind + "'");
            }
            target.emplace(key, std::move(value));
        }
        return target;
    };
    for (const auto &[locale, declaration] : catalogs.items())
        pack._catalogs.emplace(locale, readCatalog(locale, declaration));
    if (!catalogs.empty()) {
        const auto &defaults = pack._catalogs.at(identity.defaultLocale);
        if (defaults.empty())
            fail(context, "default catalog cannot be empty");
        for (const auto &[locale, messages] : pack._catalogs)
            for (const auto &[key, message] : messages) {
                if (!defaults.contains(key))
                    fail("Pack '" + identity.id + "' locale '" + locale + "'", "key '" + key + "' has no default entry");
                if (!message.compatible(defaults.at(key)))
                    fail("Pack '" + identity.id + "' locale '" + locale + "' key '" + key + "'",
                         "format/signature differs from owner default");
            }
    }
    if (translations) {
        const auto &dependencies = manifest.at("dependencies");
        if (!dependencies.is_object() || dependencies.size() > 128)
            fail(context, "dependencies must be an object with at most 128 pack IDs");
        for (const auto &[id, release] : dependencies.items()) {
            const auto value = text(release, context + " dependency '" + id + "'", 32);
            if (!identifier(id, true) || id == identity.id || !releaseVersion(value))
                fail(context, "invalid dependency id/version or self dependency '" + id + "'");
            pack._dependencies.emplace(id, value);
        }
        const auto &contributions = manifest.at("translations");
        if (!contributions.is_array() || contributions.size() > 256 || (catalogs.empty() && contributions.empty()))
            fail(context, "expected at most 256 translations; translation-only packs need a contribution");
        std::set<std::pair<std::string, std::string>> targets;
        for (const auto &entry : contributions) {
            fields(entry, {"namespace", "locale", "path", "replaces"}, context + " translation");
            Translation contribution;
            contribution.namespaceId = text(entry.at("namespace"), context + " translation namespace", 128);
            contribution.locale = text(entry.at("locale"), context + " translation locale", 32);
            if (!pack._dependencies.contains(contribution.namespaceId))
                fail(context, "translation namespace '" + contribution.namespaceId + "' must be a direct dependency");
            if (!targets.emplace(contribution.namespaceId, contribution.locale).second)
                fail(context, "duplicate translation namespace/locale declaration");
            contribution.messages = readCatalog(contribution.locale, entry.at("path"));
            if (contribution.messages.empty())
                fail(context, "translation contribution cannot be empty");
            const auto &replaces = entry.at("replaces");
            if (!replaces.is_array() || replaces.size() > contribution.messages.size())
                fail(context, "replaces must list keys supplied by this contribution");
            for (const auto &key : replaces) {
                const auto name = text(key, context + " replacement key", 128);
                if (!contribution.messages.contains(name) || !contribution.replaces.insert(name).second)
                    fail(context, "unknown or duplicate replacement key '" + name + "'");
            }
            pack._translations.push_back(std::move(contribution));
        }
    }
    pack._inputBytes = total;
    return pack;
}

void CatalogPack::requireResolved() const {
    if (!_dependencies.empty() || !_translations.empty() || _catalogs.empty())
        fail("Pack '" + _identity.id + "'", "lookup requires CatalogSet dependency/translation resolution");
}

CatalogText CatalogPack::lookup(std::string_view locale, std::string_view qualifiedId) const {
    requireResolved();
    return lookupOwned(locale, qualifiedId);
}

CatalogText CatalogPack::format(std::string_view locale, std::string_view qualifiedId,
                                const MessageArguments &arguments) const {
    requireResolved();
    return lookupOwned(locale, qualifiedId, &arguments);
}

CatalogText CatalogPack::lookupOwned(std::string_view locale, std::string_view qualifiedId,
                                     const MessageArguments *arguments) const {
    const auto context = "Pack '" + _identity.id + "' key '" + std::string(qualifiedId) + "'";
    if (!localeId(locale))
        fail(context, "invalid requested locale '" + std::string(locale) + "'");
    const auto colon = qualifiedId.find(':');
    if (colon == qualifiedId.npos || qualifiedId.substr(0, colon) != _identity.id
        || !identifier(qualifiedId.substr(colon + 1), false))
        fail(context, "expected a qualified string id owned by this pack");
    const auto key = qualifiedId.substr(colon + 1);
    const Entry *entry = nullptr;
    std::string selectedLocale = _identity.defaultLocale;
    const auto selected = _catalogs.find(locale);
    if (selected != _catalogs.end()) {
        const auto found = selected->second.find(key);
        if (found != selected->second.end()) {
            entry = &found->second;
            selectedLocale = locale;
        }
    }
    if (!entry) {
        const auto &defaults = _catalogs.at(_identity.defaultLocale);
        const auto found = defaults.find(key);
        if (found == defaults.end())
            fail(context, "missing from requested locale '" + std::string(locale) + "' and default '" + _identity.defaultLocale + "'");
        entry = &found->second;
    }
    if (entry->formatter && !arguments)
        fail(context, "formatted entry requires format() with typed arguments");
    if (!entry->formatter && arguments && !arguments->empty())
        fail(context, "plain entry does not accept arguments");
    try {
        auto rendered = entry->formatter ? entry->formatter->format(*arguments) : entry->text;
        return {std::move(rendered), entry->context, selectedLocale, locale != selectedLocale};
    } catch (const std::exception &error) {
        fail(context + " locale '" + selectedLocale + "'", error.what());
    }
}

} // namespace HackerElite
