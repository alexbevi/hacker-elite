// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_pack.h"
#include "content/json_detail.h"
#include "content/manifest_detail.h"
#include "content/sha256.h"
#include "resources/detail.h"
#include "debug/log.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <initializer_list>
#include <set>
#include <span>
#include <stdexcept>
#include <vector>

namespace HackerElite {
namespace {

using ContentDetail::Json;
using ContentDetail::digit;
using ContentDetail::fail;
using ContentDetail::fields;
using ContentDetail::identifier;
using ContentDetail::lower;
using ContentDetail::split;
using ContentDetail::text;
using ContentDetail::version;
constexpr std::size_t maxBehaviorEntries = 512;
constexpr std::size_t maxManifestBytes = 1024 * 1024;
constexpr std::size_t maxCatalogBytes = 8 * 1024 * 1024;
constexpr std::size_t maxPackBytes = 64 * 1024 * 1024;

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


std::uint64_t unsignedValue(const Json &value, std::uint64_t maximum, const std::string &context) {
    if (!value.is_number_unsigned() || value.get<std::uint64_t>() == 0 || value.get<std::uint64_t>() > maximum)
        fail(context, "expected a positive integer within the supported range");
    return value.get<std::uint64_t>();
}

std::string readScript(const std::filesystem::path &root, const std::string &path, std::size_t &total,
                       const std::string &label) {
    std::vector<std::uint8_t> bytes;
    try { bytes = Detail::readFile(containedFile(root, path), std::min(maxScriptSourceBytes, maxPackBytes - total)); }
    catch (const std::exception &error) { fail(label + " script '" + path + "' (1 MiB file/64 MiB pack input)", error.what()); }
    total += bytes.size();
    const std::string source(bytes.begin(), bytes.end());
    if (source.empty() || source.front() == '\x1b' || source.find('\0') != source.npos)
        fail(label, "expected nonempty text-only Lua source without NUL");
    try { (void)Json(source).dump(); }
    catch (const Json::exception &error) { fail(label, std::string("Lua source must be UTF-8: ") + error.what()); }
    return source;
}

std::vector<std::string> readImports(const Json &entry, const std::string &label, const std::string &domain) {
    std::vector<std::string> result;
    if (!entry.contains("imports")) return result;
    const auto &imports = entry.at("imports");
    if (!imports.is_array() || imports.size() > 16) fail(label, "expected at most 16 " + domain + " imports");
    for (const auto &item : imports) {
        auto name = text(item, label + " import", 128);
        if (!identifier(name, false)) fail(label, "invalid local " + domain + " import '" + name + "'");
        if (std::ranges::find(result, name) != result.end()) fail(label, "duplicate " + domain + " import '" + name + "'");
        result.push_back(std::move(name));
    }
    return result;
}

std::vector<std::string> moduleOrder(const ScriptModules &modules, std::span<const std::string> imports,
                                     const std::string &label, const std::string &domain) {
    std::vector<std::string> order;
    std::set<std::string> active, done;
    const auto visit = [&](auto &self, std::span<const std::string> dependencies, const std::string &source) -> void {
        for (const auto &name : dependencies) {
            if (done.contains(name)) continue;
            const auto found = modules.find(name);
            if (found == modules.end()) fail(label + " " + source, "unknown " + domain + " module '" + name + "'");
            if (!active.insert(name).second) fail(label + " " + source, "cyclic " + domain + " import '" + name + "'");
            self(self, found->second.imports, found->second.script);
            active.erase(name);
            done.insert(name);
            order.push_back(name);
        }
    };
    visit(visit, imports, "");
    return order;
}

ScriptModuleSource readModuleSource(const Json &entry, const std::string &label, const std::string &domain,
                                   const std::filesystem::path &root, std::set<std::string> &paths, std::size_t &total,
                                   const ScriptModuleSource *shared = nullptr) {
    auto script = text(entry.at("script"), label + " script", 240);
    auto imports = readImports(entry, label, domain);
    if (shared && shared->script == script && shared->imports.empty() && imports.empty())
        return *shared;
    if (!paths.insert(script).second) fail(label, "script path is already used by another file role");
    auto source = readScript(root, script, total, label);
    return {std::move(script), std::move(source), std::move(imports)};
}

ScriptModules readPrivateModules(const Json &declarations, const std::string &context, const std::string &domain,
                                 const std::filesystem::path &root, std::set<std::string> &paths, std::size_t &total,
                                 const ScriptModules *shared = nullptr) {
    if (!declarations.is_object() || declarations.size() > 64)
        fail(context, "expected at most 64 " + domain + " modules");
    ScriptModules modules;
    for (const auto &[id, entry] : declarations.items()) {
        const auto label = context + " " + domain + " module '" + id + "'";
        if (!identifier(id, false)) fail(label, "invalid local " + domain + " module id");
        fields(entry, {"script"}, label, {"imports"});
        const ScriptModuleSource *source = nullptr;
        if (shared) {
            const auto existing = shared->find(id);
            if (existing != shared->end()) source = &existing->second;
        }
        modules.emplace(id, readModuleSource(entry, label, domain, root, paths, total, source));
    }
    for (const auto &[id, module] : modules)
        moduleOrder(modules, module.imports, context + " " + module.script, domain);
    return modules;
}

GameplayPack readGameplay(const Json &manifest, const std::filesystem::path &root, const PackIdentity &identity,
                          const std::map<std::string, std::string, std::less<>> &dependencies,
                          const std::set<std::string> &features, const PackLoadContract &contract,
                          const std::optional<PackLoadContract::FeaturePrerequisites::Rules> &prerequisites,
                          std::set<std::string> &paths, std::size_t &total) {
    const auto context = "Pack '" + identity.id + "' gameplay";
    const auto &behaviors = manifest.at("behaviors");
    if (!behaviors.is_object() || behaviors.empty() || behaviors.size() > maxBehaviorEntries)
        fail(context, "expected 1.." + std::to_string(maxBehaviorEntries) + " behavior declarations");
    GameplayPack result;
    result.requirements = features;
    result.requirements.erase("views-v1");
    result.requirements.erase("desktop-forms-v1");
    Json normalized = Json::object(), scripts = Json::object(), usedModules = Json::object();
    // Reject oversized candidates before hashing; actual reads enforce the budget again.
    std::set<std::string> declaredScripts;
    std::size_t estimated = total;
    for (const auto &[id, entry] : behaviors.items()) {
        const auto label = context + " behavior '" + id + "'";
        if (!identifier(id, false)) fail(label, "invalid local behavior id");
        fields(entry, {"script", "exports", "state_schema"}, label,
               {"limits", "one_shot", "imports", "event_effect", "requires_capture"});
        const auto script = text(entry.at("script"), label + " script", 240);
        if (!declaredScripts.insert(script).second) continue;
        if (!paths.insert(script).second) fail(label, "script path is already used by another file role");
        const auto size = std::filesystem::file_size(containedFile(root, script));
        if (size > maxScriptSourceBytes) fail(label, "source exceeds the 1 MiB script input limit");
        if (size > maxPackBytes - estimated) fail(label, "source exceeds the 64 MiB pack input limit");
        estimated += static_cast<std::size_t>(size);
    }
    if (manifest.contains("behavior_modules"))
        result.modules = readPrivateModules(manifest.at("behavior_modules"), context, "behavior", root, paths, total);
    for (const auto &[id, entry] : behaviors.items()) {
        const auto label = context + " behavior '" + id + "'";
        BehaviorDeclaration declaration;
        declaration.script = text(entry.at("script"), label + " script", 240);
        declaration.imports = readImports(entry, label, "behavior");
        declaration.moduleOrder = moduleOrder(result.modules, declaration.imports, label + " " + declaration.script, "behavior");
        for (const auto &name : declaration.moduleOrder) {
            if (usedModules.contains(name)) continue;
            const auto &file = result.modules.at(name);
            usedModules[name] = {{"script", file.script}, {"imports", file.imports},
                                 {"sha256", ContentDetail::sha256(file.source)}};
        }
        if (!result.scripts.contains(declaration.script)) {
            auto source = readScript(root, declaration.script, total, label);
            const auto digest = ContentDetail::sha256(source);
            scripts[declaration.script] = digest;
            result.scripts.emplace(declaration.script, ScriptSnapshot{std::move(source), digest});
        }
        const auto &exports = entry.at("exports");
        if (!exports.is_object() || exports.empty() || exports.size() > 32) fail(label, "expected 1..32 exports");
        Json publicExports = Json::object();
        for (const auto &[name, operation] : exports.items()) {
            const auto call = label + " export '" + name + "'";
            if (!scriptIdentifier(name)) fail(call, "invalid public export name");
            fields(operation, {"function", "arguments", "result"}, call, {"optional"});
            BehaviorExport value;
            value.function = text(operation.at("function"), call + " function", 64);
            if (!scriptIdentifier(value.function)) fail(call, "invalid Lua function name");
            const auto &arguments = operation.at("arguments");
            if (!arguments.is_array() || arguments.size() > 16) fail(call, "expected at most 16 primitive argument kinds");
            for (const auto &argument : arguments) {
                const auto kind = scriptKind(text(argument, call + " argument kind", 16));
                if (!kind) fail(call, "unsupported argument kind");
                value.arguments.push_back(*kind);
            }
            const auto kind = scriptKind(text(operation.at("result"), call + " result kind", 16));
            if (!kind) fail(call, "unsupported result kind");
            value.result = *kind;
            if (operation.contains("optional")) {
                if (!features.contains("optional-exports-v1")) fail(call, "optional requires optional-exports-v1");
                if (!operation.at("optional").is_boolean()) fail(call, "optional must be boolean");
                value.optional = operation.at("optional").get<bool>();
            }
            publicExports[name] = operation;
            if (!value.optional) publicExports[name].erase("optional");
            declaration.exports.emplace(name, std::move(value));
        }
        const auto &state = entry.at("state_schema");
        if (!state.is_null()) declaration.stateSchema = static_cast<std::uint32_t>(unsignedValue(state, UINT32_MAX, label + " state_schema"));
        if (entry.contains("one_shot")) {
            if (!entry.at("one_shot").is_boolean()) fail(label, "one_shot must be boolean");
            declaration.oneShot = entry.at("one_shot").get<bool>();
        }
        if (entry.contains("requires_capture")) {
            if (!entry.at("requires_capture").is_boolean()) fail(label, "requires_capture must be boolean");
            declaration.requiresCapture = entry.at("requires_capture").get<bool>();
        }
        if (entry.contains("event_effect")) {
            declaration.eventEffect = text(entry.at("event_effect"), label + " event_effect", 64);
            if (!identifier(declaration.eventEffect, false)) fail(label, "invalid event effect id");
        }
        if ((declaration.oneShot || declaration.requiresCapture || !declaration.eventEffect.empty()) &&
            (declaration.stateSchema || declaration.exports.size() != 2 ||
             !declaration.exports.contains("accepts") || !declaration.exports.contains("dispatch")))
            fail(label, "event metadata requires a stateless event handler");
        if (entry.contains("limits")) {
            const auto &limits = entry.at("limits");
            fields(limits, {"heap_bytes", "instructions", "host_calls"}, label + " limits");
            declaration.limits.heapBytes = static_cast<std::size_t>(unsignedValue(limits.at("heap_bytes"), 64 * 1024 * 1024, label + " heap_bytes"));
            declaration.limits.instructions = unsignedValue(limits.at("instructions"), 10000000, label + " instructions");
            declaration.limits.hostCalls = static_cast<unsigned>(unsignedValue(limits.at("host_calls"), 65536, label + " host_calls"));
        }
        if (!declaration.limits.valid()) fail(label, "limits exceed the supported ScriptProgram ranges");
        normalized[id] = {{"script", declaration.script}, {"exports", std::move(publicExports)}, {"state_schema", state},
            {"limits", {{"heap_bytes", declaration.limits.heapBytes}, {"instructions", declaration.limits.instructions}, {"host_calls", declaration.limits.hostCalls}}}};
        if (declaration.oneShot) normalized[id]["one_shot"] = true;
        if (declaration.requiresCapture) normalized[id]["requires_capture"] = true;
        if (!declaration.eventEffect.empty()) normalized[id]["event_effect"] = declaration.eventEffect;
        if (!declaration.imports.empty()) normalized[id]["imports"] = declaration.imports;
        result.behaviors.emplace(id, std::move(declaration));
    }
    const auto &replacements = manifest.at("replacements");
    if (!replacements.is_object() || replacements.size() > maxBehaviorEntries)
        fail(context, "expected at most " + std::to_string(maxBehaviorEntries) + " behavior replacements");
    for (const auto &[target, provider] : replacements.items()) {
        const auto colon = target.find(':');
        if (colon == target.npos || !identifier(target.substr(0, colon), true) || !identifier(target.substr(colon + 1), false)
            || !dependencies.contains(target.substr(0, colon)))
            fail(context, "replacement target must be qualified by a direct dependency: '" + target + "'");
        const auto local = text(provider, context + " replacement provider", 128);
        if (!result.behaviors.contains(local)) fail(context, "unknown local replacement provider '" + local + "'");
        result.replacements.emplace(target, local);
    }
    const auto &schema = contract.behaviorRegistrations;
    if (schema && manifest.contains(schema->field)) {
        const auto &registrations = manifest.at(schema->field);
        const std::string entryName{schema->entry};
        if (!registrations.is_object() || registrations.empty() || registrations.size() > 256)
            fail(context, "expected 1..256 " + entryName + " declarations");
        for (const auto &[id, entry] : registrations.items()) {
            const auto label = context + " " + entryName + " '" + id + "'";
            if (!identifier(id, false)) fail(label, "invalid local " + entryName + " id");
            const auto local = text(entry, label + " behavior", 128);
            if (!result.behaviors.contains(local))
                fail(label, "unknown local " + entryName + " behavior '" + local + "'");
            result.registeredBehaviors.emplace(id, local);
        }
    }
    auto gameplayFeatures = Json::array();
    for (const auto &feature : result.requirements)
        if (feature != "catalogs-v1" && feature != "translations-v1" && feature != "messageformat-v1")
            gameplayFeatures.push_back(feature);
    Json record{{"kind", contract.packRecordKind}, {"pack_id", identity.id}, {"runtime_contract", contract.runtimeContract},
        {"script_api", 1}, {"lua", "5.5"}, {"requires", std::move(gameplayFeatures)}, {"behaviors", std::move(normalized)},
        {"scripts", std::move(scripts)}, {"replacements", replacements}};
    if (!usedModules.empty()) record["behavior_modules"] = std::move(usedModules);
    if (!result.registeredBehaviors.empty()) record[schema->field] = result.registeredBehaviors;
    if (prerequisites) {
        auto table = Json::object();
        for (const auto &[feature, clauses] : *prerequisites) {
            auto requirements = Json::array();
            for (const auto &clause : clauses)
                requirements.push_back(clause.size() == 1 ? Json(*clause.begin()) : Json(clause));
            table[feature] = std::move(requirements);
        }
        record["feature_prerequisites"] = std::move(table);
    }
    result.canonical = record.dump();
    result.sha256 = ContentDetail::sha256(result.canonical);
    return result;
}

} // namespace

bool validContentPackId(std::string_view id) { return identifier(id, true); }
bool validCatalogLocale(std::string_view locale) { return localeId(locale); }

bool validBehaviorRegistrationId(std::string_view id) {
    const auto colon = id.find(':');
    return colon != id.npos && validContentPackId(id.substr(0, colon)) && identifier(id.substr(colon + 1), false);
}

namespace {
bool supportedFeature(std::string_view feature, const PackLoadContract &contract) {
    constexpr auto formatFeatures = std::to_array<std::string_view>({
        "behaviors-v1", "catalogs-v1", "messageformat-v1",
        "optional-exports-v1", "translations-v1", "views-v1", "desktop-forms-v1",
    });
    return std::ranges::find(formatFeatures, feature) != formatFeatures.end() ||
           (contract.behaviorRegistrations && feature == contract.behaviorRegistrations->feature) ||
           contract.supportsFeature(feature);
}

auto readFeaturePrerequisites(const Json &declaration, const PackLoadContract &contract,
                              const std::string &context) {
    if (!declaration.is_object()) fail(context, "expected an object of feature prerequisites");
    PackLoadContract::FeaturePrerequisites::Rules rules;
    for (const auto &[feature, requirements] : declaration.items()) {
        if (!supportedFeature(feature, contract) || !requirements.is_array() || requirements.empty())
            fail(context, "invalid prerequisites for '" + feature + "'");
        auto &clauses = rules[feature];
        for (const auto &value : requirements) {
            PackLoadContract::FeaturePrerequisites::Alternatives clause;
            const auto add = [&](const Json &entry) {
                const auto name = text(entry, context + " prerequisite", 32);
                if (name == feature || !supportedFeature(name, contract) || !clause.insert(name).second)
                    fail(context, "invalid or duplicate prerequisite '" + name + "' for '" + feature + "'");
            };
            if (value.is_array()) {
                if (value.empty()) fail(context, "empty prerequisite alternatives for '" + feature + "'");
                for (const auto &entry : value) add(entry);
            } else {
                add(value);
            }
            if (clauses.contains(clause)) {
                if (clause.size() == 1)
                    fail(context, "invalid or duplicate prerequisite '" + *clause.begin() + "' for '" + feature + "'");
                fail(context, "duplicate prerequisite alternatives for '" + feature + "'");
            }
            clauses.insert(std::move(clause));
        }
    }
    return rules;
}

std::set<std::string> readManifestFeatures(const Json &manifest, const PackLoadContract &contract,
                                           const std::string &context) {
    const auto &requirements = manifest.at("requires");
    if (!requirements.is_array() || requirements.empty())
        fail(context, "requires must declare supported pack features");
    std::set<std::string> features;
    for (const auto &value : requirements) {
        const auto feature = text(value, context + " required feature", 32);
        if (!supportedFeature(feature, contract) || !features.insert(feature).second)
            fail(context, "unsupported or duplicate required feature '" + feature + "'");
    }
    if (!features.contains("catalogs-v1"))
        fail(context, "requires must include catalogs-v1");
    const bool translations = features.contains("translations-v1");
    const bool gameplay = features.contains("behaviors-v1");
    if (const auto &schema = contract.behaviorRegistrations) {
        const std::string feature{schema->feature};
        const bool supported = features.contains(feature);
        if (manifest.contains(schema->field) != supported || (supported && !gameplay))
            fail(context, std::string(schema->field) + " and " + feature + " require each other and behaviors-v1");
    }
    if (features.contains("optional-exports-v1") && !gameplay)
        fail(context, "optional-exports-v1 requires behaviors-v1");
    const bool views = features.contains("views-v1");
    if (!views && features.contains("desktop-forms-v1")) fail(context, "desktop-forms-v1 requires views-v1");
    if (!views && manifest.contains("entry")) fail(context, "entry requires views-v1");
    if (!views && manifest.contains("view_modules")) fail(context, "view_modules requires views-v1");
    if (!gameplay && manifest.contains("behavior_modules")) fail(context, "behavior_modules requires behaviors-v1");
    if (manifest.contains("views") != views) fail(context, "views and views-v1 require each other");
    for (const auto field : {"behaviors", "replacements"})
        if (manifest.contains(field) != gameplay) fail(context, "behaviors-v1 requires behaviors/replacements fields");
    for (const auto field : {"script_api", "lua"})
        if (manifest.contains(field) != (gameplay || views))
            fail(context, "script_api and lua require behaviors-v1 or views-v1 and vice versa");
    if (gameplay || views) {
        unsignedValue(manifest.at("script_api"), 1, context + " script_api");
        if (text(manifest.at("lua"), context + " lua", 16) != "5.5") fail(context, "expected Lua language 5.5");
    }
    if (translations) {
        if (!manifest.contains("dependencies") || !manifest.contains("translations"))
            fail(context, "translations-v1 requires dependencies and translations fields");
    } else if (manifest.contains("translations") || (manifest.contains("dependencies") && !gameplay && !views)) {
        fail(context, "dependencies/translations fields require translations-v1");
    }
    return features;
}
} // namespace

ContentPack ContentPack::load(const std::filesystem::path &directory, const PackLoadContract &contract,
                              const IcuData *icuData) {
    const auto manifest = readManifest(directory, contract);
    manifest.validatePrerequisites(manifest.prerequisites ? *manifest.prerequisites : defaultPrerequisites(contract));
    return loadCandidate(manifest, contract, icuData);
}

ContentPack::Prerequisites ContentPack::defaultPrerequisites(const PackLoadContract &contract) {
    if (!contract.prerequisitePolicy || contract.prerequisitePolicy->defaults.empty()) return {};
    return readFeaturePrerequisites(Json::parse(contract.prerequisitePolicy->defaults), contract,
                                    "Built-in feature prerequisites");
}

void ContentDetail::PackManifest::validatePrerequisites(const PackLoadContract::FeaturePrerequisites::Rules &rules) const {
    for (const auto &feature : features) {
        const auto rule = rules.find(feature);
        if (rule == rules.end()) continue;
        for (const auto &clause : rule->second) {
            if (std::ranges::any_of(clause, [&](const auto &name) { return features.contains(name); }))
                continue;

            std::string message = feature + " requires ";
            if (clause.size() > 1) message += "one of ";
            for (auto choice = clause.begin(); choice != clause.end(); ++choice) {
                if (choice != clause.begin()) message += ", ";
                message += *choice;
            }
            fail(context, message);
        }
    }
}

ContentDetail::PackManifest ContentPack::readManifest(const std::filesystem::path &directory,
                                                       const PackLoadContract &contract) {
    ContentDetail::PackManifest candidate;
    candidate.root = std::filesystem::canonical(directory);
    candidate.source = readJson(candidate.root, "manifest.json", maxManifestBytes, candidate.bytes);
    candidate.context = Detail::pathString(candidate.root) + "/manifest.json";
    const auto &manifest = candidate.source;
    const auto &context = candidate.context;
    fields(manifest, {"format_version", "requires", "id", "version", "title", "default_locale", "catalogs", "provenance"}, context,
           {"dependencies", "translations", "script_api", "lua", "behaviors", "replacements", "views",
            "view_modules", "behavior_modules", "entry", "feature_prerequisites"},
           contract.behaviorRegistrations ? contract.behaviorRegistrations->field : std::string_view{});
    version(manifest.at("format_version"), context);
    candidate.features = readManifestFeatures(manifest, contract, context);
    candidate.id = text(manifest.at("id"), context + " id", 128);
    if (contract.rename && candidate.id == contract.rename->retired)
        fail(context, "reserved pack id '" + candidate.id + "' was renamed to '" + std::string(contract.rename->current) + "'");
    if (!validContentPackId(candidate.id))
        fail(context, "invalid pack id '" + candidate.id + "'");
    if (manifest.contains("feature_prerequisites")) {
        if (!candidate.features.contains("behaviors-v1") || !contract.prerequisitePolicy ||
            candidate.id != contract.prerequisitePolicy->owner)
            fail(context, "feature prerequisites require the configured gameplay policy owner");
        const auto &declaration = manifest.at("feature_prerequisites");
        if (declaration.is_string()) {
            candidate.prerequisitePath = text(declaration, context + " feature prerequisites path", 240);
            if (candidate.prerequisitePath == "manifest.json")
                fail(context, "feature prerequisites require a distinct file");
            const auto policy = readJson(candidate.root, candidate.prerequisitePath, maxManifestBytes, candidate.bytes);
            candidate.prerequisites = readFeaturePrerequisites(policy, contract, context + " " + candidate.prerequisitePath);
        } else {
            candidate.prerequisites = readFeaturePrerequisites(declaration, contract, context);
        }
    }
    return candidate;
}

ContentPack ContentPack::loadCandidate(const ContentDetail::PackManifest &candidate, const PackLoadContract &contract,
                                       const IcuData *icuData) {
    const auto &root = candidate.root;
    const auto &context = candidate.context;
    const auto &manifest = candidate.source;
    const auto &features = candidate.features;
    std::size_t total = candidate.bytes;
    const bool translations = features.contains("translations-v1");
    const bool gameplay = features.contains("behaviors-v1");
    const bool views = features.contains("views-v1");
    ContentPack pack;
    auto &identity = pack._identity;
    identity.id = candidate.id;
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
        if ((!translations && !gameplay && !views) || !manifest.at("default_locale").is_null())
            fail(context, "only translation/behavior/view packs may use empty catalogs and null default_locale");
    } else {
        identity.defaultLocale = text(manifest.at("default_locale"), context + " default_locale", 32);
        if (!localeId(identity.defaultLocale) || !catalogs.contains(identity.defaultLocale))
            fail(context, "catalogs must declare a valid default locale");
    }
    std::set<std::string> paths{"manifest.json"};
    if (!candidate.prerequisitePath.empty()) paths.insert(candidate.prerequisitePath);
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
        return ContentDetail::readCatalog(data, locale, label, features.contains("messageformat-v1"),
                                          [&] { return icuData; });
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
    if (translations || gameplay || views) {
        if (!manifest.contains("dependencies")) fail(context, "behavior/translation/view packs require dependencies");
        const auto &dependencies = manifest.at("dependencies");
        if (!dependencies.is_object() || dependencies.size() > 128)
            fail(context, "dependencies must be an object with at most 128 pack IDs");
        for (const auto &[id, release] : dependencies.items()) {
            if (contract.rename && id == contract.rename->retired)
                fail(context, "dependency '" + id + "' was renamed to '" + std::string(contract.rename->current) +
                              "'. Update qualified references too");
            const auto value = text(release, context + " dependency '" + id + "'", 32);
            if (!identifier(id, true) || id == identity.id || !releaseVersion(value))
                fail(context, "invalid dependency id/version or self dependency '" + id + "'");
            pack._dependencies.emplace(id, value);
        }
    }
    if (translations) {
        const auto &contributions = manifest.at("translations");
        if (!contributions.is_array() || contributions.size() > 256 || (catalogs.empty() && contributions.empty() && !gameplay && !views))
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
    if (gameplay)
        pack._gameplay = readGameplay(manifest, root, identity, pack._dependencies, features, contract,
                                      candidate.prerequisites, paths, total);
    if (views) {
        if (manifest.contains("view_modules"))
            pack._viewModules = readPrivateModules(manifest.at("view_modules"), context, "view", root, paths, total,
                                                   pack._gameplay ? &pack._gameplay->modules : nullptr);

        const auto &entries = manifest.at("views");
        if (manifest.contains("entry")) {
            if (entries.contains("entry")) fail(context, "entry conflicts with a named view");
            const auto &entry = manifest.at("entry");
            fields(entry, {"script"}, context + " entry", {"imports"});
            View view;
            const auto label = context + " entry";
            view.file = readModuleSource(entry, label, "view", root, paths, total);
            view.moduleOrder = moduleOrder(pack._viewModules, view.file.imports, label + " " + view.file.script, "view");
            pack._views.emplace("entry", std::move(view));
        }
        if (!entries.is_object() || entries.empty() || entries.size() > 512)
            fail(context, "expected 1..512 view declarations");
        for (const auto &[id, entry] : entries.items()) {
            const auto label = context + " view '" + id + "'";
            if (!identifier(id, false)) fail(label, "invalid local view id");
            fields(entry, {"script"}, label, {"replaces", "imports", "desktop_form", "desktop_snapshot"});
            View view;
            if (entry.contains("desktop_form")) {
                if (!features.contains("desktop-forms-v1") || !entry.at("desktop_form").is_boolean() || id == "entry")
                    fail(label, "desktop_form requires desktop-forms-v1 and a named non-entry view");
                view.desktopForm = entry.at("desktop_form").get<bool>();
            }
            if (entry.contains("desktop_snapshot")) {
                view.desktopSnapshot = text(entry.at("desktop_snapshot"), label + " desktop_snapshot", 128);
                if (!view.desktopForm || !identifier(view.desktopSnapshot, false) || entry.contains("replaces"))
                    fail(label, "desktop_snapshot requires an original desktop form and a snapshot identifier");
            }
            view.file = readModuleSource(entry, label, "view", root, paths, total);
            view.moduleOrder = moduleOrder(pack._viewModules, view.file.imports, label + " " + view.file.script, "view");
            if (entry.contains("replaces")) {
                view.replaces = text(entry.at("replaces"), label + " replaces", 257);
                const auto colon = view.replaces.find(':');
                if (colon == view.replaces.npos || !pack._dependencies.contains(view.replaces.substr(0, colon)) ||
                    !identifier(view.replaces.substr(colon + 1), false))
                    fail(label, "view replacement must target a direct dependency");
            }
            pack._views.emplace(id, std::move(view));
        }
    }
    pack._inputBytes = total;
    HE_DEBUG(2, Debug::Component::Content, "Loaded pack=%s version=%s catalogs=%zu gameplay=%d bytes=%zu",
             identity.id.c_str(), identity.version.c_str(), pack._catalogs.size(), gameplay, total);
    return pack;
}

void ContentPack::requireResolved() const {
    if (!_dependencies.empty() || !_translations.empty() || _catalogs.empty())
        fail("Pack '" + _identity.id + "'", "lookup requires CatalogSet dependency/translation resolution");
}

CatalogText ContentPack::lookup(std::string_view locale, std::string_view qualifiedId) const {
    requireResolved();
    return lookupOwned(locale, qualifiedId);
}

CatalogText ContentPack::format(std::string_view locale, std::string_view qualifiedId,
                                const MessageArguments &arguments) const {
    requireResolved();
    return lookupOwned(locale, qualifiedId, &arguments);
}

CatalogText ContentPack::lookupOwned(std::string_view locale, std::string_view qualifiedId,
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
        return {std::move(rendered), selectedLocale, locale != selectedLocale};
    } catch (const std::exception &error) {
        fail(context + " locale '" + selectedLocale + "'", error.what());
    }
}

} // namespace HackerElite
