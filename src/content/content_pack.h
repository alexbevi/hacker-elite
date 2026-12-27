// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i18n/message.h"
#include "content/gameplay_pack.h"

#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {

bool validContentPackId(std::string_view id);
bool validCatalogLocale(std::string_view locale);
bool validMissionDefinitionId(std::string_view id);

struct ManifestFeatureContract {
    bool (&supports)(std::string_view feature);
    void (&validatePrerequisites)(const std::set<std::string> &features, const std::string &context);
};

struct PackLoadContract {
    ManifestFeatureContract features;
    std::string_view runtimeContract, packRecordKind, selectionRecordKind;
    struct Rename {
        std::string_view retired, current;
    };
    std::optional<Rename> rename;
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
    struct ViewSource {
        std::string script, source;
        std::vector<std::string> imports;
    };
    struct View {
        ViewSource file;
        std::string replaces, desktopSnapshot;
        std::vector<std::string> moduleOrder;
        bool desktopForm = false;
    };
    struct Entry {
        std::string text;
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
    std::optional<GameplayPack> _gameplay;
    std::map<std::string, ViewSource, std::less<>> _viewModules;
    std::map<std::string, View, std::less<>> _views;
    std::map<std::string, std::map<std::string, Entry, std::less<>>, std::less<>> _catalogs;
    std::map<std::string, std::string, std::less<>> _dependencies;
    std::vector<Translation> _translations;
    std::size_t _inputBytes = 0;
};

} // namespace HackerElite
