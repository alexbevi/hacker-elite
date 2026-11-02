// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/catalog_pack.h"

namespace HackerElite {

struct CatalogSelection {
    CatalogText message;
    std::string owner, provider;
};

class CatalogSet {
public:
    // Explicit enabled directories. Validate dependencies/contributions before publication.
    static CatalogSet load(const std::vector<std::filesystem::path> &directories);
    CatalogSelection lookup(std::string_view locale, std::string_view qualifiedId) const;
    const PackIdentity &identity(std::string_view id) const;
    // Dependency order, with lexical pack IDs breaking ties. Borrowed until replacement/destruction.
    const std::vector<std::string> &order() const { return _order; }

private:
    CatalogSet() = default;
    std::map<std::string, CatalogPack, std::less<>> _packs;
    std::vector<std::string> _order;
    std::map<std::string, std::map<std::string, std::string, std::less<>>, std::less<>> _providers;
};

} // namespace HackerElite
