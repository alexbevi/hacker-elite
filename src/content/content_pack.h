// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/catalog.h"
#include "content/gameplay_pack.h"

#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {

namespace ContentDetail { struct PackManifest; }

bool validContentPackId(std::string_view id);
bool validCatalogLocale(std::string_view locale);
bool validBehaviorRegistrationId(std::string_view id);

struct PackLoadContract {
    bool (&supportsFeature)(std::string_view feature);
    std::string_view runtimeContract, packRecordKind, selectionRecordKind;
    struct Rename {
        std::string_view retired, current;
    };
    std::optional<Rename> rename;
    struct FeaturePrerequisites {
        using Alternatives = std::set<std::string>;
        using Clauses = std::set<Alternatives>;
        using Rules = std::map<std::string, Clauses, std::less<>>;
        std::string_view owner, defaults;
    };
    std::optional<FeaturePrerequisites> prerequisitePolicy = std::nullopt;
    struct BehaviorRegistrationSchema {
        std::string_view field, feature, entry;
    };
    std::optional<BehaviorRegistrationSchema> behaviorRegistrations = std::nullopt;
};

struct PackIdentity {
    std::string id, version, title;
    std::string defaultLocale; // Empty without owned catalogs.
    std::string author, license, source;
};

struct CatalogText {
    std::string text, locale;
    bool usedFallback;
};

class ContentPack {
public:
    // Parses a catalog/source candidate. CatalogSet resolves text; gameplay providers remain separate.
    // Formatted entries require data during loading and retain its shared runtime afterward.
    static ContentPack load(const std::filesystem::path &directory, const IcuData *data = nullptr);
    static ContentPack load(const std::filesystem::path &directory, const PackLoadContract &contract,
                            const IcuData *data = nullptr);
    const PackIdentity &identity() const { return _identity; }
    // Borrowed immutable candidate data; this owner never executes Lua.
    const std::optional<GameplayPack> &gameplay() const { return _gameplay; }
    // Single-owner compatibility path; rejects candidates needing selection resolution.
    CatalogText lookup(std::string_view locale, std::string_view qualifiedId) const;
    CatalogText format(std::string_view locale, std::string_view qualifiedId,
                       const MessageArguments &arguments) const;

private:
    friend class CatalogSet;
    friend class ContentSet;
    ContentPack() = default;
    using Prerequisites = PackLoadContract::FeaturePrerequisites::Rules;
    static ContentDetail::PackManifest readManifest(const std::filesystem::path &directory,
                                                    const PackLoadContract &contract);
    static ContentPack loadCandidate(const ContentDetail::PackManifest &manifest, const PackLoadContract &contract,
                                     const IcuData *data);
    static Prerequisites defaultPrerequisites(const PackLoadContract &contract);
    struct View {
        ScriptModuleSource file;
        std::string replaces, desktopSnapshot;
        std::vector<std::string> moduleOrder;
        bool desktopForm = false;
    };
    using Entry = ContentDetail::CatalogEntry;
    struct Translation {
        std::string namespaceId, locale;
        std::map<std::string, Entry, std::less<>> messages;
        std::set<std::string, std::less<>> replaces;
    };
    void requireResolved() const;
    CatalogText lookupOwned(std::string_view locale, std::string_view qualifiedId,
                            const MessageArguments *arguments = nullptr) const;
    PackIdentity _identity;
    std::optional<GameplayPack> _gameplay;
    ScriptModules _viewModules;
    std::map<std::string, View, std::less<>> _views;
    std::map<std::string, std::map<std::string, Entry, std::less<>>, std::less<>> _catalogs;
    std::map<std::string, std::string, std::less<>> _dependencies;
    std::vector<Translation> _translations;
    std::size_t _inputBytes = 0;
};

} // namespace HackerElite
