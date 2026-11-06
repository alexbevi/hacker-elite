// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_pack.h"
#include "content/json_detail.h"
#include "content/sha256.h"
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


std::uint64_t unsignedValue(const Json &value, std::uint64_t maximum, const std::string &context) {
    if (!value.is_number_unsigned() || value.get<std::uint64_t>() == 0 || value.get<std::uint64_t>() > maximum)
        fail(context, "expected a positive integer within the supported range");
    return value.get<std::uint64_t>();
}

GameplayPack readGameplay(const Json &manifest, const std::filesystem::path &root, const PackIdentity &identity,
                          const std::map<std::string, std::string, std::less<>> &dependencies,
                          const std::set<std::string> &features, std::set<std::string> &paths, std::size_t &total) {
    const auto context = "Pack '" + identity.id + "' gameplay";
    if (unsignedValue(manifest.at("script_api"), 1, context + " script_api") != 1)
        fail(context, "unsupported script_api");
    if (text(manifest.at("lua"), context + " lua", 16) != "5.5") fail(context, "expected Lua language 5.5");
    const auto &behaviors = manifest.at("behaviors");
    if (!behaviors.is_object() || behaviors.empty() || behaviors.size() > 256)
        fail(context, "expected 1..256 behavior declarations");
    GameplayPack result;
    result.requirements = features;
    Json normalized = Json::object(), modules = Json::object();
    // Reject oversized candidates before hashing; actual reads enforce the budget again.
    std::set<std::string> declaredScripts;
    std::size_t estimated = total;
    for (const auto &[id, entry] : behaviors.items()) {
        const auto label = context + " behavior '" + id + "'";
        if (!identifier(id, false)) fail(label, "invalid local behavior id");
        fields(entry, {"script", "exports", "state_schema"}, label, {"limits"});
        const auto script = text(entry.at("script"), label + " script", 240);
        if (!declaredScripts.insert(script).second) continue;
        if (!paths.insert(script).second) fail(label, "script path is already used by another file role");
        const auto size = std::filesystem::file_size(containedFile(root, script));
        if (size > maxScriptSourceBytes) fail(label, "source exceeds the 1 MiB script input limit");
        if (size > maxPackBytes - estimated) fail(label, "source exceeds the 64 MiB pack input limit");
        estimated += static_cast<std::size_t>(size);
    }
    for (const auto &[id, entry] : behaviors.items()) {
        const auto label = context + " behavior '" + id + "'";
        BehaviorDeclaration declaration;
        declaration.script = text(entry.at("script"), label + " script", 240);
        if (!result.scripts.contains(declaration.script)) {
            std::vector<std::uint8_t> bytes;
            try { bytes = Detail::readFile(containedFile(root, declaration.script), std::min(maxScriptSourceBytes, maxPackBytes - total)); }
            catch (const std::exception &error) { fail(label + " script '" + declaration.script + "' (1 MiB file/64 MiB pack input)", error.what()); }
            total += bytes.size();
            const std::string source(bytes.begin(), bytes.end());
            if (source.empty() || source.front() == '\x1b' || source.find('\0') != source.npos)
                fail(label, "expected nonempty text-only Lua source without NUL");
            try { (void)Json(source).dump(); }
            catch (const Json::exception &error) { fail(label, std::string("Lua source must be UTF-8: ") + error.what()); }
            const auto digest = ContentDetail::sha256(source);
            modules[declaration.script] = digest;
            result.scripts.emplace(declaration.script, ScriptSnapshot{source, digest});
        }
        const auto &exports = entry.at("exports");
        if (!exports.is_object() || exports.empty() || exports.size() > 32) fail(label, "expected 1..32 exports");
        Json publicExports = Json::object();
        for (const auto &[name, operation] : exports.items()) {
            const auto call = label + " export '" + name + "'";
            if (!scriptIdentifier(name)) fail(call, "invalid public export name");
            fields(operation, {"function", "arguments", "result"}, call);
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
            publicExports[name] = operation;
            declaration.exports.emplace(name, std::move(value));
        }
        const auto &state = entry.at("state_schema");
        if (!state.is_null()) declaration.stateSchema = static_cast<std::uint32_t>(unsignedValue(state, UINT32_MAX, label + " state_schema"));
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
        result.behaviors.emplace(id, std::move(declaration));
    }
    const auto &replacements = manifest.at("replacements");
    if (!replacements.is_object() || replacements.size() > 256) fail(context, "expected at most 256 behavior replacements");
    for (const auto &[target, provider] : replacements.items()) {
        const auto colon = target.find(':');
        if (colon == target.npos || !identifier(target.substr(0, colon), true) || !identifier(target.substr(colon + 1), false)
            || !dependencies.contains(target.substr(0, colon)))
            fail(context, "replacement target must be qualified by a direct dependency: '" + target + "'");
        const auto local = text(provider, context + " replacement provider", 128);
        if (!result.behaviors.contains(local)) fail(context, "unknown local replacement provider '" + local + "'");
        result.replacements.emplace(target, local);
    }
    auto gameplayFeatures = Json::array();
    for (const auto &feature : features)
        if (feature != "catalogs-v1" && feature != "translations-v1" && feature != "messageformat-v1") gameplayFeatures.push_back(feature);
    const Json record{{"kind", "hacker-elite.pack-gameplay.v1"}, {"pack_id", identity.id}, {"runtime_contract", scriptRuntimeContract},
        {"script_api", 1}, {"lua", "5.5"}, {"requires", std::move(gameplayFeatures)}, {"behaviors", std::move(normalized)},
        {"scripts", std::move(modules)}, {"replacements", replacements}};
    result.canonical = record.dump();
    result.sha256 = ContentDetail::sha256(result.canonical);
    return result;
}

} // namespace

