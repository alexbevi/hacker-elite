// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_pack.h"
#include "content/json_detail.h"
#include "content/plot_scene_version.h"
#include "content/sha256.h"
#include "resources/detail.h"
#include "debug/log.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <set>
#include <stdexcept>
#include <vector>

namespace HackerElite {
const std::string_view scriptRuntimeContract = "org.hackerelite.lua-5.5.1.v506";

namespace {

using Json = nlohmann::json;
constexpr std::size_t maxManifestBytes = 1024 * 1024;
constexpr std::size_t maxCatalogBytes = 8 * 1024 * 1024;
constexpr std::size_t maxPackBytes = 64 * 1024 * 1024;

// Keep the feature names in version order so the index identifies the version.
constexpr auto plotSceneFeatures = std::to_array<std::string_view>({
    "plot-scene-v1",
    "plot-scene-v2",
    "plot-scene-v3",
    "plot-scene-v4",
    "plot-scene-v5",
    "plot-scene-v6",
    "plot-scene-v7",
    "plot-scene-v8",
    "plot-scene-v9",
    "plot-scene-v10",
    "plot-scene-v11",
    "plot-scene-v12",
    "plot-scene-v13",
    "plot-scene-v14",
    "plot-scene-v15",
    "plot-scene-v16",
    "plot-scene-v17",
    "plot-scene-v18",
    "plot-scene-v19",
    "plot-scene-v20",
    "plot-scene-v21",
    "plot-scene-v22",
    "plot-scene-v23",
    "plot-scene-v24",
    "plot-scene-v25",
    "plot-scene-v26",
    "plot-scene-v27",
    "plot-scene-v28",
    "plot-scene-v29",
    "plot-scene-v30",
    "plot-scene-v31",
    "plot-scene-v32",
    "plot-scene-v33",
    "plot-scene-v34",
    "plot-scene-v35",
    "plot-scene-v36",
    "plot-scene-v37",
    "plot-scene-v38",
    "plot-scene-v39",
    "plot-scene-v40",
    "plot-scene-v41",
});

constexpr auto supportedPackFeatures = std::to_array<std::string_view>({
    "mission-contributions-v1",
    // Manifest and catalogs
    "behaviors-v1",
    "catalogs-v1",
    "debug-log-v1",
    "messageformat-v1",
    "optional-exports-v1",
    "translations-v1",

    // Session and world initialization
    "authored-lan-opening-v1",
    "authored-main-server-security-v1",
    "fixed-gateway-opening-v1",
    "fixed-site-opening-v1",
    "fixed-world-opening-v1",
    "gateway-locations-v1",
    "initialized-computers-v3",
    "opening-company-name-pools-v1",
    "opening-delivery-v1",
    "opening-registration-v1",
    "ordered-fixed-locations-v1",
    "record-opening-v1",
    "session-clock-v2",
    "session-initialize-v6",
    "session-start-date-v1",
    "session-world-warm-up-v1",
    "tutorial-progression-v6",
    "world-housekeeping-v1",
    "world-link-policy-v1",
    "world-population-v2",
    "world-population-v3",

    // Actors and companies
    "actor-connections-v1",
    "actor-history-preservation-v1",
    "actor-ratings-v1",
    "actor-world-v1",
    "company-access-terminal-v1",
    "company-admin-replacement-v1",
    "company-administrators-v2",
    "company-factory-v1",
    "company-growth-v1",
    "company-lan-creation-v1",
    "company-mainframe-creation-v1",
    "company-stock-v1",
    "company-world-v1",
    "computer-activity-v1",
    "computer-activity-v2",
    "computer-activity-v3",
    "computer-activity-v4",
    "computer-destruction-news-v1",
    "computer-revelation-v1",
    "incoming-mail-v1",
    "obituary-v1",
    "person-factory-v1",
    "person-legal-v1",
    "player-runtime-v1",
    "rating-change-v1",
    "recent-hacks-v1",
    "world-mail-v8",
    "world-mail-v9",
    "world-mail-v10",
    "world-mail-v11",
    "world-mail-v12",
    "world-mail-v13",
    "world-mail-v14",
    "world-mail-v15",
    "world-mail-v16",
    "world-mail-v17",
    "world-mail-v18",
    "world-mail-v19",

    // Banking, fines and records
    "academic-access-v1",
    "academic-record-v1",
    "bank-loan-interest-v3",
    "security-device-toggle-v1",
    "file-defrag-v1",
    "bank-loan-borrowing-v1",
    "bank-loan-borrowing-v2",
    "bank-loan-repayment-v1",
    "bank-loan-repayment-v2",
    "bank-loan-terms-v1",
    "bank-record-access-v1",
    "bank-robbery-v1",
    "bank-robbery-admission-v1",
    "bank-robbery-outcome-v1",
    "bank-transfer-v1",
    "bank-transfer-access-v1",
    "caught-immediate-v2",
    "caught-legal-v1",
    "caught-response-v3",
    "criminal-edit-v1",
    "agent-rankings-v1",
    "criminal-arrest-v1",
    "criminal-record-v1",
    "criminal-world-v1",
    "financial-opening-v1",
    "financial-record-v1",
    "financial-record-agent-code-v1",
    "financial-record-bank-birth-v1",
    "financial-record-bank-index-v1",
    "financial-world-v1",
    "financial-world-v2",
    "fine-assignment-v1",
    "fine-expiry-v2",
    "fine-failure-v1",
    "fine-mission-v2",
    "fine-payment-v1",
    "membership-fee-v1",
    "player-balance-change-v1",
    "player-financial-v1",
    "public-bank-v1",
    "social-security-access-v1",
    "social-security-record-v1",

    // Ordinary missions and NPC operations
    "account-change-mission-v1",
    "all-deletion-generation-v1",
    "all-deletion-news-v1",
    "all-file-theft-v1",
    "all-theft-generation-v1",
    "file-delete-mission-v2",
    "file-mission-v1",
    "financial-mission-v2",
    "frame-user-mission-v1",
    "mission-board-v6",
    "mission-contact-v2",
    "mission-contact-facts-v1",
    "mission-expiry-v1",
    "mission-generation-v15",
    "mission-generation-v16",
    "mission-generation-v17",
    "mission-generation-v18",
    "mission-generation-v19",
    "mission-generation-v20",
    "mission-generation-v21",
    "mission-generation-v22",
    "mission-generation-v23",
    "mission-generation-v24",
    "mission-generation-v25",
    "npc-connection-v1",
    "npc-connection-v2",
    "npc-mission-assignment-v1",
    "npc-mission-attempt-v1",
    "npc-mission-dispatch-v3",
    "record-change-mission-v1",
    "remove-computer-mission-v1",
    "remove-user-mission-v1",
    "starter-missions-v1",
    "trace-user-mission-v1",

    // Campaign
    "campaign-agent-home-effects-v1",
    "campaign-delivery-bank-v1",
    "campaign-infection-effects-v1",
    "campaign-infection-headlines-v1",
    "campaign-program-versions-v1",
    "campaign-state-v1",
    "campaign-state-text-v1",
    "campaign-version-report-v1",
    "campaign-winning-code-v1",
    "faith-local-v1",
    "plot-agent-name-snapshot-v1",
    "plot-companies-v1",
    "plot-opening-v1",
    "plot-opening-v2",
    "plot-opening-v3",
    "plot-opening-v4",
    "plot-outbreak-v1",
    "plot-outbreak-v2",
    "plot-outbreak-release-v1",
    "plot-person-name-v1",
    "plot-program-v1",
    "plot-program-v2",
    "plot-program-v3",
    "plot-program-v4",
    "plot-recovery-v1",
    "plot-recovery-v2",
    "plot-recovery-v3",
    "plot-recovery-v4",
    "plot-recovery-v5",
    "plot-recovery-v6",
    "plot-reply-v1",
    "plot-reply-v2",
    "plot-reply-v3",
    "plot-reply-v4",
    "plot-reply-v5",
    "plot-reply-v6",
    "plot-reply-v7",
    "plot-reply-v8",
    "plot-reply-v9",
    "plot-reply-v10",
    "plot-reply-v11",
    "plot-reply-v12",
    "plot-reply-v13",
    "plot-reply-v14",
    "plot-reply-v15",
    "plot-reply-v16",
    "plot-reply-v17",
    "plot-reply-v18",
    "plot-reply-v19",
    "plot-reply-v20",
    "plot-reply-v21",
    "plot-reply-v22",
    "plot-scene-admission-v1",
    "plot-scene-agent-name-news-v1",
    "plot-scene-calendar-v1",
    "plot-scene-faith-v1",
    "plot-scene-offline-delivery-v1",
    "plot-scene-repeatable-award-v1",
    "plot-scene-try-agent-file-v1",
    "plot-site-visit-v1",
    "plot-site-visit-v2",
    "plot-tracer-install-v1",
    "plot-transmission-v1",
    "plot-transmission-v2",
    "plot-transmission-v3",
    "protovision-completion-v2",
    "repeatable-program-delivery-v1",
    "repeatable-special-v1",
    "saved-agent-alias-v1",
    "saved-agent-home-v1",
    "saved-agent-home-v2",
    "special-assignment-contact-v1",
    "special-objectives-v1",

    // Services and gateway hardware
    "central-mainframe-v1",
    "file-server-v1",
    "gateway-catalogue-v1",
    "gateway-devices-v1",
    "gateway-exchange-v1",
    "gateway-revelation-v1",
    "gateway-seizure-v2",
    "hardware-market-v1",
    "hardware-market-v2",
    "internal-services-v1",

    // Authentication and LAN access
    "firewall-disable-v1",
    "lan-factory-v1",
    "lan-force-v1",
    "lan-isolation-v1",
    "lan-link-anchors-v1",
    "lan-locks-v1",
    "lan-probe-v1",
    "lan-probe-v2",
    "lan-pursuit-v1",
    "lan-radio-v1",
    "lan-scan-v1",
    "lan-spoof-v1",
    "proxy-disable-v1",
    "security-offline-recovery-v1",
    "security-offline-recovery-v2",
    "security-offline-recovery-v3",
    "security-reset-v3",
    "voice-identification-v1",
    "voice-phone-v1",
    "world-authentication-v10",
    "world-security-v10",
    "world-security-v11",

    // Software and console operations
    "access-logs-v5",
    "access-logs-console-v1",
    "access-logs-file-row-v1",
    "agent-directory-launch-v1",
    "console-operations-v1",
    "decrypter-v1",
    "decypher-v1",
    "file-copier-v1",
    "file-deleter-v1",
    "high-security-v3",
    "log-deleter-v1",
    "log-modifier-v1",
    "log-trace-v2",
    "log-undeleter-v1",
    "password-breaker-v2",
    "security-bypass-v1",
    "software-market-v1",
    "software-market-quotes-v2",
    "software-market-price-v1",
    "task-cpu-policy-v1",
    "voice-transfer-v1",
});

[[noreturn]] void fail(const std::string &context, const std::string &message) {
    throw std::runtime_error(context + ": " + message);
}

void requirePlotSceneGameplay(const std::set<std::string> &features, const std::string &context,
                              std::size_t first, std::size_t last) {
    for (std::size_t version = first; version <= last; ++version) {
        const auto feature = std::string(plotSceneFeatures[version - 1]);
        if (features.contains(feature))
            fail(context, feature + " requires behaviors-v1");
    }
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
    if (manifest.contains("missions")) {
        const auto &missions = manifest.at("missions");
        if (!missions.is_object() || missions.empty() || missions.size() > 256)
            fail(context, "expected 1..256 mission declarations");
        for (const auto &[id, entry] : missions.items()) {
            const auto label = context + " mission '" + id + "'";
            if (!identifier(id, false)) fail(label, "invalid local mission id");
            const auto local = text(entry, label + " behavior", 128);
            if (!result.behaviors.contains(local)) fail(label, "unknown local mission behavior '" + local + "'");
            result.missions.emplace(id, local);
        }
    }
    auto gameplayFeatures = Json::array();
    for (const auto &feature : features)
        if (feature != "catalogs-v1" && feature != "translations-v1" && feature != "messageformat-v1") gameplayFeatures.push_back(feature);
    Json record{{"kind", "hacker-elite.pack-gameplay.v1"}, {"pack_id", identity.id}, {"runtime_contract", scriptRuntimeContract},
        {"script_api", 1}, {"lua", "5.5"}, {"requires", std::move(gameplayFeatures)}, {"behaviors", std::move(normalized)},
        {"scripts", std::move(modules)}, {"replacements", replacements}};
    if (!result.missions.empty()) record["missions"] = result.missions;
    result.canonical = record.dump();
    result.sha256 = ContentDetail::sha256(result.canonical);
    return result;
}

} // namespace

std::size_t plotSceneVersion(const std::set<std::string> &features) {
    for (std::size_t version = plotSceneFeatures.size(); version > 0; --version) {
        if (features.contains(std::string(plotSceneFeatures[version - 1])))
            return version;
    }
    return 0;
}

bool validContentPackId(std::string_view id) { return identifier(id, true); }
bool validCatalogLocale(std::string_view locale) { return localeId(locale); }

bool validMissionDefinitionId(std::string_view id) {
    const auto colon = id.find(':');
    return colon != id.npos && validContentPackId(id.substr(0, colon)) && identifier(id.substr(colon + 1), false);
}

ContentPack ContentPack::load(const std::filesystem::path &directory, const IcuData *icuData) {
    const auto root = std::filesystem::canonical(directory);
    std::size_t total = 0;
    const auto manifest = readJson(root, "manifest.json", maxManifestBytes, total);
    const auto context = Detail::pathString(root) + "/manifest.json";
    fields(manifest, {"format_version", "requires", "id", "version", "title", "default_locale", "catalogs", "provenance"}, context, {"dependencies", "translations", "script_api", "lua", "behaviors", "replacements", "missions"});
    version(manifest.at("format_version"), context);
    const auto &requirements = manifest.at("requires");
    if (!requirements.is_array() || requirements.empty())
        fail(context, "requires must declare supported pack features");
    std::set<std::string> features;
    for (const auto &value : requirements) {
        const auto feature = text(value, context + " required feature", 32);
        const bool supported = std::ranges::find(supportedPackFeatures, feature) != supportedPackFeatures.end() ||
                               std::ranges::find(plotSceneFeatures, feature) != plotSceneFeatures.end();
        if (!supported || !features.insert(feature).second)
            fail(context, "unsupported or duplicate required feature '" + feature + "'");
    }
    if (!features.contains("catalogs-v1"))
        fail(context, "requires must include catalogs-v1");
    const bool translations = features.contains("translations-v1");
    const bool gameplay = features.contains("behaviors-v1");
    const bool missionContributions = features.contains("mission-contributions-v1");
    if (manifest.contains("missions") != missionContributions || (missionContributions && !gameplay))
        fail(context, "missions and mission-contributions-v1 require each other and behaviors-v1");
    if (features.contains("optional-exports-v1") && !gameplay) fail(context, "optional-exports-v1 requires behaviors-v1");
    if (features.contains("mission-contact-v2") && !gameplay) fail(context, "mission-contact-v2 requires behaviors-v1");
    if (features.contains("mission-contact-facts-v1") && !gameplay) fail(context, "mission-contact-facts-v1 requires behaviors-v1");
    if (features.contains("mission-expiry-v1") && !gameplay) fail(context, "mission-expiry-v1 requires behaviors-v1");
    if (features.contains("campaign-state-text-v1") && !(gameplay && features.contains("campaign-state-v1")))
        fail(context, "campaign-state-text-v1 requires behaviors-v1 and campaign-state-v1");
    if (features.contains("world-housekeeping-v1") && !features.contains("mission-expiry-v1"))
        fail(context, "world-housekeeping-v1 requires mission-expiry-v1");
    if (features.contains("rating-change-v1") && !gameplay) fail(context, "rating-change-v1 requires behaviors-v1");
    if (features.contains("caught-immediate-v2") && !gameplay) fail(context, "caught-immediate-v2 requires behaviors-v1");
    if (features.contains("incoming-mail-v1") && !gameplay) fail(context, "incoming-mail-v1 requires behaviors-v1");
    if (features.contains("actor-history-preservation-v1") && !gameplay) fail(context, "actor-history-preservation-v1 requires behaviors-v1");
    if (features.contains("actor-connections-v1") && !gameplay) fail(context, "actor-connections-v1 requires behaviors-v1");
    if (features.contains("person-legal-v1") && !gameplay) fail(context, "person-legal-v1 requires behaviors-v1");
    if (features.contains("actor-ratings-v1") && !gameplay) fail(context, "actor-ratings-v1 requires behaviors-v1");
    if (features.contains("actor-world-v1") && !gameplay) fail(context, "actor-world-v1 requires behaviors-v1");
    if (features.contains("player-financial-v1") && !gameplay) fail(context, "player-financial-v1 requires behaviors-v1");
    if (features.contains("player-runtime-v1") && !gameplay) fail(context, "player-runtime-v1 requires behaviors-v1");
    if (features.contains("obituary-v1") && !gameplay) fail(context, "obituary-v1 requires behaviors-v1");
    if (features.contains("world-mail-v12") && !gameplay) fail(context, "world-mail-v12 requires behaviors-v1");
    if (features.contains("world-mail-v11") && !gameplay) fail(context, "world-mail-v11 requires behaviors-v1");
    if (features.contains("bank-robbery-v1") && !gameplay) fail(context, "bank-robbery-v1 requires behaviors-v1");
    if (features.contains("bank-robbery-admission-v1") && !gameplay) fail(context, "bank-robbery-admission-v1 requires behaviors-v1");
    if (features.contains("bank-robbery-outcome-v1") && !gameplay) fail(context, "bank-robbery-outcome-v1 requires behaviors-v1");
    if (features.contains("fine-expiry-v2") && !gameplay) fail(context, "fine-expiry-v2 requires behaviors-v1");
    if (features.contains("fine-failure-v1") && !gameplay) fail(context, "fine-failure-v1 requires behaviors-v1");
    if (features.contains("fine-payment-v1") && !gameplay) fail(context, "fine-payment-v1 requires behaviors-v1");
    if (features.contains("player-balance-change-v1") && !gameplay) fail(context, "player-balance-change-v1 requires behaviors-v1");
    if (features.contains("fine-assignment-v1") && !gameplay) fail(context, "fine-assignment-v1 requires behaviors-v1");
    if (features.contains("fine-mission-v2") && !gameplay) fail(context, "fine-mission-v2 requires behaviors-v1");
    if (features.contains("caught-response-v3") && !gameplay) fail(context, "caught-response-v3 requires behaviors-v1");
    if (features.contains("caught-legal-v1") && !gameplay) fail(context, "caught-legal-v1 requires behaviors-v1");
    if (features.contains("gateway-seizure-v2") && !gameplay) fail(context, "gateway-seizure-v2 requires behaviors-v1");
    if (features.contains("mission-generation-v15") && !gameplay) fail(context, "mission-generation-v15 requires behaviors-v1");
    if (features.contains("mission-generation-v16") && !gameplay) fail(context, "mission-generation-v16 requires behaviors-v1");
    if (features.contains("mission-generation-v17") && !gameplay) fail(context, "mission-generation-v17 requires behaviors-v1");
    if (features.contains("mission-generation-v18") && !gameplay) fail(context, "mission-generation-v18 requires behaviors-v1");
    if (features.contains("mission-generation-v20") && !gameplay) fail(context, "mission-generation-v20 requires behaviors-v1");
    for (const auto feature : {"mission-generation-v21", "mission-generation-v22", "mission-generation-v23", "mission-generation-v24"})
        if (features.contains(feature) && !gameplay) fail(context, std::string(feature) + " requires behaviors-v1");
    if (features.contains("mission-generation-v19") && !gameplay) fail(context, "mission-generation-v19 requires behaviors-v1");
    if (features.contains("all-theft-generation-v1") && !gameplay) fail(context, "all-theft-generation-v1 requires behaviors-v1");
    if (features.contains("all-deletion-generation-v1") && !gameplay) fail(context, "all-deletion-generation-v1 requires behaviors-v1");
    if (features.contains("computer-destruction-news-v1") && !gameplay) fail(context, "computer-destruction-news-v1 requires behaviors-v1");
    if (features.contains("security-offline-recovery-v1") && !gameplay) fail(context, "security-offline-recovery-v1 requires behaviors-v1");
    if (features.contains("security-offline-recovery-v2") && !gameplay) fail(context, "security-offline-recovery-v2 requires behaviors-v1");
    if (features.contains("security-offline-recovery-v3") && !gameplay) fail(context, "security-offline-recovery-v3 requires behaviors-v1");
    if (features.contains("all-deletion-news-v1") && !gameplay) fail(context, "all-deletion-news-v1 requires behaviors-v1");
    if (features.contains("file-server-v1") && !gameplay) fail(context, "file-server-v1 requires behaviors-v1");
    if (features.contains("lan-factory-v1") && !gameplay) fail(context, "lan-factory-v1 requires behaviors-v1");
    if (features.contains("lan-link-anchors-v1") && !features.contains("lan-factory-v1"))
        fail(context, "lan-link-anchors-v1 requires lan-factory-v1");
    if (features.contains("authored-lan-opening-v1") && !gameplay) fail(context, "authored-lan-opening-v1 requires behaviors-v1");
    if (features.contains("authored-main-server-security-v1") && !features.contains("authored-lan-opening-v1"))
        fail(context, "authored-main-server-security-v1 requires authored-lan-opening-v1");
    if (features.contains("plot-companies-v1") && !gameplay) fail(context, "plot-companies-v1 requires behaviors-v1");
    const auto sceneVersion = plotSceneVersion(features);
    const bool sceneVersion41 = features.contains("plot-scene-v41");
    if (features.contains("campaign-agent-home-effects-v1") && (!gameplay || sceneVersion < 32))
        fail(context, "campaign-agent-home-effects-v1 requires behaviors-v1 and plot-scene-v32 or later");
    if (features.contains("repeatable-special-v1") &&
        (!gameplay || (!features.contains("plot-reply-v22") && !sceneVersion41)))
        fail(context, "repeatable-special-v1 requires behaviors-v1 and plot-reply-v22 or plot-scene-v41");
    if (features.contains("repeatable-program-delivery-v1") && (!gameplay || sceneVersion < 35))
        fail(context, "repeatable-program-delivery-v1 requires behaviors-v1 and plot-scene-v35 or later");
    if (features.contains("plot-opening-v1") && !gameplay) fail(context, "plot-opening-v1 requires behaviors-v1");
    if (features.contains("campaign-version-report-v1") && (!gameplay || sceneVersion < 34))
        fail(context, "campaign-version-report-v1 requires behaviors-v1 and plot-scene-v34 or later");
    if ((features.contains("special-objectives-v1") || features.contains("protovision-completion-v2")) && !gameplay)
        fail(context, "Campaign objective features require behaviors-v1");
    if (features.contains("campaign-winning-code-v1") && !gameplay)
        fail(context, "campaign-winning-code-v1 requires behaviors-v1");
    if (features.contains("campaign-program-versions-v1") && !gameplay)
        fail(context, "campaign-program-versions-v1 requires behaviors-v1");
    if (features.contains("plot-opening-v4") && !features.contains("campaign-program-versions-v1"))
        fail(context, "plot-opening-v4 requires campaign-program-versions-v1");
    if ((features.contains("plot-opening-v2") || features.contains("plot-opening-v3") || features.contains("plot-opening-v4")) &&
        !(gameplay && features.contains("campaign-state-v1")))
        fail(context, "Pack-owned plot opening requires behaviors-v1 and campaign-state-v1");
    if (!gameplay) {
        requirePlotSceneGameplay(features, context, 1, 20);
        requirePlotSceneGameplay(features, context, 39, 41);
    }
    if (features.contains("plot-scene-faith-v1") && !sceneVersion41)
        fail(context, "plot-scene-faith-v1 requires plot-scene-v41");
    if (features.contains("plot-scene-try-agent-file-v1") && !sceneVersion41)
        fail(context, "plot-scene-try-agent-file-v1 requires plot-scene-v41");
    if (features.contains("plot-scene-repeatable-award-v1") && !sceneVersion41)
        fail(context, "plot-scene-repeatable-award-v1 requires plot-scene-v41");
    if (features.contains("plot-scene-calendar-v1") && !sceneVersion41)
        fail(context, "plot-scene-calendar-v1 requires plot-scene-v41");
    if (features.contains("plot-scene-agent-name-news-v1") && !sceneVersion41)
        fail(context, "plot-scene-agent-name-news-v1 requires plot-scene-v41");
    if (features.contains("plot-agent-name-snapshot-v1") && !features.contains("plot-scene-agent-name-news-v1"))
        fail(context, "plot-agent-name-snapshot-v1 requires plot-scene-agent-name-news-v1");
    if (features.contains("saved-agent-alias-v1") && !features.contains("plot-agent-name-snapshot-v1"))
        fail(context, "saved-agent-alias-v1 requires plot-agent-name-snapshot-v1");
    if (features.contains("plot-person-name-v1") &&
        !sceneVersion41 && !features.contains("plot-reply-v22"))
        fail(context, "plot-person-name-v1 requires plot-scene-v41 or plot-reply-v22");
    if (features.contains("saved-agent-home-v1") &&
        !(features.contains("plot-agent-name-snapshot-v1") && features.contains("campaign-agent-home-effects-v1")))
        fail(context, "saved-agent-home-v1 requires saved Agent names and Agent home closure effects");
    if (features.contains("saved-agent-home-v2") && !features.contains("saved-agent-home-v1"))
        fail(context, "saved-agent-home-v2 requires saved-agent-home-v1");
    if (features.contains("special-assignment-contact-v1") &&
        !sceneVersion41 && !features.contains("plot-recovery-v6"))
        fail(context, "special-assignment-contact-v1 requires plot-scene-v41 or plot-recovery-v6");
    if (features.contains("plot-scene-offline-delivery-v1") && !sceneVersion41)
        fail(context, "plot-scene-offline-delivery-v1 requires plot-scene-v41");
    if (features.contains("campaign-infection-headlines-v1") &&
        !features.contains("plot-program-v4") && !sceneVersion41)
        fail(context, "campaign-infection-headlines-v1 requires plot-program-v4 or plot-scene-v41");
    if (!gameplay)
        requirePlotSceneGameplay(features, context, 21, 23);
    if (features.contains("plot-reply-v1") && !gameplay) fail(context, "plot-reply-v1 requires behaviors-v1");
    if (features.contains("plot-reply-v2") && !gameplay) fail(context, "plot-reply-v2 requires behaviors-v1");
    if (features.contains("plot-reply-v3") && !gameplay) fail(context, "plot-reply-v3 requires behaviors-v1");
    if (features.contains("plot-reply-v4") && !gameplay) fail(context, "plot-reply-v4 requires behaviors-v1");
    if (features.contains("plot-reply-v5") && !gameplay) fail(context, "plot-reply-v5 requires behaviors-v1");
    if (features.contains("plot-reply-v6") && !gameplay) fail(context, "plot-reply-v6 requires behaviors-v1");
    if (features.contains("plot-reply-v7") && !gameplay) fail(context, "plot-reply-v7 requires behaviors-v1");
    if (features.contains("plot-reply-v8") && !gameplay) fail(context, "plot-reply-v8 requires behaviors-v1");
    if (features.contains("plot-reply-v9") && !gameplay) fail(context, "plot-reply-v9 requires behaviors-v1");
    if (features.contains("plot-reply-v19") && !gameplay) fail(context, "plot-reply-v19 requires behaviors-v1");
    if (features.contains("plot-reply-v20") && !gameplay) fail(context, "plot-reply-v20 requires behaviors-v1");
    if (features.contains("plot-reply-v21") && !gameplay) fail(context, "plot-reply-v21 requires behaviors-v1");
    if (features.contains("plot-reply-v22") && !gameplay) fail(context, "plot-reply-v22 requires behaviors-v1");
    if (features.contains("plot-reply-v10") && !gameplay) fail(context, "plot-reply-v10 requires behaviors-v1");
    if (features.contains("plot-reply-v11") && !gameplay) fail(context, "plot-reply-v11 requires behaviors-v1");
    if (features.contains("plot-reply-v12") && !gameplay) fail(context, "plot-reply-v12 requires behaviors-v1");
    if (features.contains("plot-recovery-v1") && !gameplay) fail(context, "plot-recovery-v1 requires behaviors-v1");
    if (features.contains("plot-recovery-v2") && !gameplay) fail(context, "plot-recovery-v2 requires behaviors-v1");
    if (features.contains("plot-recovery-v3") && !gameplay) fail(context, "plot-recovery-v3 requires behaviors-v1");
    if (features.contains("plot-recovery-v4") && !gameplay) fail(context, "plot-recovery-v4 requires behaviors-v1");
    if (features.contains("plot-recovery-v5") && !gameplay) fail(context, "plot-recovery-v5 requires behaviors-v1");
    if (features.contains("plot-recovery-v6") && !gameplay) fail(context, "plot-recovery-v6 requires behaviors-v1");
    if (features.contains("plot-outbreak-release-v1") && !features.contains("plot-outbreak-v2"))
        fail(context, "plot-outbreak-release-v1 requires plot-outbreak-v2");
    if (features.contains("plot-outbreak-v2") && !(gameplay && features.contains("campaign-state-v1")))
        fail(context, "plot-outbreak-v2 requires behaviors-v1 and campaign-state-v1");
    if (features.contains("plot-transmission-v1") && !gameplay) fail(context, "plot-transmission-v1 requires behaviors-v1");
    if (features.contains("plot-outbreak-v1") && !gameplay) fail(context, "plot-outbreak-v1 requires behaviors-v1");
    if (features.contains("plot-program-v1") && !gameplay) fail(context, "plot-program-v1 requires behaviors-v1");
    if (features.contains("plot-program-v2") && !gameplay) fail(context, "plot-program-v2 requires behaviors-v1");
    if (features.contains("plot-program-v3") && !gameplay) fail(context, "plot-program-v3 requires behaviors-v1");
    if (features.contains("plot-program-v4") && !gameplay) fail(context, "plot-program-v4 requires behaviors-v1");
    if (features.contains("plot-tracer-install-v1") && !features.contains("plot-program-v4"))
        fail(context, "plot-tracer-install-v1 requires plot-program-v4");
    if (features.contains("plot-transmission-v2") && !gameplay) fail(context, "plot-transmission-v2 requires behaviors-v1");
    if (features.contains("plot-transmission-v3") && !gameplay) fail(context, "plot-transmission-v3 requires behaviors-v1");
    if (features.contains("central-mainframe-v1") && !gameplay) fail(context, "central-mainframe-v1 requires behaviors-v1");
    if (features.contains("internal-services-v1") && !gameplay) fail(context, "internal-services-v1 requires behaviors-v1");
    if (features.contains("public-bank-v1") && !gameplay) fail(context, "public-bank-v1 requires behaviors-v1");
    if (features.contains("computer-revelation-v1") && !gameplay) fail(context, "computer-revelation-v1 requires behaviors-v1");
    if (features.contains("company-world-v1") && !gameplay) fail(context, "company-world-v1 requires behaviors-v1");
    for (const auto feature : {"company-mainframe-creation-v1", "company-lan-creation-v1", "company-access-terminal-v1"})
        if (features.contains(feature) && !features.contains("company-world-v1") &&
            !features.contains("financial-world-v1") && !features.contains("financial-world-v2"))
            fail(context, std::string(feature) + " requires company-world-v1 or a financial-world feature");
    if (features.contains("debug-log-v1") && !gameplay) fail(context, "debug-log-v1 requires behaviors-v1");
    if (features.contains("opening-registration-v1") && !gameplay)
        fail(context, "opening-registration-v1 requires behaviors-v1");
    if (features.contains("opening-delivery-v1") && !features.contains("session-initialize-v6"))
        fail(context, "opening-delivery-v1 requires session-initialize-v6");
    for (const auto feature : {"gateway-locations-v1", "session-initialize-v6"})
        if (features.contains(feature) && !gameplay) fail(context, std::string(feature) + " requires behaviors-v1");
    if (features.contains("bank-loan-interest-v3") && !gameplay) fail(context, "bank-loan-interest-v3 requires behaviors-v1");
    if (features.contains("world-mail-v14") && !gameplay) fail(context, "world-mail-v14 requires behaviors-v1");
    if (features.contains("remove-computer-mission-v1") && !gameplay) fail(context, "remove-computer-mission-v1 requires behaviors-v1");
    if ((features.contains("world-mail-v16") || features.contains("world-mail-v17") || features.contains("world-mail-v18") ||
         features.contains("world-mail-v19") ||
         features.contains("remove-user-mission-v1") || features.contains("frame-user-mission-v1")) && !gameplay) fail(context, "Mission mail features require behaviors-v1");
    if (features.contains("world-mail-v15") && !gameplay) fail(context, "world-mail-v15 requires behaviors-v1");
    if (features.contains("trace-user-mission-v1") && !gameplay) fail(context, "trace-user-mission-v1 requires behaviors-v1");
    if (features.contains("account-change-mission-v1") && !gameplay) fail(context, "account-change-mission-v1 requires behaviors-v1");
    if (features.contains("npc-connection-v1") && !gameplay) fail(context, "npc-connection-v1 requires behaviors-v1");
    if (features.contains("npc-connection-v2") && !gameplay) fail(context, "npc-connection-v2 requires behaviors-v1");
    if (features.contains("npc-mission-attempt-v1") && !gameplay) fail(context, "npc-mission-attempt-v1 requires behaviors-v1");
    if (features.contains("npc-mission-assignment-v1") && !gameplay) fail(context, "npc-mission-assignment-v1 requires behaviors-v1");
    if (features.contains("npc-mission-dispatch-v3") && !gameplay) fail(context, "npc-mission-dispatch-v3 requires behaviors-v1");
    if (features.contains("log-trace-v2") && !gameplay) fail(context, "log-trace-v2 requires behaviors-v1");
    if (features.contains("bank-transfer-v1") && !gameplay) fail(context, "bank-transfer-v1 requires behaviors-v1");
    if (features.contains("bank-transfer-access-v1") && !gameplay) fail(context, "bank-transfer-access-v1 requires behaviors-v1");
    if (features.contains("file-defrag-v1") && !gameplay) fail(context, "file-defrag-v1 requires behaviors-v1");
    if (features.contains("security-device-toggle-v1") && !gameplay) fail(context, "security-device-toggle-v1 requires behaviors-v1");
    if ((features.contains("bank-loan-borrowing-v1") || features.contains("bank-loan-borrowing-v2")) && !gameplay)
        fail(context, "bank loan borrowing requires behaviors-v1");
    if ((features.contains("bank-loan-repayment-v1") || features.contains("bank-loan-repayment-v2")) && !gameplay)
        fail(context, "bank loan repayment requires behaviors-v1");
    if (features.contains("bank-loan-terms-v1") && !gameplay) fail(context, "bank-loan-terms-v1 requires behaviors-v1");
    if (features.contains("world-authentication-v10") && !gameplay) fail(context, "world-authentication-v10 requires behaviors-v1");
    if (features.contains("world-security-v10") && !gameplay) fail(context, "world-security-v10 requires behaviors-v1");
    if (features.contains("world-security-v11") && !gameplay) fail(context, "world-security-v11 requires behaviors-v1");
    if (features.contains("record-change-mission-v1") && !gameplay) fail(context, "record-change-mission-v1 requires behaviors-v1");
    if (features.contains("academic-access-v1") && !gameplay) fail(context, "academic-access-v1 requires behaviors-v1");
    if (features.contains("bank-record-access-v1") && !gameplay) fail(context, "bank-record-access-v1 requires behaviors-v1");
    if (features.contains("social-security-access-v1") && !gameplay) fail(context, "social-security-access-v1 requires behaviors-v1");
    if (features.contains("world-population-v2") && !gameplay) fail(context, "world-population-v2 requires behaviors-v1");
    if (features.contains("world-population-v3") && !gameplay) fail(context, "world-population-v3 requires behaviors-v1");
    if (features.contains("academic-record-v1") && !gameplay) fail(context, "academic-record-v1 requires behaviors-v1");
    if (features.contains("social-security-record-v1") && !gameplay) fail(context, "social-security-record-v1 requires behaviors-v1");
    if (features.contains("criminal-record-v1") && !gameplay) fail(context, "criminal-record-v1 requires behaviors-v1");
    if (features.contains("high-security-v3") && !gameplay) fail(context, "high-security-v3 requires behaviors-v1");
    if (features.contains("criminal-world-v1") && !gameplay) fail(context, "criminal-world-v1 requires behaviors-v1");
    if (features.contains("console-operations-v1") && !gameplay) fail(context, "console-operations-v1 requires behaviors-v1");
    if (features.contains("access-logs-console-v1") && !gameplay) fail(context, "access-logs-console-v1 requires behaviors-v1");
    if (features.contains("access-logs-file-row-v1") && !features.contains("access-logs-v5"))
        fail(context, "access-logs-file-row-v1 requires access-logs-v5");
    if (features.contains("access-logs-v5") && !gameplay) fail(context, "access-logs-v5 requires behaviors-v1");
    if (features.contains("log-undeleter-v1") && !gameplay) fail(context, "log-undeleter-v1 requires behaviors-v1");
    if (features.contains("log-modifier-v1") && !gameplay) fail(context, "log-modifier-v1 requires behaviors-v1");
    if (features.contains("log-deleter-v1") && !gameplay) fail(context, "log-deleter-v1 requires behaviors-v1");
    if (features.contains("financial-world-v1") && !gameplay) fail(context, "financial-world-v1 requires behaviors-v1");
    if (features.contains("financial-world-v2") && !gameplay) fail(context, "financial-world-v2 requires behaviors-v1");
    if (features.contains("financial-opening-v1") && !gameplay) fail(context, "financial-opening-v1 requires behaviors-v1");
    if (features.contains("opening-company-name-pools-v1") && !gameplay)
        fail(context, "opening-company-name-pools-v1 requires behaviors-v1");
    if (features.contains("record-opening-v1") && !gameplay) fail(context, "record-opening-v1 requires behaviors-v1");
    if (features.contains("fixed-world-opening-v1") && !gameplay) fail(context, "fixed-world-opening-v1 requires behaviors-v1");
    if (features.contains("ordered-fixed-locations-v1") &&
        (!features.contains("fixed-site-opening-v1") || !features.contains("opening-registration-v1")))
        fail(context, "ordered-fixed-locations-v1 requires fixed-site-opening-v1 and opening-registration-v1");
    if (features.contains("fixed-site-opening-v1") && !features.contains("fixed-gateway-opening-v1"))
        fail(context, "fixed-site-opening-v1 requires fixed-gateway-opening-v1");
    if (features.contains("fixed-gateway-opening-v1") &&
        (!features.contains("fixed-world-opening-v1") || !features.contains("initialized-computers-v3")))
        fail(context, "fixed-gateway-opening-v1 requires fixed-world-opening-v1 and initialized-computers-v3");
    if (features.contains("company-factory-v1") && !features.contains("company-world-v1"))
        fail(context, "company-factory-v1 requires company-world-v1");
    if (features.contains("financial-record-v1") && !gameplay) fail(context, "financial-record-v1 requires behaviors-v1");
    if (features.contains("financial-record-bank-index-v1") && !features.contains("financial-record-v1"))
        fail(context, "financial-record-bank-index-v1 requires financial-record-v1");
    if (features.contains("financial-record-bank-birth-v1") && !features.contains("financial-record-bank-index-v1"))
        fail(context, "financial-record-bank-birth-v1 requires financial-record-bank-index-v1");
    if (features.contains("financial-record-agent-code-v1") && !features.contains("financial-record-v1"))
        fail(context, "financial-record-agent-code-v1 requires financial-record-v1");
    if (features.contains("person-factory-v1") && !gameplay) fail(context, "person-factory-v1 requires behaviors-v1");
    if (features.contains("company-administrators-v2") && !gameplay) fail(context, "company-administrators-v2 requires behaviors-v1");
    if (features.contains("company-admin-replacement-v1") && !gameplay) fail(context, "company-admin-replacement-v1 requires behaviors-v1");
    if (features.contains("voice-phone-v1") && !gameplay) fail(context, "voice-phone-v1 requires behaviors-v1");
    if (features.contains("voice-identification-v1") && !gameplay) fail(context, "voice-identification-v1 requires behaviors-v1");
    if (features.contains("initialized-computers-v3") && !gameplay) fail(context, "initialized-computers-v3 requires behaviors-v1");
    if (features.contains("security-reset-v3") && !gameplay) fail(context, "security-reset-v3 requires behaviors-v1");
    if (features.contains("recent-hacks-v1") && !gameplay) fail(context, "recent-hacks-v1 requires behaviors-v1");
    if (features.contains("computer-activity-v1") && !gameplay) fail(context, "computer-activity-v1 requires behaviors-v1");
    if (features.contains("computer-activity-v2") && !gameplay) fail(context, "computer-activity-v2 requires behaviors-v1");
    if (features.contains("computer-activity-v3") && !gameplay) fail(context, "computer-activity-v3 requires behaviors-v1");
    if (features.contains("computer-activity-v4") && !gameplay) fail(context, "computer-activity-v4 requires behaviors-v1");
    if (features.contains("membership-fee-v1") && !gameplay) fail(context, "membership-fee-v1 requires behaviors-v1");
    if (features.contains("company-stock-v1") && !gameplay) fail(context, "company-stock-v1 requires behaviors-v1");
    if (features.contains("company-growth-v1") && !gameplay) fail(context, "company-growth-v1 requires behaviors-v1");
    if (features.contains("proxy-disable-v1") && !gameplay) fail(context, "proxy-disable-v1 requires behaviors-v1");
    if (features.contains("lan-locks-v1") && !gameplay) fail(context, "lan-locks-v1 requires behaviors-v1");
    if (features.contains("lan-isolation-v1") && !gameplay) fail(context, "lan-isolation-v1 requires behaviors-v1");
    if (features.contains("lan-radio-v1") && !gameplay) fail(context, "lan-radio-v1 requires behaviors-v1");
    if (features.contains("lan-pursuit-v1") && !gameplay) fail(context, "lan-pursuit-v1 requires behaviors-v1");
    if (features.contains("lan-probe-v1") && !gameplay) fail(context, "lan-probe-v1 requires behaviors-v1");
    if (features.contains("lan-probe-v2") && !gameplay) fail(context, "lan-probe-v2 requires behaviors-v1");
    if (features.contains("lan-spoof-v1") && !gameplay) fail(context, "lan-spoof-v1 requires behaviors-v1");
    if (features.contains("lan-force-v1") && !gameplay) fail(context, "lan-force-v1 requires behaviors-v1");
    if (features.contains("lan-scan-v1") && !gameplay) fail(context, "lan-scan-v1 requires behaviors-v1");
    if (features.contains("firewall-disable-v1") && !gameplay) fail(context, "firewall-disable-v1 requires behaviors-v1");
    if (features.contains("agent-rankings-v1") && !gameplay) fail(context, "agent-rankings-v1 requires behaviors-v1");
    if (features.contains("criminal-arrest-v1") && !gameplay) fail(context, "criminal-arrest-v1 requires behaviors-v1");
    if (features.contains("criminal-edit-v1") && !gameplay) fail(context, "criminal-edit-v1 requires behaviors-v1");
    if (features.contains("decypher-v1") && !gameplay) fail(context, "decypher-v1 requires behaviors-v1");
    if (features.contains("decrypter-v1") && !gameplay) fail(context, "decrypter-v1 requires behaviors-v1");
    if (features.contains("file-delete-mission-v2") && !gameplay) fail(context, "file-delete-mission-v2 requires behaviors-v1");
    if (features.contains("financial-mission-v2") && !gameplay) fail(context, "financial-mission-v2 requires behaviors-v1");
    if (features.contains("world-mail-v10") && !gameplay) fail(context, "world-mail-v10 requires behaviors-v1");
    if (features.contains("world-mail-v9") && !gameplay) fail(context, "world-mail-v9 requires behaviors-v1");
    if (features.contains("world-mail-v8") && !gameplay) fail(context, "world-mail-v8 requires behaviors-v1");
    if (features.contains("all-file-theft-v1") && !gameplay) fail(context, "all-file-theft-v1 requires behaviors-v1");
    if (features.contains("file-mission-v1") && !gameplay) fail(context, "file-mission-v1 requires behaviors-v1");
    if (features.contains("mission-board-v6") && !gameplay) fail(context, "mission-board-v6 requires behaviors-v1");
    if ((features.contains("hardware-market-v1") || features.contains("hardware-market-v2")) && !gameplay)
        fail(context, "hardware-market-v1/v2 require behaviors-v1");
    if (features.contains("security-bypass-v1") && !gameplay) fail(context, "security-bypass-v1 requires behaviors-v1");
    if (features.contains("gateway-devices-v1") && !gameplay)
        fail(context, "gateway-devices-v1 requires behaviors-v1");
    if (features.contains("gateway-revelation-v1") && !features.contains("gateway-devices-v1"))
        fail(context, "gateway-revelation-v1 requires gateway-devices-v1");
    if (features.contains("faith-local-v1") && !gameplay)
        fail(context, "faith-local-v1 requires behaviors-v1");
    if (features.contains("gateway-exchange-v1") && !gameplay) fail(context, "gateway-exchange-v1 requires behaviors-v1");
    if (features.contains("gateway-catalogue-v1") && !gameplay) fail(context, "gateway-catalogue-v1 requires behaviors-v1");
    if (features.contains("file-deleter-v1") && !gameplay) fail(context, "file-deleter-v1 requires behaviors-v1");
    if (features.contains("voice-transfer-v1") && !gameplay) fail(context, "voice-transfer-v1 requires behaviors-v1");
    if (features.contains("file-copier-v1") && !gameplay) fail(context, "file-copier-v1 requires behaviors-v1");
    if (features.contains("password-breaker-v2") && !gameplay) fail(context, "password-breaker-v2 requires behaviors-v1");
    if (features.contains("software-market-price-v1") && !gameplay)
        fail(context, "software-market-price-v1 requires behaviors-v1");
    if (features.contains("software-market-quotes-v2") && !features.contains("software-market-v1")) fail(context, "software-market-quotes-v2 requires software-market-v1");
    if (features.contains("software-market-v1") && !gameplay) fail(context, "software-market-v1 requires behaviors-v1");
    if (features.contains("world-link-policy-v1") && !gameplay) fail(context, "world-link-policy-v1 requires behaviors-v1");
    if (features.contains("tutorial-progression-v6") && !gameplay) fail(context, "tutorial-progression-v6 requires behaviors-v1");
    if (features.contains("task-cpu-policy-v1") && !gameplay) fail(context, "task-cpu-policy-v1 requires behaviors-v1");
    if (features.contains("session-clock-v2") && !gameplay) fail(context, "session-clock-v2 requires behaviors-v1");
    if (features.contains("session-start-date-v1") && !gameplay) fail(context, "session-start-date-v1 requires behaviors-v1");
    if (features.contains("session-world-warm-up-v1") && !features.contains("session-start-date-v1"))
        fail(context, "session-world-warm-up-v1 requires session-start-date-v1");
    if (features.contains("starter-missions-v1") && !gameplay) fail(context, "starter-missions-v1 requires behaviors-v1");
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
    if (!validContentPackId(identity.id))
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
            if (!message.is_string())
                fields(message, {"text"}, entry, {"format", "arguments"});
            const auto kind = message.is_object() && message.contains("format")
                ? text(message.at("format"), entry + " format", 32) : "plain";
            Entry value;
            const auto pattern = text(message.is_string() ? message : message.at("text"), entry + " text", 65536, true);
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
