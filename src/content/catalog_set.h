// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/content_pack.h"

namespace HackerElite {

struct CatalogSelection {
    CatalogText message;
    std::string owner, provider;
};

struct CatalogCoverage {
    std::string defaultLocale;
    std::size_t total = 0;
    std::vector<std::string> fallback;
};

class CatalogSet {
public:
    // Explicit enabled directories. Validate dependencies/contributions before publication.
    // data may be omitted for plain-only selections; compiled messages retain its runtime.
    static CatalogSet load(const std::vector<std::filesystem::path> &directories, const IcuData *data = nullptr);
    static CatalogSet load(const std::vector<std::filesystem::path> &directories, const ManifestFeatureContract &contract,
                           const IcuData *data = nullptr);
    CatalogSelection lookup(std::string_view locale, std::string_view qualifiedId) const;
    CatalogSelection format(std::string_view locale, std::string_view qualifiedId,
                            const MessageArguments &arguments) const;
    std::map<std::string, CatalogCoverage, std::less<>> coverage(std::string_view locale) const;
    const PackIdentity &identity(std::string_view id) const;
    // Dependency order, with lexical pack IDs breaking ties. Borrowed until replacement/destruction.
    const std::vector<std::string> &order() const { return _order; }

private:
    friend class ContentSet;
    CatalogSet() = default;
    std::string lookupOwnerDefaultText(std::string_view qualifiedId) const;
    CatalogSelection resolve(std::string_view locale, std::string_view qualifiedId,
                             const MessageArguments *arguments) const;
    std::map<std::string, ContentPack, std::less<>> _packs;
    std::vector<std::string> _order;
    std::map<std::string, std::map<std::string, std::string, std::less<>>, std::less<>> _providers;
    std::map<std::string, std::string, std::less<>> _replacedOwnerDefaultText;
};

} // namespace HackerElite