ContentPack ContentPack::load(const std::filesystem::path &directory, const IcuData *icuData) {
    const auto root = std::filesystem::canonical(directory);
    std::size_t total = 0;
    const auto manifest = readJson(root, "manifest.json", maxManifestBytes, total);
    const auto context = Detail::pathString(root) + "/manifest.json";
    fields(manifest, {"format_version", "requires", "id", "version", "title", "default_locale", "catalogs", "provenance"}, context, {"dependencies", "translations", "script_api", "lua", "behaviors", "replacements"});
    version(manifest.at("format_version"), context);
    const auto &requirements = manifest.at("requires");
    if (!requirements.is_array() || requirements.empty())
        fail(context, "requires must declare supported pack features");
    std::set<std::string> features;
    for (const auto &value : requirements) {
        const auto feature = text(value, context + " required feature", 32);
        if ((feature != "catalogs-v1" && feature != "translations-v1" && feature != "messageformat-v1" && feature != "behaviors-v1" && feature != "login-help-v1" && feature != "login-exit-v1" && feature != "login-navigation-v1" && feature != "login-roster-v1" && feature != "login-retirement-v1" && feature != "login-load-feedback-v1" && feature != "initial-loading-v1" && feature != "initial-loading-scene-v1" && feature != "initial-loading-dialler-v1" && feature != "initial-loading-handoff-v1" && feature != "public-server-about-v1" && feature != "public-server-menu-v1" && feature != "public-server-membership-v1" && feature != "registration-v1" && feature != "gateway-selection-v1" && feature != "gateway-explanation-v1" && feature != "gateway-connection-v1" && feature != "gateway-connection-dialler-v1" && feature != "session-start-date-v1" && feature != "gateway-locations-v1" && feature != "session-initialize-v1" && feature != "gateway-boot-v1" && feature != "login-restore-v1" && feature != "session-clock-v1" && feature != "desktop-header-v1" && feature != "desktop-toolbar-v1" && feature != "desktop-notifications-v1" && feature != "desktop-notifications-sounds-v1" && feature != "desktop-compact-map-v1" && feature != "desktop-expanded-map-v1" && feature != "desktop-route-snapshot-v1" && feature != "desktop-route-edit-v1" && feature != "desktop-disconnect-v1" && feature != "desktop-dialler-v1" && feature != "desktop-bank-pages-v1" && feature != "desktop-bank-account-v1" && feature != "desktop-account-v1" && feature != "desktop-bank-menu-v1" && feature != "desktop-layout-v1" && feature != "desktop-gateway-layout-v1" && feature != "desktop-compose-v1" && feature != "desktop-mail-v1" && feature != "desktop-software-v1" && feature != "desktop-status-v1" && feature != "desktop-memory-v1" && feature != "desktop-hardware-v1" && feature != "desktop-finance-v1" && feature != "desktop-local-v1" && feature != "desktop-quick-link-v1" && feature != "desktop-connection-v1" && feature != "desktop-public-server-v1" && feature != "desktop-map-v1" && feature != "desktop-links-filter-v1" && feature != "desktop-links-v1" && feature != "desktop-navigation-v1" && feature != "session-autosave-v1" && feature != "onboarding-startup-v1" && feature != "menu-music-v1" && feature != "ui-click-v1" && feature != "initial-loading-sounds-v1" && feature != "gateway-connection-sounds-v1" && feature != "gateway-boot-sounds-v1") || !features.insert(feature).second)
            fail(context, "unsupported or duplicate required feature '" + feature + "'");
    }
    if (!features.contains("catalogs-v1"))
        fail(context, "requires must include catalogs-v1");
    const bool translations = features.contains("translations-v1");
    const bool gameplay = features.contains("behaviors-v1");
    for (const auto feature : {"gateway-locations-v1", "session-initialize-v1"})
        if (features.contains(feature) && !gameplay) fail(context, std::string(feature) + " requires behaviors-v1");
    if (features.contains("ui-click-v1") && !gameplay) fail(context, "ui-click-v1 requires behaviors-v1");
    if (features.contains("menu-music-v1") && !gameplay) fail(context, "menu-music-v1 requires behaviors-v1");
    if (features.contains("onboarding-startup-v1") && !gameplay) fail(context, "onboarding-startup-v1 requires behaviors-v1");
    if (features.contains("session-autosave-v1") && !gameplay) fail(context, "session-autosave-v1 requires behaviors-v1");
    if (features.contains("desktop-navigation-v1") && !gameplay) fail(context, "desktop-navigation-v1 requires behaviors-v1");
    if (features.contains("desktop-connection-v1") && !features.contains("desktop-navigation-v1")) fail(context, "desktop-connection-v1 requires desktop-navigation-v1");
    if (features.contains("desktop-account-v1") && !features.contains("desktop-connection-v1")) fail(context, "desktop-account-v1 requires desktop-connection-v1");
    if (features.contains("desktop-bank-pages-v1") && !features.contains("desktop-account-v1")) fail(context, "desktop-bank-pages-v1 requires desktop-account-v1");
    if (features.contains("desktop-bank-account-v1") && (!gameplay || !features.contains("messageformat-v1"))) fail(context, "desktop-bank-account-v1 requires behaviors-v1 and messageformat-v1");
    if (features.contains("desktop-bank-menu-v1") && (!gameplay || !features.contains("messageformat-v1"))) fail(context, "desktop-bank-menu-v1 requires behaviors-v1 and messageformat-v1");
    if (features.contains("desktop-local-v1") && !features.contains("desktop-navigation-v1")) fail(context, "desktop-local-v1 requires desktop-navigation-v1");
    if (features.contains("desktop-layout-v1") && !features.contains("desktop-navigation-v1")) fail(context, "desktop-layout-v1 requires desktop-navigation-v1");
    if (features.contains("desktop-gateway-layout-v1") && (!gameplay || !features.contains("messageformat-v1"))) fail(context, "desktop-gateway-layout-v1 requires behaviors-v1 and messageformat-v1");
    if (features.contains("desktop-compose-v1") && (!gameplay || !features.contains("messageformat-v1"))) fail(context, "desktop-compose-v1 requires behaviors-v1 and messageformat-v1");
    if (features.contains("desktop-mail-v1") && (!gameplay || !features.contains("messageformat-v1"))) fail(context, "desktop-mail-v1 requires behaviors-v1 and messageformat-v1");
    if (features.contains("desktop-software-v1") && (!gameplay || !features.contains("messageformat-v1"))) fail(context, "desktop-software-v1 requires behaviors-v1 and messageformat-v1");
    if (features.contains("desktop-status-v1") && (!gameplay || !features.contains("messageformat-v1"))) fail(context, "desktop-status-v1 requires behaviors-v1 and messageformat-v1");
    if (features.contains("desktop-memory-v1") && (!gameplay || !features.contains("messageformat-v1"))) fail(context, "desktop-memory-v1 requires behaviors-v1 and messageformat-v1");
    if (features.contains("desktop-hardware-v1") && (!gameplay || !features.contains("messageformat-v1"))) fail(context, "desktop-hardware-v1 requires behaviors-v1 and messageformat-v1");
    if (features.contains("desktop-finance-v1") && (!gameplay || !features.contains("messageformat-v1"))) fail(context, "desktop-finance-v1 requires behaviors-v1 and messageformat-v1");
    if (features.contains("desktop-quick-link-v1") && !features.contains("desktop-connection-v1")) fail(context, "desktop-quick-link-v1 requires desktop-connection-v1");
    if (features.contains("desktop-public-server-v1") && !gameplay) fail(context, "desktop-public-server-v1 requires behaviors-v1");
    if (features.contains("desktop-dialler-v1") && !gameplay) fail(context, "desktop-dialler-v1 requires behaviors-v1");
    if (features.contains("desktop-links-filter-v1") && !features.contains("desktop-links-v1")) fail(context, "desktop-links-filter-v1 requires desktop-links-v1");
    if (features.contains("desktop-links-v1") && !gameplay) fail(context, "desktop-links-v1 requires behaviors-v1");
    if (features.contains("desktop-compact-map-v1") && !gameplay) fail(context, "desktop-compact-map-v1 requires behaviors-v1");
    if (features.contains("desktop-map-v1") && !features.contains("desktop-navigation-v1")) fail(context, "desktop-map-v1 requires desktop-navigation-v1");
    if (features.contains("desktop-disconnect-v1") && !features.contains("desktop-navigation-v1")) fail(context, "desktop-disconnect-v1 requires desktop-navigation-v1");
    if (features.contains("desktop-route-edit-v1") && !features.contains("desktop-expanded-map-v1")) fail(context, "desktop-route-edit-v1 requires desktop-expanded-map-v1");
    if (features.contains("desktop-route-snapshot-v1") && !features.contains("desktop-expanded-map-v1")) fail(context, "desktop-route-snapshot-v1 requires desktop-expanded-map-v1");
    if (features.contains("desktop-expanded-map-v1") && !gameplay) fail(context, "desktop-expanded-map-v1 requires behaviors-v1");
    if (features.contains("desktop-notifications-sounds-v1") && !features.contains("desktop-notifications-v1"))
        fail(context, "desktop-notifications-sounds-v1 requires desktop-notifications-v1");
    if (features.contains("desktop-notifications-v1") && !gameplay) fail(context, "desktop-notifications-v1 requires behaviors-v1");
    if (features.contains("desktop-toolbar-v1") && !gameplay) fail(context, "desktop-toolbar-v1 requires behaviors-v1");
    if (features.contains("desktop-header-v1") && !gameplay) fail(context, "desktop-header-v1 requires behaviors-v1");
    if (features.contains("session-clock-v1") && !gameplay) fail(context, "session-clock-v1 requires behaviors-v1");
    if (features.contains("session-start-date-v1") && !gameplay) fail(context, "session-start-date-v1 requires behaviors-v1");
    if (features.contains("login-help-v1") && !gameplay) fail(context, "login-help-v1 requires behaviors-v1");
    if (features.contains("login-exit-v1") && !gameplay) fail(context, "login-exit-v1 requires behaviors-v1");
    if (features.contains("login-navigation-v1") && !gameplay) fail(context, "login-navigation-v1 requires behaviors-v1");
    if (features.contains("login-roster-v1") && !gameplay) fail(context, "login-roster-v1 requires behaviors-v1");
    if (features.contains("login-retirement-v1") && !gameplay) fail(context, "login-retirement-v1 requires behaviors-v1");
    if (features.contains("login-restore-v1") && !features.contains("login-load-feedback-v1")) fail(context, "login-restore-v1 requires login-load-feedback-v1");
    if (features.contains("login-load-feedback-v1") && !gameplay) fail(context, "login-load-feedback-v1 requires behaviors-v1");
    if (features.contains("gateway-connection-sounds-v1") && !features.contains("gateway-connection-v1")) fail(context, "gateway-connection-sounds-v1 requires gateway-connection-v1");
    if (features.contains("gateway-boot-sounds-v1") && !features.contains("gateway-boot-v1")) fail(context, "gateway-boot-sounds-v1 requires gateway-boot-v1");
    if (features.contains("initial-loading-sounds-v1") && !features.contains("initial-loading-v1")) fail(context, "initial-loading-sounds-v1 requires initial-loading-v1");
    if (features.contains("initial-loading-v1") && !gameplay) fail(context, "initial-loading-v1 requires behaviors-v1");
    if (features.contains("initial-loading-scene-v1") && !features.contains("initial-loading-v1")) fail(context, "initial-loading-scene-v1 requires initial-loading-v1");
    if (features.contains("initial-loading-dialler-v1") && !features.contains("initial-loading-scene-v1")) fail(context, "initial-loading-dialler-v1 requires initial-loading-scene-v1");
    if (features.contains("initial-loading-handoff-v1") && !features.contains("initial-loading-v1")) fail(context, "initial-loading-handoff-v1 requires initial-loading-v1");
    if (features.contains("public-server-about-v1") && !gameplay) fail(context, "public-server-about-v1 requires behaviors-v1");
    if (features.contains("public-server-menu-v1") && !gameplay) fail(context, "public-server-menu-v1 requires behaviors-v1");
    if (features.contains("gateway-connection-dialler-v1") && !features.contains("gateway-connection-v1")) fail(context, "gateway-connection-dialler-v1 requires gateway-connection-v1");
    if (features.contains("gateway-connection-v1") && !gameplay) fail(context, "gateway-connection-v1 requires behaviors-v1");
    if (features.contains("gateway-boot-v1") && !gameplay) fail(context, "gateway-boot-v1 requires behaviors-v1");
    if (features.contains("gateway-explanation-v1") && !gameplay) fail(context, "gateway-explanation-v1 requires behaviors-v1");
    if (features.contains("gateway-selection-v1") && !gameplay) fail(context, "gateway-selection-v1 requires behaviors-v1");
    if (features.contains("registration-v1") && !gameplay) fail(context, "registration-v1 requires behaviors-v1");
    if (features.contains("public-server-membership-v1") && !gameplay) fail(context, "public-server-membership-v1 requires behaviors-v1");
    for (const auto field : {"script_api", "lua", "behaviors", "replacements"})
        if (manifest.contains(field) != gameplay) fail(context, "behaviors-v1 requires script_api/lua/behaviors/replacements fields");
    if (translations) {
        if (!manifest.contains("dependencies") || !manifest.contains("translations"))
            fail(context, "translations-v1 requires dependencies and translations fields");
    } else if (manifest.contains("translations") || (manifest.contains("dependencies") && !gameplay)) {
        fail(context, "dependencies/translations fields require translations-v1");
    }
    ContentPack pack;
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
        if ((!translations && !gameplay) || !manifest.at("default_locale").is_null())
            fail(context, "only translation/behavior packs may use empty catalogs and null default_locale");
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
    if (translations || gameplay) {
        if (!manifest.contains("dependencies")) fail(context, "behavior/translation packs require dependencies");
        const auto &dependencies = manifest.at("dependencies");
        if (!dependencies.is_object() || dependencies.size() > 128)
            fail(context, "dependencies must be an object with at most 128 pack IDs");
        for (const auto &[id, release] : dependencies.items()) {
            const auto value = text(release, context + " dependency '" + id + "'", 32);
            if (!identifier(id, true) || id == identity.id || !releaseVersion(value))
                fail(context, "invalid dependency id/version or self dependency '" + id + "'");
            pack._dependencies.emplace(id, value);
        }
    }
    if (translations) {
        const auto &contributions = manifest.at("translations");
        if (!contributions.is_array() || contributions.size() > 256 || (catalogs.empty() && contributions.empty() && !gameplay))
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
    if (gameplay) pack._gameplay = readGameplay(manifest, root, identity, pack._dependencies, features, paths, total);
    pack._inputBytes = total;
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
        return {std::move(rendered), entry->context, selectedLocale, locale != selectedLocale};
    } catch (const std::exception &error) {
        fail(context + " locale '" + selectedLocale + "'", error.what());
    }
}

} // namespace HackerElite
