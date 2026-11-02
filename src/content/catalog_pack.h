// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <filesystem>
#include <map>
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
    static CatalogPack load(const std::filesystem::path &directory);
    const PackIdentity &identity() const { return _identity; }
    // Single-owner compatibility path; rejects candidates needing selection resolution.
    CatalogText lookup(std::string_view locale, std::string_view qualifiedId) const;

private:
    friend class CatalogSet;
    CatalogPack() = default;
    struct Message { std::string text, context; };
    struct Translation {
        std::string namespaceId, locale;
        std::map<std::string, Message, std::less<>> messages;
        std::set<std::string, std::less<>> replaces;
    };
    CatalogText lookupOwned(std::string_view locale, std::string_view qualifiedId) const;
    PackIdentity _identity;
    std::map<std::string, std::map<std::string, Message, std::less<>>, std::less<>> _catalogs;
    std::map<std::string, std::string, std::less<>> _dependencies;
    std::vector<Translation> _translations;
    std::size_t _inputBytes = 0;
};

} // namespace HackerElite
