// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <string_view>

namespace HackerElite {

struct PackIdentity {
    std::string id, version, title, defaultLocale;
    std::string author, license, source;
};

struct CatalogText {
    std::string text, context, locale;
    bool usedFallback;
};

class CatalogPack {
public:
    // Loads all declared catalogs before publishing an immutable text snapshot.
    static CatalogPack load(const std::filesystem::path &directory);
    const PackIdentity &identity() const { return _identity; }
    // Owns its result; an empty translation is distinct from a missing key.
    CatalogText lookup(std::string_view locale, std::string_view qualifiedId) const;

private:
    CatalogPack() = default;
    struct Message { std::string text, context; };
    PackIdentity _identity;
    std::map<std::string, std::map<std::string, Message, std::less<>>, std::less<>> _catalogs;
};

} // namespace HackerElite
