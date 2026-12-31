// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog_set.h"
#include "content/manifest_detail.h"
#include "debug/log.h"

#include <set>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {

[[noreturn]] void fail(const std::string &message) {
    throw std::runtime_error("Catalog selection: " + message);
}

} // namespace

CatalogSet CatalogSet::load(const std::vector<std::filesystem::path> &directories, const PackLoadContract &contract,
                            const IcuData *data) {
    if (directories.empty() || directories.size() > 128)
        fail("expected 1..128 enabled pack directories");
    CatalogSet result;
    std::size_t inputBytes = 0;
    constexpr std::size_t maxSelectionBytes = 256 * 1024 * 1024;
    std::vector<ContentDetail::PackManifest> manifests;
    manifests.reserve(directories.size());
    for (const auto &directory : directories)
        manifests.push_back(ContentPack::readManifest(directory, contract));
    ContentPack::Prerequisites rules;
    if (contract.prerequisitePolicy) {
        const auto owner = std::ranges::find(manifests, contract.prerequisitePolicy->owner, &ContentDetail::PackManifest::id);
        rules = owner != manifests.end() && owner->prerequisites ? *owner->prerequisites : ContentPack::defaultPrerequisites(contract);
    }
    for (const auto &manifest : manifests) manifest.validatePrerequisites(rules);
    for (const auto &manifest : manifests) {
        auto pack = ContentPack::loadCandidate(manifest, contract, data);
        const auto id = pack.identity().id;
        if (pack._inputBytes > maxSelectionBytes - inputBytes)
            fail("pack '" + id + "' exceeds the 256 MiB total input budget");
        inputBytes += pack._inputBytes;
        if (!result._packs.emplace(id, std::move(pack)).second)
            fail("duplicate pack id '" + id + "'");
    }

    std::map<std::string, std::size_t> remaining;
    std::map<std::string, std::set<std::string>> dependents;
    std::set<std::string> ready;
    for (const auto &[id, pack] : result._packs) {
        remaining[id] = pack._dependencies.size();
        for (const auto &[dependency, release] : pack._dependencies) {
            const auto found = result._packs.find(dependency);
            if (found == result._packs.end())
                fail("pack '" + id + "' requires missing dependency '" + dependency + "'");
            if (found->second.identity().version != release)
                fail("pack '" + id + "' requires '" + dependency + "' version '" + release
                     + "', selected '" + found->second.identity().version + "'");
            dependents[dependency].insert(id);
            HE_DEBUG(2, Debug::Component::Content, "Dependency resolved pack=%s requires=%s version=%s",
                     id.c_str(), dependency.c_str(), release.c_str());
        }
        if (pack._dependencies.empty())
            ready.insert(id);
    }
    while (!ready.empty()) {
        const auto id = *ready.begin();
        ready.erase(ready.begin());
        result._order.push_back(id);
        for (const auto &dependent : dependents[id])
            if (--remaining.at(dependent) == 0)
                ready.insert(dependent);
    }
    if (result._order.size() != result._packs.size()) {
        std::string affected;
        for (const auto &[id, count] : remaining)
            if (count) affected += " '" + id + "'";
        fail("dependency cycle prevents loading:" + affected);
    }

    // Validate against original owner catalogs, before applying any contribution.
    for (const auto &id : result._order) {
        const auto &pack = result._packs.at(id);
        for (const auto &translation : pack._translations) {
            const auto &owner = result._packs.at(translation.namespaceId);
            const auto label = "pack '" + id + "' translating '" + translation.namespaceId + "' locale '" + translation.locale + "'";
            if (owner._catalogs.empty())
                fail(label + ": target has no owned catalog namespace");
            const auto &defaults = owner._catalogs.at(owner.identity().defaultLocale);
            const auto existingLocale = owner._catalogs.find(translation.locale);
            for (const auto &[key, message] : translation.messages) {
                if (!defaults.contains(key))
                    fail(label + ": unknown owner key '" + key + "'");
                if (!message.compatible(defaults.at(key)))
                    fail(label + ": key '" + key + "' format/signature differs from owner default");
                const bool existing = existingLocale != owner._catalogs.end() && existingLocale->second.contains(key);
                if (existing != translation.replaces.contains(key))
                    fail(label + ": key '" + key + (existing ? "' requires an explicit replacement" : "' has no owner-locale replacement target"));
                auto &providers = result._providers[translation.namespaceId + ":" + key];
                const auto [found, inserted] = providers.emplace(translation.locale, id);
                if (!inserted)
                    fail(label + ": competing providers '" + found->second + "' and '" + id + "' for key '" + key + "'");
            }
        }
    }
    for (const auto &id : result._order) {
        auto &pack = result._packs.at(id);
        for (const auto &translation : pack._translations) {
            auto &owner = result._packs.at(translation.namespaceId);
            auto &target = owner._catalogs[translation.locale];
            for (const auto &[key, message] : translation.messages) {
                // Plain owner defaults can also feed raw compatibility fields.
                if (translation.locale == owner.identity().defaultLocale && !target.at(key).formatter)
                    result._replacedOwnerDefaultText.emplace(translation.namespaceId + ":" + key, target.at(key).text);
                target[key] = message;
            }
        }
        pack._translations.clear();
    }
    HE_DEBUG(1, Debug::Component::Content, "Catalog selection ready packs=%zu input-bytes=%zu",
             result._order.size(), inputBytes);
    return result;
}

