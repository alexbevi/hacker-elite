// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i18n/message.h"

#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {

struct PackIdentity {
    std::string id, version, title;
    std::string defaultLocale; // Empty for translation-only packs.
    std::string author, license, source;
};

struct CatalogText {
    std::string text, context, locale;
    bool usedFallback;
};

class CatalogPack {
public:
    // Parses one candidate and all its catalogs. CatalogSet resolves dependencies/providers.
    // Formatted entries require data during loading and retain its shared runtime afterward.
    static CatalogPack load(const std::filesystem::path &directory, const IcuData *data = nullptr);
    const PackIdentity &identity() const { return _identity; }
    // Single-owner compatibility path; rejects candidates needing selection resolution.
    CatalogText lookup(std::string_view locale, std::string_view qualifiedId) const;
    CatalogText format(std::string_view locale, std::string_view qualifiedId,
                       const MessageArguments &arguments) const;

private:
    friend class CatalogSet;
    CatalogPack() = default;
    struct Entry {
        std::string text, context;
        MessageSignature signature;
        std::optional<Message> formatter;
        bool compatible(const Entry &other) const {
            return formatter.has_value() == other.formatter.has_value() && signature == other.signature;
        }
    };
    struct Translation {
        std::string namespaceId, locale;
        std::map<std::string, Entry, std::less<>> messages;
        std::set<std::string, std::less<>> replaces;
    };
    void requireResolved() const;
    CatalogText lookupOwned(std::string_view locale, std::string_view qualifiedId,
                            const MessageArguments *arguments = nullptr) const;
    PackIdentity _identity;
    std::map<std::string, std::map<std::string, Entry, std::less<>>, std::less<>> _catalogs;
    std::map<std::string, std::string, std::less<>> _dependencies;
    std::vector<Translation> _translations;
    std::size_t _inputBytes = 0;
};

} // namespace HackerElite
