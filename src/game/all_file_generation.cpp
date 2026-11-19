// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/all_file_generation.h"
#include "game/session_random.h"
#include "game/access_codes.h"
#include "scripts/extended_math.h"
#include <algorithm>
#include <array>
#include <exception>
#include <map>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid ALL file generation contract or scope");
}
const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }
std::int32_t integer(const ScriptValue &value, std::int32_t low = INT32_MIN, std::int32_t high = INT32_MAX) {
    const auto n = std::get<std::int64_t>(value); require(n >= low && n <= high); return static_cast<std::int32_t>(n);
}
void resize(FileBank &bank, const ScriptValue &size) {
    auto memory = bank.memory();
    memory.resize(integer(size, static_cast<std::int32_t>(memory.size()), FileBank::maxCapacity), -1);
    bank = FileBank::restore(bank.entries(), std::move(memory), bank.formatted(), bank.nextId());
}
void pack(FileBank &bank) {
    std::vector<std::optional<FileInstance>> files;
    std::vector<std::int32_t> memory(bank.memory().size(), -1);
    std::size_t start = 0;
    for (const auto &file : bank.entries()) if (file) {
        require(start + file->data.size <= memory.size());
        std::fill_n(memory.begin() + start, file->data.size, static_cast<std::int32_t>(files.size()));
        start += file->data.size; files.push_back(file);
    }
    bank = FileBank::restore(std::move(files), std::move(memory), bank.formatted(), bank.nextId());
}
}
SessionState prepareAllFileGeneration(const ContentSet &content, const SessionState &state,
    const AllFileGenerationInput &input, const CompanyWorldSource &source, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "ALL file generation cancelled");
    };
    stopped(); state.validate(content);
    require(state.companyWorld && state.missionBoard && state.findComputer(input.source) && state.findHost(input.source)->files);
    const auto employer = std::ranges::find(state.companyWorld->companies, input.employer, &SessionCompany::name);
    require(employer != state.companyWorld->companies.end());
    const bool theft = input.kind == AllFileGenerationKind::Theft;
    const auto target = theft ? allTheftGenerationTarget : allDeletionGenerationTarget;
    const auto provider = content.behavior(target);
    const auto &exports = provider.declaration.exports;
    require(provider.requirements.contains(theft ? "all-theft-generation-v1" : "all-deletion-generation-v1") && !provider.declaration.stateSchema &&
        exports.size() == 1 && exports.contains("create") &&
        exports.at("create").arguments == std::vector{ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::String} &&
        exports.at("create").result == ScriptKind::Nil);
    auto candidate = state;
    SessionRandom random(state.randomSeed);
    ScriptExtendedMath math;
    bool invoking = false, accountCreated = false;
    std::string delivery, code;
    std::optional<SessionMissionOffer> offer;
    std::exception_ptr childFailure;
    std::map<std::string, std::string> resources;
    const auto active = [&] { stopped(); require(invoking); };
    const auto writableBank = [&](std::string_view address) -> FileBank & {
        active(); const auto host = std::ranges::find(candidate.hosts, address, &SessionHost::address);
        require(host != candidate.hosts.end() && host->files); return *host->files;
    };
    const auto sourceBank = [&]() -> FileBank & {
        return writableBank(input.source);
    };
    const auto deliveryBank = [&]() -> FileBank & {
        require(!delivery.empty()); return writableBank(delivery);
    };
    const auto text = [&](std::string key) { return SessionText{std::string(target), std::move(key), {}}; };
    const auto offerText = [&](const ScriptValue &field) -> SessionText & {
        active(); require(offer.has_value());
        if (string(field) == "public") return offer->publicDetails;
        if (string(field) == "details") return offer->mission.details;
        if (string(field) == "target") { require(offer->mission.contactTerms && offer->mission.contactTerms->targetInformation); return *offer->mission.contactTerms->targetInformation; }
        throw std::runtime_error("Unknown ALL file generation text field");
    };
    const auto argument = [&](std::span<const ScriptValue> a) -> SessionText & {
        auto &value = offerText(a[0]); const auto &key = string(a[1]);
        require(!key.empty() && key.size() <= 64 && value.arguments.size() + value.references.size() < 64 &&
            !value.arguments.contains(key) && !value.references.contains(key)); return value;
    };
    auto hosts = math.bindings(); hosts.push_back(math.binary32StoreBinding());
    std::vector<ScriptHostFunction> domain{
        {"employer", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue { active(); return input.employer; }},
        {"source_text", {ScriptKind::String}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active(); const auto &computer = *candidate.findComputer(input.source);
            if (string(a[0]) == "company") return computer.company;
            if (string(a[0]) == "name") return computer.name;
            if (string(a[0]) == "address") return computer.address;
            throw std::runtime_error("Unknown ALL file source field");
        }},
        {"source_kind", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(candidate.findComputer(input.source)->security.type);
        }},
        {"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active(); return std::int64_t(random.draw(integer(a[0]), integer(a[1])));
        }},
        {"random31", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::int64_t(random.draw(0, INT32_MAX)); }},
        {"file_server", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(delivery.empty());
            try {
                auto captured = candidate; captured.randomSeed = random.state();
                auto result = prepareFileServer(content, captured, input.employer, source, cancellation);
                delivery = result.address;
                candidate.hosts = std::move(result.state.hosts);
                candidate.companyWorld = std::move(result.state.companyWorld);
                random = SessionRandom(result.state.randomSeed);
                return delivery;
            } catch (...) { childFailure = std::current_exception(); throw; }
        }},
        {"delivery_name", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(!delivery.empty()); return candidate.findComputer(delivery)->name;
        }},
        {"resource", {ScriptKind::String}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active(); const auto &key = string(a[0]);
            require(key.starts_with("data/") && key.size() <= 127 && key.find('\0') == key.npos &&
                key.find(':') == key.npos && key.find('\\') == key.npos && key.back() != '/');
            std::size_t start = 0;
            while (start < key.size()) {
                const auto end = key.find('/', start); const auto part = key.substr(start, end == key.npos ? key.size() - start : end - start);
                require(!part.empty() && part != "." && part != ".."); if (end == key.npos) break; start = end + 1;
            }
            if (const auto found = resources.find(key); found != resources.end()) return found->second;
            require(bool(source.read) && resources.size() < 8);
            const auto bytes = source.read(key); active(); require(bytes.size() <= 65536);
            return resources.emplace(key, std::string(bytes.begin(), bytes.end())).first->second;
        }},
        {"account", {ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); require(!delivery.empty() && !accountCreated);
                const auto computer = std::ranges::find(candidate.companyWorld->computers, delivery, &SessionComputer::address);
                require(computer != candidate.companyWorld->computers.end());
                computer->addAccount({string(a[0]), string(a[1]), integer(a[2], 0)});
                accountCreated = true; code = userIdAccessCode(string(a[0]), string(a[1])); return code;
            }},
        {"file_capacity", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue { return std::int64_t(sourceBank().memory().size()); }},
        {"file_fits", {ScriptKind::Integer}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
            return sourceBank().findPlacement(FileData{"placement", 1, integer(a[0], 1, FileBank::maxCapacity)}).has_value();
        }},
        {"file_resize", {ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue { resize(sourceBank(), a[0]); return {}; }},
        {"file_put", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                require(sourceBank().insert({string(a[0]), 1, integer(a[1], 1, FileBank::maxCapacity), integer(a[2], 0)}).has_value()); return {};
            }},
        {"file_pack", {}, ScriptKind::Nil, [&](std::span<const ScriptValue>) -> ScriptValue { pack(sourceBank()); return {}; }},
        {"file_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue { return std::int64_t(sourceBank().entries().size()); }},
        {"file_swap", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
            auto &bank = sourceBank(); auto files = bank.entries(); auto memory = bank.memory();
            const auto last = static_cast<std::int32_t>(files.size()) - 1;
            const auto left = integer(a[0], 0, last), right = integer(a[1], 0, last);
            std::swap(files[left], files[right]);
            for (auto &slot : memory) { if (slot == left) slot = right; else if (slot == right) slot = left; }
            bank = FileBank::restore(std::move(files), std::move(memory), bank.formatted(), bank.nextId()); return {};
        }},
        {"delivery_capacity", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue { return std::int64_t(deliveryBank().memory().size()); }},
        {"delivery_resize", {ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue { resize(deliveryBank(), a[0]); return {}; }},
        {"offer", theft ? std::vector{ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String,
            ScriptKind::String, ScriptKind::Integer, ScriptKind::String} :
            std::vector{ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer},
            ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); auto &board = *candidate.missionBoard;
                require(!offer && board.offers.size() < 256 && board.nextMissionId <= UINT32_MAX);
                if (theft) require(!delivery.empty() && accountCreated && string(a[13]) == code);
                const auto date = std::get<std::int64_t>(a[4]); require(date > 0 && date <= UINT32_MAX);
                const std::size_t category = theft ? 7 : 5;
                SessionMission mission;
                mission.id = static_cast<std::uint32_t>(board.nextMissionId++); mission.type = theft ? 1 : 2;
                mission.difficulty = integer(a[0], 0, 65535); mission.payment = integer(a[1]);
                mission.employer = {std::string(target), "org.hackerelite.base:world.company.name", {{"company", input.employer}}};
                mission.description = text(string(a[category + 1])); mission.details = text(string(a[category + 3]));
                mission.contact = employer->mailbox; mission.target = input.source; mission.data = "ALL"; mission.displayFile = "ALL";
                mission.links = {input.source};
                if (theft) {
                    mission.links.push_back(delivery); mission.codes = {{delivery, string(a[13])}};
                    mission.allFileTheft = AllFileTheftObjective{delivery, integer(a[5]), integer(a[6]), string(a[7])};
                } else mission.allDeletionCategory = string(a[5]);
                mission.contactTerms = SessionMissionContact{integer(a[category + 5]), text(string(a[category + 4])),
                    text(theft ? "org.hackerelite.base:missions.theft.all.target" : "org.hackerelite.base:missions.delete.all.target"), {}};
                offer = SessionMissionOffer{std::move(mission), static_cast<std::uint32_t>(date), text(string(a[category + 2])), integer(a[2], 0, 65535), integer(a[3], -1, 65535)};
                return {};
            }},
        {"text", {ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
            argument(a).arguments.emplace(string(a[1]), string(a[2])); return {};
        }},
        {"text_integer", {ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
            argument(a).arguments.emplace(string(a[1]), std::get<std::int64_t>(a[2])); return {};
        }},
        {"text_reference", {ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
            argument(a).references.emplace(string(a[1]), text(string(a[2]))); return {};
        }},
        {"offer_position", {ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active(); require(offer.has_value()); auto &offers = candidate.missionBoard->offers;
            const auto index = integer(a[0], 0, static_cast<std::int32_t>(offers.size()));
            offers.insert(offers.begin() + index, std::move(*offer)); offer.reset(); return {};
        }},
        {"offer_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(state.missionBoard->offers.size());
        }},
        {"offer_date", {ScriptKind::Integer}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active(); return std::int64_t(state.missionBoard->offers[integer(a[0], 0, static_cast<std::int32_t>(state.missionBoard->offers.size()) - 1)].date);
        }}
    };
    if (!theft) {
        std::erase_if(domain, [](const auto &host) {
            return host.name == "file_server" || host.name == "delivery_name" || host.name == "resource" ||
                host.name == "account" || host.name == "delivery_capacity" || host.name == "delivery_resize";
        });
        domain.push_back({"contact", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return employer->mailbox;
        }});
    }
    hosts.insert(hosts.end(), std::make_move_iterator(domain.begin()), std::make_move_iterator(domain.end()));
    try {
        auto instance = content.activate(target, std::move(hosts), cancellation);
        math.begin(); invoking = true;
        const std::array<ScriptValue, 3> args{std::int64_t(state.date), input.initial, state.connected ? state.route.back() : std::string{}};
        try { instance->invoke("create", args, cancellation); }
        catch (...) { if (childFailure) std::rethrow_exception(childFailure); throw; }
        if (childFailure) std::rethrow_exception(childFailure);
        invoking = false; math.end(); stopped();
        require(!offer && candidate.missionBoard->nextMissionId == state.missionBoard->nextMissionId + 1 &&
            candidate.missionBoard->offers.size() == state.missionBoard->offers.size() + 1);
        candidate.randomSeed = random.state(); candidate.validate(content); stopped(); return candidate;
    } catch (const ScriptError &error) { throw ScriptError(error.reason, "ALL file generation failed: " + provider.provider); }
    catch (...) { throw std::runtime_error("ALL file generation failed: " + provider.provider); }
}
} // namespace HackerElite