CatalogSelection CatalogSet::lookup(std::string_view locale, std::string_view qualifiedId) const {
    return resolve(locale, qualifiedId, nullptr);
}

std::string CatalogSet::lookupOwnerDefaultText(std::string_view qualifiedId) const {
    const auto original = _replacedOwnerDefaultText.find(qualifiedId);
    if (original != _replacedOwnerDefaultText.end()) return original->second;
    const auto colon = qualifiedId.find(':');
    const auto owner = colon == qualifiedId.npos ? _packs.end() : _packs.find(qualifiedId.substr(0, colon));
    if (owner == _packs.end() || owner->second._catalogs.empty())
        fail("no owned catalog for '" + std::string(qualifiedId) + "'");
    return owner->second.lookupOwned(owner->second.identity().defaultLocale, qualifiedId).text;
}

CatalogSelection CatalogSet::format(std::string_view locale, std::string_view qualifiedId,
                                    const MessageArguments &arguments) const {
    return resolve(locale, qualifiedId, &arguments);
}

CatalogSelection CatalogSet::resolve(std::string_view locale, std::string_view qualifiedId,
                                     const MessageArguments *arguments) const {
    const auto colon = qualifiedId.find(':');
    const auto owner = colon == qualifiedId.npos ? _packs.end() : _packs.find(qualifiedId.substr(0, colon));
    if (owner == _packs.end() || owner->second._catalogs.empty()) {
        std::string enabled;
        for (const auto &id : _order) enabled += " '" + id + "'";
        fail("no owned namespace for qualified string id '" + std::string(qualifiedId) + "'; enabled:" + enabled);
    }
    auto message = owner->second.lookupOwned(locale, qualifiedId, arguments);
    std::string provider = owner->first;
    const auto overrides = _providers.find(qualifiedId);
    if (overrides != _providers.end()) {
        const auto found = overrides->second.find(message.locale);
        if (found != overrides->second.end())
            provider = found->second;
    }
    return {std::move(message), owner->first, std::move(provider)};
}

std::map<std::string, CatalogCoverage, std::less<>> CatalogSet::coverage(std::string_view locale) const {
    if (!validCatalogLocale(locale)) fail("invalid requested locale '" + std::string(locale) + "'");
    std::map<std::string, CatalogCoverage, std::less<>> result;
    for (const auto &[owner, pack] : _packs) {
        if (pack._catalogs.empty()) continue;
        const auto &defaultLocale = pack.identity().defaultLocale;
        const auto &defaults = pack._catalogs.at(defaultLocale);
        const auto requested = pack._catalogs.find(locale);
        auto &entry = result[owner];
        entry.defaultLocale = defaultLocale;
        entry.total = defaults.size();
        for (const auto &[key, message] : defaults) {
            (void)message;
            if (requested == pack._catalogs.end() || !requested->second.contains(key))
                entry.fallback.push_back(key);
        }
    }
    return result;
}

const PackIdentity &CatalogSet::identity(std::string_view id) const {
    const auto found = _packs.find(id);
    if (found == _packs.end())
        fail("unknown pack id '" + std::string(id) + "'");
    return found->second.identity();
}

} // namespace HackerElite
