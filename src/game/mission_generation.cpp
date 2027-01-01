// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_generation.h"
#include "engine/legacy_recurring_event.h"
#include "engine/pack_rule.h"
#include "game/mission_generation_version.h"
#include "game/all_file_generation.h"
#include "game/bank_transfer.h"
#include "game/access_codes.h"
#include "game/game_date.h"
#include "game/game_date_text.h"
#include "resources/detail.h"
#include "game/mission_contact_facts.h"
#include "game/session_random.h"
#include "game/world_population.h"
#include "scripts/extended_math.h"
#include "scripts/program.h"
#include "debug/log.h"
#include <algorithm>
#include <array>
#include <bit>
#include <exception>
#include <functional>
#include <limits>
#include <map>

namespace HackerElite {
namespace {
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
std::int32_t integer(const ScriptValue &value, std::int32_t minimum = INT32_MIN,
                     std::int32_t maximum = INT32_MAX) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= minimum && n <= maximum, "Mission generation argument is out of range");
    return static_cast<std::int32_t>(n);
}
const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }
const std::string *passwordForAccount(const SessionComputer &computer, std::int32_t number) {
    const auto key = std::to_string(number);
    // The account password remains available after its login Name is rewritten.
    for (const auto &record : computer.records.entries())
        if (const auto *stored = record.field("Account Number"); stored && *stored == key)
            if (const auto *password = record.field("Password")) return password;
    return nullptr;
}
// Rebuilding preserves FileIds and validates every memory reference before the
// candidate bank replaces its predecessor. Scripts only choose indices/order.
FileBank bankWith(const FileBank &bank, std::vector<std::optional<FileInstance>> files,
                  std::vector<std::int32_t> memory, FileId next) {
    return FileBank::restore(std::move(files), std::move(memory), bank.formatted(), next);
}

class TransferInvestigationHosts {
public:
    TransferInvestigationHosts(const SessionState &candidate, const MoneyTransferInvestigation &request,
                               std::function<void()> active)
        : _candidate(candidate), _request(request), _active(std::move(active)) {}

    std::size_t sourceIndex() { return facts().source; }
    const std::string &receiver() { return facts().receiver; }

    void addBindings(std::vector<ScriptHostFunction> &domain) {
        std::erase_if(domain, [](const auto &binding) {
            return binding.name.starts_with("hack_") || binding.name == "resource" || binding.name == "trace_account";
        });
        domain.push_back({"transfer_source", {}, ScriptKind::Integer,
            [this](auto) -> ScriptValue { return std::int64_t(sourceIndex() + 1); }});
        domain.push_back({"transfer_account", {}, ScriptKind::Integer,
            [this](auto) -> ScriptValue {
                _active();
                return std::int64_t(_request.source.number);
            }});
        domain.push_back({"transfer_amount", {}, ScriptKind::Integer,
            [this](auto) -> ScriptValue {
                _active();
                return std::int64_t(_request.amount);
            }});
        domain.push_back({"transfer_receiver", {}, ScriptKind::String,
            [this](auto) -> ScriptValue { return receiver(); }});
        domain.push_back({"transfer_password", {}, ScriptKind::String,
            [this](auto) -> ScriptValue { return facts().password; }});
        domain.push_back({"transfer_code", {}, ScriptKind::String,
            [this](auto) -> ScriptValue { return facts().code; }});
    }

private:
    struct Facts {
        std::size_t source;
        std::string receiver, password, code;
    };

    const Facts &facts() {
        _active();
        require(_candidate.companyWorld.has_value(), "Money-transfer investigation facts are unavailable");
        if (!_facts) {
            const auto &computers = _candidate.companyWorld->computers;
            const auto source = std::ranges::find(computers, _request.source.bank, &SessionComputer::address);
            const auto from = _candidate.financialAccount(_request.source);
            const auto to = _candidate.financialAccount(_request.destination);
            require(source != computers.end() && from && to,
                    "Money-transfer investigation requires both canonical accounts");
            const auto *password = passwordForAccount(*source, _request.source.number);
            require(password, "Money-transfer source credentials are unavailable");
            _facts = Facts{std::size_t(source - computers.begin()), std::string(to->owner),
                           *password, userIdAccessCode(std::to_string(_request.source.number), *password)};
        }
        return *_facts;
    }

    const SessionState &_candidate;
    const MoneyTransferInvestigation &_request;
    std::function<void()> _active;
    std::optional<Facts> _facts;
};
} // namespace
enum class GenerationOperation { Initialize, Generate, StarterTheft, StarterDeletion, ComputerHacked, MoneyTransferred, FileCompleted, LanCaught };
struct GenerationRequest {
    GenerationOperation operation;
    std::size_t computer = 0;
    std::string_view hacker;
    const MissionGenerationSource *source = nullptr;
    const MoneyTransferInvestigation *transfer = nullptr;
    bool initial = false;
    const AccessLog *incident = nullptr;
    const SessionMission *completed = nullptr;
    const CompanyWorldSource *worldSource = nullptr;
    std::span<const SecuritySystemState> connectedSystems{};
    std::vector<MissionGenerationObservation> *observations = nullptr;
    std::string_view target = missionGenerationTarget;
};
static TraceAdmissionResult runOffers(const ContentSet &content, SessionState &candidate,
                                      const GenerationRequest &request, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Mission generation cancelled");
    };
    stopped();
    std::size_t randomObservations = 0, indexObservations = 0;
    const auto observe = [&](std::string_view operation, std::int32_t first, std::int32_t second, std::int32_t result) {
        if (!request.observations) return;
        auto &count = (operation == "random" || operation == "random31") ? randomObservations : indexObservations;
        if (count++ < 128)
            request.observations->push_back({operation, first, second, result});
    };
    const bool initial = request.operation == GenerationOperation::Initialize;
    const bool starter = request.operation == GenerationOperation::StarterTheft ||
        request.operation == GenerationOperation::StarterDeletion;
    const bool hacked = request.operation == GenerationOperation::ComputerHacked;
    const bool transferred = request.operation == GenerationOperation::MoneyTransferred;
    const bool completed = request.operation == GenerationOperation::FileCompleted;
    const bool lanCaught = request.operation == GenerationOperation::LanCaught;
    const bool incident = hacked || transferred || completed || lanCaught;
    require(!(initial || starter) || !candidate.connected, "Initial mission generation requires a disconnected world");
    require(candidate.missionBoard.has_value(), "Mission generation requires a prepared board");
    constexpr std::string_view lanInvestigation = "hacker-elite:missions.lan-investigation";
    constexpr std::string_view starterGeneration = "hacker-elite:missions.starter";
    const auto targetBehavior = lanCaught ? lanInvestigation : starter ? starterGeneration : request.target;
    const auto selected = content.behavior(targetBehavior);
    const auto operation = selected.declaration.exports.find("initialize");
    const auto version = missionGenerationVersion(selected.requirements);
    const bool nativeCompanyIndex = version >= 25;
    const bool liveSecurity = version >= 24;
    const bool indexedCompanies = version >= 23;
    const bool financialTargets = version >= 22;
    const bool frameUser = version >= 21;
    const bool removeUser = version >= 20;
    const bool removeComputer = version >= 19;
    const bool accountChange = version >= 18;
    const bool allDeletion = version >= 17;
    const bool targetCreation = version >= 16;
    const auto connectedAddress = candidate.connected && !request.connectedSystems.empty()
        ? std::string(candidate.computerAddressAt(candidate.route.back())) : std::string{};
    if (lanCaught) {
        require(selected.requirements.contains("lan-pursuit-v1") && !selected.declaration.stateSchema &&
                selected.declaration.exports.size() == 1, "Invalid LAN investigation contract");
    } else if (starter) {
        const auto command = selected.declaration.exports.find("starter");
        require(selected.requirements.contains("starter-missions-v1") && !selected.declaration.stateSchema &&
                selected.declaration.exports.size() == 1 && command != selected.declaration.exports.end() &&
                command->second.arguments == std::vector{ScriptKind::Integer, ScriptKind::Boolean} &&
                command->second.result == ScriptKind::Nil, "Invalid starter-missions-v1 contract");
    } else require(version != 0 && !selected.declaration.stateSchema &&
                selected.declaration.exports.size() == 6 && operation != selected.declaration.exports.end() &&
                operation->second.arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer} &&
                operation->second.result == ScriptKind::Nil,
            "Mission generation requires mission-generation-v15 through v25 and stateless commands");
    TraceAdmissionResult admission;
    auto &board = *candidate.missionBoard;
    const auto firstGeneratedId = board.nextMissionId;
    SessionRandom random(candidate.randomSeed);
    ScriptExtendedMath math;
    bool invoking = false;
    std::optional<SessionNews> news;
    std::exception_ptr childFailure;
    std::vector<std::size_t> people, computerOrder, companyOrder;
    const auto targetOrder = [&](const auto &rows, auto nameOf) {
        std::vector<std::string_view> names;
        names.reserve(rows.size());
        for (const auto &row : rows) names.push_back(std::invoke(nameOf, row));
        try {
            return selectPackNameOrder(content,
                {"hacker-elite:missions.target-order", "mission-target-order-v1", "name_compare"},
                names, cancellation);
        } catch (...) {
            childFailure = std::current_exception();
            throw;
        }
    };
    const auto active = [&] {
        stopped();
        require(invoking, "Mission generation hosts require an active attempt");
    };
    const auto company = [&](const ScriptValue &index) -> const SessionCompany & {
        active();
        require(candidate.companyWorld.has_value(), "Unknown company world");
        const auto i = integer(index, 1, static_cast<std::int32_t>(candidate.companyWorld->companies.size()));
        return candidate.companyWorld->companies[i - 1];
    };
    const auto computer = [&](const ScriptValue &index) -> const SessionComputer & {
        active();
        require(candidate.companyWorld.has_value(), "Unknown computer world");
        const auto i = integer(index, 1, static_cast<std::int32_t>(candidate.companyWorld->computers.size()));
        return candidate.companyWorld->computers[i - 1];
    };
    const auto bank = [&](const ScriptValue &index) -> FileBank & {
        const auto &value = computer(index);
        const auto found = std::ranges::find(candidate.hosts, value.address, &SessionHost::address);
        require(found != candidate.hosts.end() && found->files.has_value(), "Target has no file bank");
        return *found->files;
    };
    const auto financialBank = [&](const ScriptValue &index) -> const FinancialBank & {
        const auto *value = candidate.findFinancialBank(computer(index).address);
        require(value, "Target has no canonical financial bank");
        return *value;
    };
    const auto text = [&](const ScriptValue &key) {
        return SessionText{std::string(request.target), string(key), {}};
    };
    const auto generatedOffer = [&](const ScriptValue &value) -> SessionMissionOffer & {
        active();
        const auto id = std::get<std::int64_t>(value);
        const auto found = std::ranges::find_if(board.offers, [&](const auto &o) { return o.mission.id == id; });
        require(id >= 0 && static_cast<std::uint64_t>(id) >= firstGeneratedId && found != board.offers.end() &&
                    found->mission.description.behavior == request.target,
                "Unknown generated offer");
        return *found;
    };
    const auto offerText = [&](std::span<const ScriptValue> a) -> SessionText & {
        auto &offer = generatedOffer(a[0]);
        const auto &field = string(a[1]);
        if (field == "public-details") return offer.publicDetails;
        if (field == "details") return offer.mission.details;
        if (field == "description") return offer.mission.description;
        if (field == "employer") return offer.mission.employer;
        if (accountChange && field == "contact-target" && offer.mission.contactTerms &&
            offer.mission.contactTerms->targetInformation) return *offer.mission.contactTerms->targetInformation;
        throw std::runtime_error("Unsupported generated offer text field");
    };
    const auto recordField = [&](std::span<const ScriptValue> a) -> const std::string * {
        const auto &records = computer(a[0]).records.entries();
        const auto index = integer(a[1], 1, static_cast<std::int32_t>(records.size()));
        require(!string(a[2]).empty() && string(a[2]).size() <= RecordBank::maxKeyBytes,
                "Invalid generation record field");
        return records[index - 1].field(string(a[2]));
    };
    const auto argument = [](const SessionText &value, const std::string &name) {
        require(!name.empty() && name.size() <= 64 && value.arguments.size() + value.references.size() < 64 &&
                    !value.arguments.contains(name) && !value.references.contains(name),
                "Invalid/duplicate generated offer argument");
    };
    const auto financialOffer = [&](std::span<const ScriptValue> a, SessionFinancialQuery query) -> ScriptValue {
        const auto &employer = company(a[0]);
        const auto &target = computer(a[1]);
        const auto number = integer(a[2]);
        require(candidate.financialAccount({target.address, number}).has_value(), "Unknown financial account");
        query.account = number;
        query.validate();
        require(board.offers.size() < 256 && board.nextMissionId <= UINT32_MAX,
                "Generated offer capacity or identity exhausted");
        const auto date = std::get<std::int64_t>(a[8]);
        require(date > 0 && date <= UINT32_MAX, "Generated offer date is out of range");
        const auto id = static_cast<std::uint32_t>(board.nextMissionId);
        auto details = text(a[12]);
        details.arguments = {{"contact", employer.mailbox}};
        SessionMission mission{id,
                               3,
                               static_cast<std::uint32_t>(integer(a[4], 0, 65535)),
                               integer(a[5]),
                               text(a[9]),
                               text(a[10]),
                               std::move(details),
                               employer.mailbox,
                               target.address,
                               {},
                               {},
                               {target.address}};
        mission.financialQuery = std::move(query);
        board.offers.push_back({std::move(mission), static_cast<std::uint32_t>(date), text(a[11]),
                                integer(a[6], 0, 65535), integer(a[7], -1, 65535)});
        ++board.nextMissionId;
        return std::int64_t(id);
    };
    std::optional<TransferInvestigationHosts> transferHosts;
    if (transferred) {
        require(request.transfer, "Money-transfer investigation facts are unavailable");
        transferHosts.emplace(candidate, *request.transfer, active);
    }
    auto hosts = math.bindings();
    hosts.push_back(math.binary32StoreBinding());
    std::vector<ScriptHostFunction> domain{
        {"offer_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(board.offers.size());
        }},
        {"offer_date", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active();
                const auto index = integer(a[0], 1, static_cast<std::int32_t>(board.offers.size()));
                return std::int64_t(board.offers[index - 1].date);
            }},
        {"offer_move", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                (void)offerText(std::array<ScriptValue, 2>{a[0], std::string("description")});
                const auto id = std::get<std::int64_t>(a[0]);
                const auto index = integer(a[1], 1, static_cast<std::int32_t>(board.offers.size())) - 1;
                const auto from = std::ranges::find_if(board.offers, [&](const auto &o) { return o.mission.id == id; });
                const auto to = board.offers.begin() + index;
                if (to < from) std::rotate(to, from, from + 1);
                else if (to > from) std::rotate(from, from + 1, to + 1);
                return {};
            }},
        {"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active();
                const auto first = integer(a[0]), second = integer(a[1]);
                const auto result = random.draw(first, second);
                observe("random", first, second, result);
                return std::int64_t(result);
            }},
        {"random31", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active();
            const auto result = random.draw(0, INT32_MAX);
            observe("random31", 0, INT32_MAX, result);
            return std::int64_t(result);
        }},
        {"company_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(candidate.companyWorld ? candidate.companyWorld->companies.size() : 0);
        }},
        {"company_name", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return std::string(company(a[0]).nativeName()); }},
        {"company_type", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(company(a[0]).type); }},
        {"computer_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(candidate.companyWorld ? candidate.companyWorld->computers.size() : 0);
        }},
        {"academic_computer", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active();
            if (!candidate.population || !candidate.population->academicHost) return std::int64_t(0);
            const auto &computers = candidate.companyWorld->computers;
            const auto found = std::ranges::find(computers, *candidate.population->academicHost, &SessionComputer::address);
            require(found != computers.end(), "Unknown academic computer");
            return std::int64_t(found - computers.begin() + 1);
        }},
        {"social_security_computer", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active();
            if (!candidate.socialSecurity || !candidate.socialSecurity->host) return std::int64_t(0);
            const auto &computers = candidate.companyWorld->computers;
            const auto found = std::ranges::find(computers, *candidate.socialSecurity->host, &SessionComputer::address);
            require(found != computers.end(), "Unknown social-security computer");
            return std::int64_t(found - computers.begin() + 1);
        }},
        {"criminal_computer", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active();
            if (!candidate.criminal || !candidate.criminal->host) return std::int64_t(0);
            const auto &computers = candidate.companyWorld->computers;
            const auto found = std::ranges::find(computers, *candidate.criminal->host, &SessionComputer::address);
            require(found != computers.end(), "Unknown criminal computer");
            return std::int64_t(found - computers.begin() + 1);
        }},
        {"player_name", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return candidate.profile.registration.name;
        }},
        {"financial_bank",
         {ScriptKind::Integer},
         ScriptKind::Boolean,
         [&](std::span<const ScriptValue> a) -> ScriptValue {
             return candidate.findFinancialBank(computer(a[0]).address) != nullptr;
         }},
        {"financial_count",
         {ScriptKind::Integer},
         ScriptKind::Integer,
         [&](std::span<const ScriptValue> a) -> ScriptValue {
             return std::int64_t(financialBank(a[0]).entries().size());
         }},
        {"financial_number",
         {ScriptKind::Integer, ScriptKind::Integer},
         ScriptKind::Integer,
         [&](std::span<const ScriptValue> a) -> ScriptValue {
             const auto &entries = financialBank(a[0]).entries();
             const auto index = integer(a[1], 1, static_cast<std::int32_t>(entries.size()));
             return std::int64_t(entries[index - 1].number);
         }},
        {"financial_owner",
         {ScriptKind::Integer, ScriptKind::Integer},
         ScriptKind::String,
         [&](std::span<const ScriptValue> a) -> ScriptValue {
             const auto value = candidate.financialAccount({computer(a[0]).address, integer(a[1])});
             require(value.has_value(), "Unknown generation financial account");
             return std::string(value->owner);
         }},
        {"financial_player_account", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Boolean,
         [&](std::span<const ScriptValue> a) -> ScriptValue {
             const FinancialAccountReference reference{computer(a[0]).address, integer(a[1])};
             require(candidate.financialAccount(reference).has_value(), "Unknown financial account");
             if (reference.bank == candidate.account.bank && reference.number == candidate.account.number) return true;
             return financialTargets && candidate.financial && candidate.financial->playerAccounts &&
                 std::ranges::find(*candidate.financial->playerAccounts, reference) != candidate.financial->playerAccounts->end();
         }},
        {"financial_person", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
         [&](std::span<const ScriptValue> a) -> ScriptValue {
             const auto *entry = financialBank(a[0]).find(integer(a[1]));
             const auto *owned = entry ? std::get_if<OwnedFinancialAccount>(&entry->value) : nullptr;
             require(owned, "Financial actor requires an owned NPC account");
             return std::int64_t(owned->person);
         }},
        {"financial_credit", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
         [&](std::span<const ScriptValue> a) -> ScriptValue {
             const auto address = computer(a[0]).address;
             const auto number = integer(a[1]), amount = integer(a[2]);
             require(candidate.financial.has_value(), "Unknown financial world");
             auto found = std::ranges::find(candidate.financial->banks, address, &SessionFinancialBank::host);
             require(found != candidate.financial->banks.end(), "Unknown financial bank");
             auto entries = found->accounts.entries();
             const auto entry = std::ranges::find(entries, number, &FinancialAccount::number);
             auto *owned = entry == entries.end() ? nullptr : std::get_if<OwnedFinancialAccount>(&entry->value);
             require(owned, "Financial credit requires an owned NPC account");
             owned->balance = std::bit_cast<std::int32_t>(std::uint32_t(owned->balance) + std::uint32_t(amount));
             found->accounts = FinancialBank::restore(std::move(entries), found->accounts.previousNumber());
             return {};
         }},
        {"financial_transfer",
         {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
          ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::String,
         [&](std::span<const ScriptValue> a) -> ScriptValue {
             try {
                 const auto actor = std::get<std::int64_t>(a[5]);
                 require(actor > 0 && actor <= UINT32_MAX, "Invalid financial transfer actor");
                 const NpcBankTransfer request{{computer(a[0]).address, integer(a[1])},
                                              {computer(a[2]).address, integer(a[3])}, integer(a[4]), PersonId(actor)};
                 auto settled = prepareNpcBankTransfer(content, candidate, request, cancellation);
                 if (settled.outcome == BankTransferOutcome::Refused) return std::string("refused");
                 require(settled.outcome == BankTransferOutcome::Transferred && settled.state,
                         "Unsupported generation transfer");
                 // Retain board references while composing the settlement's financial-only changes.
                 candidate.financial = std::move(settled.state->financial);
                 return std::string("transferred");
             } catch (...) {
                 childFailure = std::current_exception();
                 throw;
             }
         }},
        {"person_known", {ScriptKind::String}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active();
                require(!string(a[0]).empty() && string(a[0]).size() <= 127, "Invalid generation person name");
                return candidate.population && std::ranges::any_of(candidate.population->people,
                    [&](const auto &person) { return person.name == string(a[0]); });
            }},
        {"record_count", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                return std::int64_t(computer(a[0]).records.entries().size());
            }},
        {"record_has", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return recordField(a) != nullptr; }},
        {"record_value", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto *value = recordField(a);
                require(value, "Generation record field is absent");
                return *value;
            }},
        {"contains", {ScriptKind::String, ScriptKind::String}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active();
                require(string(a[0]).size() <= RecordBank::maxValueBytes && string(a[1]).size() <= RecordBank::maxValueBytes,
                        "Generation substring input is too long");
                return string(a[0]).find(string(a[1])) != std::string::npos;
            }},
        {"computer_text", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = computer(a[0]);
                if (string(a[1]) == "name") return value.name;
                if (string(a[1]) == "company") return std::string(candidate.nativeCompanyName(value.company));
                if (string(a[1]) == "address") return value.address;
                throw std::runtime_error("Unknown generation computer text field");
            }},
        {"computer_integer", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = computer(a[0]);
                if (string(a[1]) == "type") return std::int64_t(value.security.type);
                if (string(a[1]) == "trace-action") return std::int64_t(value.security.action);
                throw std::runtime_error("Unknown generation computer integer field");
            }},
        {"computer_flag", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = computer(a[0]);
                if (string(a[1]) == "running") return value.running;
                if (string(a[1]) == "open") return value.externallyOpen;
                if (string(a[1]) == "targetable") return candidate.findHost(value.address)->targetable.value_or(false);
                if (string(a[1]) == "bank") return candidate.findHost(value.address)->files.has_value();
                throw std::runtime_error("Unknown generation computer flag");
            }},
        {"system_enabled", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = computer(a[0]);
                const auto type = integer(a[1], 0);
                return std::ranges::any_of(value.security.systems,
                    [&](const auto &system) { return system.type == type && system.enabled; });
            }},
        {"bank_capacity", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(bank(a[0]).memory().size()); }},
        {"bank_count", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(bank(a[0]).entries().size()); }},
        {"bank_live_count", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                return std::int64_t(std::ranges::count_if(bank(a[0]).entries(), [](const auto &file) { return bool(file); }));
            }},
        {"bank_fits", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                return bank(a[0]).findPlacement(FileData{"placement", 1, integer(a[1], 1, FileBank::maxCapacity)}).has_value();
            }},
        {"bank_resize", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = bank(a[0]);
                auto memory = value.memory();
                const auto capacity = integer(a[1], static_cast<std::int32_t>(memory.size()), FileBank::maxCapacity);
                memory.resize(capacity, -1);
                value = bankWith(value, value.entries(), std::move(memory), value.nextId()); return {};
            }},
        {"file_offer", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String,
            ScriptKind::String},
            ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto kind = static_cast<std::uint32_t>(integer(a[0], 1, 2));
                const auto &employer = company(a[1]);
                const auto &target = computer(a[2]);
                require(target.security.type == 2, "Generated objective requires a supported type-2 target");
                auto &value = bank(a[2]);
                require(board.offers.size() < 256 && board.nextMissionId <= UINT32_MAX &&
                            value.entries().size() < FileBank::maxFiles && value.nextId() != UINT64_MAX,
                        "Generated file/offer capacity or identity exhausted");
                FileData data{string(a[3]), 1, integer(a[4], 1, FileBank::maxCapacity), integer(a[5], 0)};
                data.validate();
                require(data.title != "ALL", "Generated objective cannot use ALL");
                const auto start = value.findPlacement(data);
                require(start.has_value(), "Generated file does not fit target bank");
                auto files = value.entries();
                auto memory = value.memory();
                const auto index = integer(a[6], 0, files.empty() ? 0 : static_cast<std::int32_t>(files.size() - 1));
                if (files.empty()) files.emplace_back();
                if (files[index]) {
                    const auto displaced = static_cast<std::int32_t>(files.size());
                    files.push_back(files[index]);
                    for (auto &slot : memory) if (slot == index) slot = displaced;
                }
                files[index] = FileInstance{value.nextId(), data};
                for (std::int32_t slot = *start; slot < *start + data.size; ++slot) memory[slot] = index;
                auto nextBank = bankWith(value, std::move(files), std::move(memory), value.nextId() + 1);
                const auto id = static_cast<std::uint32_t>(board.nextMissionId);
                auto details = text(a[15]);
                details.arguments = {{"target_file", data.title}, {"contact", employer.mailbox}};
                SessionMission mission{id, kind, static_cast<std::uint32_t>(integer(a[7], 0, 65535)), integer(a[8]),
                    text(a[12]), text(a[13]), std::move(details),
                    employer.mailbox, target.address, data.title, data.title, {target.address}};
                const auto date = std::get<std::int64_t>(a[11]);
                require(date > 0 && date <= UINT32_MAX, "Generated offer date is out of range");
                board.offers.push_back({std::move(mission), static_cast<std::uint32_t>(date),
                    text(a[14]), integer(a[9], 0, 65535), integer(a[10], -1, 65535)});
                ++board.nextMissionId;
                value = std::move(nextBank);
                return std::int64_t(id);
            }},
        {"record_offer", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String, ScriptKind::String,
            ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String,
            ScriptKind::String}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &employer = company(a[0]);
                const auto &target = computer(a[1]);
                require(board.offers.size() < 256 && board.nextMissionId <= UINT32_MAX,
                        "Generated offer capacity or identity exhausted");
                const auto date = std::get<std::int64_t>(a[10]);
                require(date > 0 && date <= UINT32_MAX, "Generated offer date is out of range");
                const auto id = static_cast<std::uint32_t>(board.nextMissionId);
                auto details = text(a[14]);
                details.arguments = {{"contact", employer.mailbox}};
                SessionMission mission{id, 4, static_cast<std::uint32_t>(integer(a[6], 0, 65535)), integer(a[7]),
                    text(a[11]), text(a[12]), std::move(details), employer.mailbox, target.address, {}, {}, {target.address}};
                mission.recordChange = SessionRecordChange{string(a[2]), string(a[3]), string(a[4]), string(a[5])};
                board.offers.push_back({std::move(mission), static_cast<std::uint32_t>(date), text(a[13]),
                    integer(a[8], 0, 65535), integer(a[9], -1, 65535)});
                ++board.nextMissionId;
                return std::int64_t(id);
            }},
        {"financial_offer",
         {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String,
          ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
          ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String},
         ScriptKind::Integer,
         [&](std::span<const ScriptValue> a) -> ScriptValue {
             const auto &mode = string(a[3]);
             require(mode == "Balance" || mode == "Loan", "Unsupported financial mode");
             return financialOffer(a, {0, mode == "Balance" ? FinancialQueryMode::Balance : FinancialQueryMode::Loan});
         }},
        {"financial_trace_offer",
         {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String,
          ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
          ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String},
         ScriptKind::Integer,
         [&](std::span<const ScriptValue> a) -> ScriptValue {
             return financialOffer(a, {0, FinancialQueryMode::TraceTransfer, string(a[3])});
         }},
        {"offer_contact", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String},
            ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &mission = generatedOffer(a[0]).mission;
                require(!mission.contactTerms, "Duplicate generated Contact terms");
                const auto answer = [&](const ScriptValue &value) -> std::optional<SessionText> {
                    return string(value).empty() ? std::nullopt : std::optional(text(value));
                };
                mission.contactTerms = SessionMissionContact{integer(a[1]), answer(a[2]), answer(a[3]), answer(a[4])};
                return {};
            }},
        {"bank_swap", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = bank(a[0]);
                auto files = value.entries();
                auto memory = value.memory();
                const auto maximum = static_cast<std::int32_t>(files.size()) - 1;
                const auto left = integer(a[1], 0, maximum), right = integer(a[2], 0, maximum);
                std::swap(files[left], files[right]);
                for (auto &slot : memory) {
                    if (slot == left) slot = right;
                    else if (slot == right) slot = left;
                }
                value = bankWith(value, std::move(files), std::move(memory), value.nextId()); return {};
            }},
        {"bank_pack", {ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = bank(a[0]);
                std::vector<std::optional<FileInstance>> files;
                std::vector<std::int32_t> memory(value.memory().size(), -1);
                std::size_t start = 0;
                for (const auto &file : value.entries()) if (file) {
                    require(start + file->data.size <= memory.size(), "Packed bank exceeds capacity");
                    std::fill_n(memory.begin() + start, file->data.size, static_cast<std::int32_t>(files.size()));
                    start += file->data.size;
                    files.push_back(file);
                }
                value = bankWith(value, std::move(files), std::move(memory), value.nextId()); return {};
            }},
        {"offer_text", {ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = offerText(a); argument(value, string(a[2]));
                value.arguments.emplace(string(a[2]), string(a[3])); return {};
            }},
        {"offer_integer", {ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = offerText(a); argument(value, string(a[2]));
                value.arguments.emplace(string(a[2]), std::get<std::int64_t>(a[3])); return {};
            }},
        {"offer_reference", {ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = offerText(a); argument(value, string(a[2]));
                value.references.emplace(string(a[2]), text(a[3])); return {};
            }}
    };
    std::map<std::string, std::string> resources;
    bool accountCreated = false;
    std::optional<std::size_t> completedComputer;
    const auto incidentIndex = [&]() -> std::size_t {
        if (hacked || lanCaught) return request.computer;
        if (transferHosts) return transferHosts->sourceIndex();
        active(); require(completed && request.completed && !request.completed->links.empty() && candidate.companyWorld,
                          "Completed mission has no trace link");
        if (!completedComputer) {
            const auto *target = candidate.computerAt(request.completed->links.front());
            require(target, "Completed mission trace link is unavailable");
            completedComputer = std::size_t(target - candidate.companyWorld->computers.data());
        }
        return *completedComputer;
    };
    const auto theftComputer = [&]() -> const SessionComputer & {
        active();
        require(completed && request.completed && request.completed->type == 1 && request.completed->allFileTheft,
                "Theft news requires a captured ALL theft objective");
        const auto *source = candidate.computerAt(request.completed->target);
        require(source, "Theft news source computer is unavailable");
        return *source;
    };
    const auto incidentComputer = [&](const ScriptValue &value) -> SessionComputer & {
        const auto &observed = computer(value);
        require(incident, "Investigation target requires an incident");
        const auto index = incidentIndex();
        require(&observed == &candidate.companyWorld->computers[index], "Investigation target is outside this incident");
        return candidate.companyWorld->computers[index];
    };
    const auto observedOffer = [&](const ScriptValue &value) -> const SessionMission & {
        active(); const auto at = integer(value, 1, static_cast<std::int32_t>(board.offers.size()));
        return board.offers[at - 1].mission;
    };
    if (liveSecurity && !incident) {
        domain.push_back({"system_running", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = computer(a[0]);
                const auto type = integer(a[1], 0);
                const auto live = value.address == connectedAddress ? request.connectedSystems
                                                                    : std::span<const SecuritySystemState>{};
                // The candidate owns enabled changes already staged by earlier world events.
                const auto &systems = value.security.systems;
                for (std::size_t i = 0; i < systems.size(); ++i) {
                    const auto &system = systems[i];
                    if (system.type == type && system.enabled &&
                        !(i < live.size() && live[i].type == type && live[i].level == system.level && live[i].bypassed))
                        return true;
                }
                return false;
            }});
    }
    if (incident) {
        std::erase_if(domain, [](const auto &binding) { return binding.name.starts_with("financial_"); });
        if (transferred || completed || lanCaught) {
            constexpr std::array<std::string_view, 20> allowed{"offer_count", "offer_date", "offer_move", "random", "random31",
                "company_count", "company_name", "company_type", "computer_count", "computer_text", "computer_integer",
                "computer_flag", "player_name", "offer_contact", "offer_text", "offer_integer", "offer_reference",
                "contains", "system_enabled", "person_known"};
            std::erase_if(domain, [&](const auto &binding) {
                return std::ranges::find(allowed, binding.name) == allowed.end();
            });
        }
        domain.push_back({"offer_type", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(observedOffer(a[0]).type); }});
        domain.push_back({"offer_hacker", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return observedOffer(a[0]).traceHacker.value_or(""); }});
        domain.push_back({"offer_first_link", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &links = observedOffer(a[0]).links; return links.empty() ? std::string{} : links.front();
            }});
        domain.push_back({"hack_actor_known", {}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue>) -> ScriptValue {
                active(); require(incident, "Actor query requires investigation admission");
                return request.hacker == "PLAYER" || (candidate.population && std::ranges::any_of(candidate.population->people,
                    [&](const auto &person) { return person.name == request.hacker; }));
            }});
        domain.push_back({"hack_incident", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                require(hacked, "Computer incident requires a computer breach");
                const auto &target = incidentComputer(a[0]); require(!admission.reported, "Investigation incident was already reported");
                auto host = std::ranges::find(candidate.hosts, target.address, &SessionHost::address);
                require(host != candidate.hosts.end(), "Investigation host is unavailable");
                const auto amount = std::bit_cast<std::uint32_t>(integer(a[1]));
                host->recentHacks.recent = std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(host->recentHacks.recent) + amount);
                host->recentHacks.currentPeriod = std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(host->recentHacks.currentPeriod) + amount);
                admission.reported = true; return {};
            }});
        domain.push_back({"hack_recent", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue {
                active(); require(hacked, "Recent hacks require a computer breach");
                const auto *host = candidate.findHost(candidate.companyWorld->computers[request.computer].address);
                require(host, "Investigation host is unavailable");
                return std::int64_t(host->recentHacks.recent);
            }});
        domain.push_back({"hack_date", {}, ScriptKind::String,
            [&](std::span<const ScriptValue>) -> ScriptValue {
                active(); require(hacked && request.incident, "Breach date is unavailable");
                return formatGameDate(content.catalogs(), "en", GameDate(request.incident->date)).longText.message.text;
            }});
        domain.push_back({"hack_news", {ScriptKind::Integer, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                require(hacked, "Breach news requires a computer breach");
                const auto &target = incidentComputer(a[0]);
                require(!news && candidate.news && candidate.news->size() < 4096, "Breach news history is unavailable or full");
                news = SessionNews{candidate.date, 1, target.address, " ", text(a[1]), SessionNewsText{text(a[2])}};
                return {};
            }});
        domain.push_back({"hack_news_argument", std::vector(3, ScriptKind::String), ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); require(hacked && news, "Breach news is undeclared");
                const auto &field = string(a[0]), &key = string(a[1]), &value = string(a[2]);
                require(field == "headline" || field == "details", "Invalid breach news field");
                auto &recipe = std::get<SessionText>(field == "headline" ? news->headline : *news->details);
                argument(recipe, key);
                require(value.size() <= 32768 && value.find('\0') == value.npos, "Invalid breach news argument");
                recipe.arguments.emplace(key, value); return {};
            }});
        domain.push_back({"resource", {ScriptKind::String}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); require((hacked || completed) && request.source && bool(*request.source), "Investigation resources are unavailable");
                const auto key = Detail::normalizeResourceName(string(a[0]), "Investigation resource");
                require(key.starts_with("data/") && key.size() <= 127 && key.find(':') == key.npos && key.back() != '/', "Invalid investigation resource");
                std::size_t start = 0;
                while (start < key.size()) {
                    const auto end = key.find('/', start); const auto part = key.substr(start, end == key.npos ? key.size() - start : end - start);
                    require(!part.empty() && part != "." && part != "..", "Invalid investigation resource");
                    if (end == key.npos) break; start = end + 1;
                }
                if (const auto found = resources.find(key); found != resources.end()) return found->second;
                require(resources.size() < 8, "Investigation resource count exceeded");
                const auto bytes = (*request.source)(key); active(); require(bytes.size() <= 65536, "Investigation resource is too large");
                return resources.emplace(key, std::string(bytes.begin(), bytes.end())).first->second;
            }});
        domain.push_back({"trace_account", {ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                require(hacked || completed, "Temporary accounts require a computer investigation");
                auto &target = incidentComputer(a[0]); require(!accountCreated, "Investigation account was already declared");
                target.addAccount({string(a[1]), string(a[2]), integer(a[3], 0)}); accountCreated = true;
                return userIdAccessCode(string(a[1]), string(a[2]));
            }});
        domain.push_back({"trace_offer", {ScriptKind::Integer, ScriptKind::String, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String,
            ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &target = incidentComputer(a[0]);
                require(string(a[1]) == request.hacker && string(a[1]).size() <= 63 &&
                    board.nextMissionId == firstGeneratedId && board.offers.size() < 256 &&
                    board.nextMissionId <= UINT32_MAX, "Investigation mission scope or capacity is invalid");
                const auto date = std::get<std::int64_t>(a[6]); require(date > 0 && date <= UINT32_MAX, "Investigation date is invalid");
                const auto id = static_cast<std::uint32_t>(board.nextMissionId++);
                auto details = text(a[11]); details.arguments = {{"contact", string(a[7])}};
                SessionMission mission{id, 6, static_cast<std::uint32_t>(integer(a[2], 0, 65535)), integer(a[3]),
                    text(a[8]), text(a[9]), std::move(details), string(a[7]), target.address, {}, {}, {target.address}};
                mission.traceHacker = string(a[1]);
                mission.traceReceiver = transferHosts ? transferHosts->receiver() : std::string{};
                board.offers.push_back({std::move(mission), static_cast<std::uint32_t>(date), text(a[10]),
                                       integer(a[4], 0, 65535), integer(a[5], -1, 65535)});
                return std::int64_t(id);
            }});
        domain.push_back({"offer_priority", {ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue { generatedOffer(a[0]).mission.npcPriority = std::get<bool>(a[1]); return {}; }});
        domain.push_back({"offer_code", {ScriptKind::Integer, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &codes = generatedOffer(a[0]).mission.codes;
                require(candidate.findHost(string(a[1])) && string(a[2]).size() <= 127 && codes.size() < 256,
                        "Investigation code scope or capacity is invalid");
                AccessLog{1,string(a[1]),string(a[2]),0,0,{}}.validate();
                require(std::ranges::none_of(codes,[&](const auto &code) { return code.address == string(a[1]) && code.value == string(a[2]); }),
                        "Investigation code was already declared");
                codes.push_back({string(a[1]), string(a[2])}); return {};
            }});
        domain.push_back({"offer_date_reference", {ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = offerText(a); argument(value, string(a[2])); const auto date = std::get<std::int64_t>(a[4]);
                require(date > 0 && date <= UINT32_MAX, "Investigation date reference is invalid");
                auto leaf = text(a[3]); const auto fields = GameDate(static_cast<std::uint32_t>(date)).fields();
                leaf.arguments = {{"hour", std::int64_t(fields.hour)}, {"minute", std::int64_t(fields.minute)},
                                  {"day", std::int64_t(fields.day)}, {"month", std::int64_t(fields.month)}, {"year", std::int64_t(fields.year)}};
                value.references.emplace(string(a[2]), std::move(leaf)); return {};
            }});
    }
    if (completed) {
        std::erase_if(domain, [](const auto &binding) { return binding.name.starts_with("hack_"); });
        domain.push_back({"completed_kind", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue {
                active(); return std::int64_t(request.completed->type);
            }});
        domain.push_back({"theft_source", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue {
                const auto &source = theftComputer();
                const auto &computers = candidate.companyWorld->computers;
                return std::int64_t(&source - computers.data() + 1);
            }});
        domain.push_back({"theft_recent", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue {
                const auto *host = candidate.findHost(theftComputer().address);
                require(host, "Theft news source host is unavailable");
                return std::int64_t(host->recentHacks.recent);
            }});
        domain.push_back({"theft_total", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue {
                active(); require(request.completed->type == 1 && request.completed->allFileTheft, "Theft objective is unavailable");
                return std::int64_t(request.completed->allFileTheft->totalSize);
            }});
        domain.push_back({"theft_category", {}, ScriptKind::String,
            [&](std::span<const ScriptValue>) -> ScriptValue {
                active(); require(request.completed->type == 1 && request.completed->allFileTheft, "Theft objective is unavailable");
                return request.completed->allFileTheft->category;
            }});
        domain.push_back({"theft_news", {ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &source = theftComputer();
                require(!news && candidate.news && candidate.news->size() < 4096,
                        "Theft news history is unavailable or full");
                news = SessionNews{candidate.date, 4, source.address, " ", text(a[0]), SessionNewsText{text(a[1])}};
                return {};
            }});
        domain.push_back({"theft_news_argument", std::vector(3, ScriptKind::String), ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); require(news && request.completed->type == 1, "Theft news is undeclared");
                const auto &field = string(a[0]), &key = string(a[1]), &value = string(a[2]);
                require(field == "headline" || field == "details", "Invalid theft news field");
                auto &recipe = std::get<SessionText>(field == "headline" ? news->headline : *news->details);
                argument(recipe, key);
                require(value.size() <= 32768 && value.find('\0') == value.npos, "Invalid theft news argument");
                recipe.arguments.emplace(key, value); return {};
            }});
        domain.push_back({"completed_target", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue { return std::int64_t(incidentIndex() + 1); }});
    }
    if (transferHosts)
        transferHosts->addBindings(domain);
    const auto factory = [&](const char *name, auto create) {
        domain.push_back({name, {ScriptKind::Integer}, ScriptKind::Integer,
        [&,create](std::span<const ScriptValue> a) -> ScriptValue {
            try {
                const auto owner = company(a[0]).name;
                require(request.worldSource, "Computer creation resources are unavailable");
                auto captured = candidate; captured.randomSeed = random.state();
                auto result = create(content, captured, owner, *request.worldSource, cancellation);
                candidate.hosts = std::move(result.state.hosts);
                candidate.companyWorld = std::move(result.state.companyWorld);
                candidate.financial = std::move(result.state.financial);
                random = SessionRandom(result.state.randomSeed);
                const auto &computers = candidate.companyWorld->computers;
                const auto found = std::ranges::find(computers, result.address, &SessionComputer::address);
                require(found != computers.end(), "Computer creation returned an unavailable computer");
                return std::int64_t(found - computers.begin() + 1);
            } catch (...) { childFailure = std::current_exception(); throw; }
        }});
    };
    if (!incident && targetCreation) factory("internal_services", prepareInternalServices);
    if (!incident && removeComputer) {
        factory("central_mainframe", prepareCentralMainframe);
        domain.push_back({"remove_computer_offer",
            {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
             ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String,
             ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &employer = company(a[0]);
                const auto &target = computer(a[1]);
                require(board.offers.size() < 256 && board.nextMissionId <= UINT32_MAX,
                        "Generated offer capacity or identity exhausted");
                const auto date = std::get<std::int64_t>(a[6]);
                require(date > 0 && date <= UINT32_MAX, "Generated offer date is out of range");
                const auto id = static_cast<std::uint32_t>(board.nextMissionId);
                auto details = text(a[10]);
                details.arguments = {{"contact", employer.mailbox}};
                SessionMission mission{id, 8, static_cast<std::uint32_t>(integer(a[2], 0, 65535)), integer(a[3]),
                    text(a[7]), text(a[8]), std::move(details), employer.mailbox, target.address, target.address,
                    {}, {target.address}};
                board.offers.push_back({std::move(mission), static_cast<std::uint32_t>(date), text(a[9]),
                    integer(a[4], 0, 65535), integer(a[5], -1, 65535)});
                ++board.nextMissionId;
                return std::int64_t(id);
            }});
    }
    if (!incident && removeUser) {
        const auto personAt = [&](const ScriptValue &index) -> const SessionActorReference & {
            active();
            require(candidate.actorWorld && !people.empty(), "Person order is unavailable");
            return candidate.actorWorld->order[people[integer(index, 1, static_cast<std::int32_t>(people.size())) - 1]];
        };
        domain.push_back({"person_count", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue {
                active();
                if (candidate.actorWorld && candidate.npcWorld && people.size() != candidate.actorWorld->order.size())
                    people = targetOrder(candidate.actorWorld->order, [&](const auto &actor) {
                        return candidate.actorFacts(actor)->name;
                    });
                return std::int64_t(people.size());
            }});
        domain.push_back({"person_name", {ScriptKind::Integer}, ScriptKind::String,
            [&,personAt](std::span<const ScriptValue> a) -> ScriptValue {
                return std::string(candidate.actorFacts(personAt(a[0]))->name);
            }});
        domain.push_back({"person_targetable", {ScriptKind::Integer}, ScriptKind::Boolean,
            [&,personAt](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &actor = personAt(a[0]);
                if (const auto *person = std::get_if<PersonActor>(&actor))
                    return candidate.findPerson(person->person)->targetable;
                if (const auto *mailbox = std::get_if<MailboxActor>(&actor))
                    return std::ranges::find(candidate.companyWorld->companies, mailbox->company,
                        &SessionCompany::name)->mailboxTargetable;
                return false;
            }});
        domain.push_back({"person_status", {ScriptKind::Integer}, ScriptKind::Integer,
            [&,personAt](std::span<const ScriptValue> a) -> ScriptValue {
                const auto status = candidate.actorFacts(personAt(a[0]))->status;
                require(status.has_value(), "Mission generation person status is unavailable");
                return std::int64_t(*status);
            }});
        domain.push_back({"create_person", {}, ScriptKind::String,
            [&](std::span<const ScriptValue>) -> ScriptValue {
                active();
                try {
                    require(request.worldSource, "Person creation resources are unavailable");
                    candidate.randomSeed = random.state();
                    auto created = preparePersonCreation(content, candidate, *request.worldSource, PersonKind::Ordinary, cancellation);
                    // The factory retains the engaged mission board and every prior offer.
                    candidate = std::move(created.state);
                    people.clear();
                    random = SessionRandom(candidate.randomSeed);
                    return candidate.findPerson(created.person)->name;
                } catch (...) { childFailure = std::current_exception(); throw; }
            }});
        domain.push_back({"remove_user_offer",
            {ScriptKind::Integer, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
             ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String,
             ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &employer = company(a[0]);
                const auto &person = string(a[1]);
                require(person != "PLAYER" && person.size() <= 63 && candidate.findActor(person), "Invalid removal target");
                require(board.offers.size() < 256 && board.nextMissionId <= UINT32_MAX,
                        "Generated offer capacity or identity exhausted");
                const auto date = std::get<std::int64_t>(a[6]);
                require(date > 0 && date <= UINT32_MAX, "Generated offer date is out of range");
                const auto id = static_cast<std::uint32_t>(board.nextMissionId);
                auto details = text(a[10]);
                details.arguments.emplace("contact", employer.mailbox);
                SessionMission mission{id, 10, static_cast<std::uint32_t>(integer(a[2], 0, 65535)), integer(a[3]),
                    text(a[7]), text(a[8]), std::move(details), employer.mailbox, {}, person, {}, {}, 0, {}};
                board.offers.push_back({std::move(mission), static_cast<std::uint32_t>(date), text(a[9]),
                    integer(a[4], 0, 65535), integer(a[5], -1, 65535)});
                ++board.nextMissionId;
                return std::int64_t(id);
            }});
    }
    std::optional<std::size_t> indexedCompanyCount;
    const auto refreshCompanyIndex = [&] {
        active();
        require(candidate.companyWorld.has_value(), "Unknown company world");
        const auto &companies = candidate.companyWorld->companies;
        if (indexedCompanyCount == companies.size()) return;

        companyOrder = targetOrder(companies, &SessionCompany::nativeName);
        if (nativeCompanyIndex) {
            // Equal tree keys occupy separate slots and resolve to the first registration.
            std::map<std::string_view, std::size_t> firstByName;
            for (std::size_t i = 0; i < companies.size(); ++i)
                firstByName.try_emplace(companies[i].nativeName(), i);
            for (auto &position : companyOrder)
                position = firstByName.at(companies[position].nativeName());
        }
        indexedCompanyCount = companies.size();
    };
    if (!incident && indexedCompanies)
        domain.push_back({"company_index", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                refreshCompanyIndex();
                const auto position = integer(a[0], 1, static_cast<std::int32_t>(companyOrder.size()));
                const auto result = std::int32_t(companyOrder[position - 1] + 1);
                observe("company_index", position, std::int32_t(companyOrder.size()), result);
                return std::int64_t(result);
            }});
    if (!incident && nativeCompanyIndex)
        domain.push_back({"company_index_count", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue {
                active();
                if (!candidate.companyWorld) return std::int64_t(0);
                refreshCompanyIndex();
                return std::int64_t(companyOrder.size());
            }});
    if (!incident && financialTargets)
        domain.push_back({"financial_world_known", {}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue>) -> ScriptValue { active(); return candidate.financial.has_value(); }});
    if (!incident && frameUser) {
        factory("public_bank", preparePublicBank);
        domain.push_back({"computer_index", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active();
                require(candidate.companyWorld.has_value(), "Unknown computer index");
                const auto &computers = candidate.companyWorld->computers;
                if (computerOrder.size() != computers.size())
                    computerOrder = targetOrder(computers, [](const SessionComputer &entry) -> std::string_view {
                        return entry.name;
                    });
                const auto position = integer(a[0], 1, std::int32_t(computerOrder.size()));
                const auto result = std::int32_t(computerOrder[position - 1] + 1);
                observe("computer_index", position, std::int32_t(computerOrder.size()), result);
                return std::int64_t(result);
            }});
        const auto residence = [&](const ScriptValue &name) -> std::string {
            active();
            const auto &person = string(name);
            const auto actor = candidate.findActor(person);
            require(person != "PLAYER" && person.size() <= 63 && actor, "Invalid framing target");
            const auto local = candidate.actorFacts(*actor)->localHost;
            return local && candidate.findHost(*local) ? std::string(*local) : std::string{};
        };
        domain.push_back({"person_local_host", {ScriptKind::String}, ScriptKind::String,
            [residence](std::span<const ScriptValue> a) -> ScriptValue { return residence(a[0]); }});
        domain.push_back({"frame_user_offer",
            {ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
             ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String,
             ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Integer,
            [&,residence](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &employer = company(a[0]);
                auto local = residence(a[1]);
                require(!local.empty(), "Framing target has no captured local computer");
                const auto crime = parseFrameUserCrime(string(a[2]));
                const bool noSite = integer(a[3], 0) == 0;
                require(crime && (noSite == (*crime == FrameUserCrime::Hacking)), "Invalid framing crime or site");
                std::string site;
                if (!noSite) {
                    const auto &host = computer(a[3]);
                    const auto mask = *crime == FrameUserCrime::Financial ? 8 : 2;
                    require((host.security.type & mask) != 0, "Invalid framing computer type");
                    site = host.address;
                }
                require(board.offers.size() < 256 && board.nextMissionId <= UINT32_MAX,
                        "Generated offer capacity or identity exhausted");
                const auto date = std::get<std::int64_t>(a[8]);
                require(date > 0 && date <= UINT32_MAX, "Generated offer date is out of range");
                const auto id = static_cast<std::uint32_t>(board.nextMissionId);
                auto details = text(a[12]);
                details.arguments.emplace("contact", employer.mailbox);
                SessionMission mission{id, 5, static_cast<std::uint32_t>(integer(a[4], 0, 65535)), integer(a[5]),
                    text(a[9]), text(a[10]), std::move(details), employer.mailbox, site, string(a[1]), {}, {std::move(local)}, 0, {}};
                if (!site.empty()) mission.links.push_back(std::move(site));
                mission.frameUserCrime = crime;
                board.offers.push_back({std::move(mission), static_cast<std::uint32_t>(date), text(a[11]),
                    integer(a[6], 0, 65535), integer(a[7], -1, 65535)});
                ++board.nextMissionId;
                return std::int64_t(id);
            }});
    }
    if (!incident && accountChange) {
        domain.push_back({"financial_balance", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto value = candidate.financialAccount({computer(a[0]).address, integer(a[1])});
                require(value.has_value(), "Unknown generation financial account");
                return std::int64_t(value->balance);
            }});
        domain.push_back({"account_change_offer",
            {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
             ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
             ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String,
             ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &employer = company(a[0]);
                const auto &source = computer(a[1]);
                const auto &destination = computer(a[3]);
                const FinancialAccountReference from{source.address, integer(a[2])};
                const FinancialAccountReference to{destination.address, integer(a[4])};
                const auto sourceAccount = candidate.financialAccount(from);
                const auto destinationAccount = candidate.financialAccount(to);
                require(sourceAccount && destinationAccount, "Unknown account-change financial account");
                require(board.offers.size() < 256 && board.nextMissionId <= UINT32_MAX,
                        "Generated offer capacity or identity exhausted");
                const auto date = std::get<std::int64_t>(a[10]);
                require(date > 0 && date <= UINT32_MAX, "Generated offer date is out of range");
                const auto id = static_cast<std::uint32_t>(board.nextMissionId);
                auto details = text(a[14]);
                details.arguments = {{"contact", employer.mailbox}};
                SessionMission mission{id, 7, static_cast<std::uint32_t>(integer(a[6], 0, 65535)), integer(a[7]),
                    text(a[11]), text(a[12]), std::move(details), employer.mailbox, source.address, {}, {}, {source.address}};
                mission.accountChange = AccountChangeObjective{from, to, integer(a[5]),
                    sourceAccount->balance, destinationAccount->balance};
                board.offers.push_back({std::move(mission), static_cast<std::uint32_t>(date), text(a[13]),
                    integer(a[8], 0, 65535), integer(a[9], -1, 65535)});
                ++board.nextMissionId;
                return std::int64_t(id);
            }});
    }
    const CompanyWorldSource emptySource;
    const auto allFiles = [&](const char *name, AllFileGenerationKind kind) {
        domain.push_back({name, {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [&,kind](std::span<const ScriptValue> a) -> ScriptValue {
                try {
                    const bool theft = kind == AllFileGenerationKind::Theft;
                    const auto target = theft ? allTheftGenerationTarget : allDeletionGenerationTarget;
                    const AllFileGenerationInput input{company(a[0]).name, computer(a[1]).address, initial, kind};
                    HE_DEBUG(3, Debug::Component::Mission,
                        "ALL %s generation candidate target=%s provider=%s bank=%s resources=%s hosts=%zu computers=%zu",
                        theft ? "theft" : "deletion", input.source.c_str(), content.behavior(target).provider.c_str(),
                        candidate.findHost(input.source)->files ? "known" : "unavailable",
                        request.worldSource ? "supplied" : "unavailable", candidate.hosts.size(), candidate.companyWorld->computers.size());
                    require(!theft || request.worldSource, "ALL theft generation resources are unavailable");
                    auto captured = candidate; captured.randomSeed = random.state();
                    auto result = prepareAllFileGeneration(content, captured, input,
                        request.worldSource ? *request.worldSource : emptySource, cancellation);
                    candidate.hosts = std::move(result.hosts);
                    candidate.companyWorld = std::move(result.companyWorld);
                    board = std::move(*result.missionBoard);
                    random = SessionRandom(result.randomSeed);
                    return {};
                } catch (...) { childFailure = std::current_exception(); throw; }
            }});
    };
    if (!incident) {
        allFiles("all_theft", AllFileGenerationKind::Theft);
        if (allDeletion) allFiles("all_deletion", AllFileGenerationKind::Deletion);
    }
    hosts.insert(hosts.end(), std::make_move_iterator(domain.begin()), std::make_move_iterator(domain.end()));
    auto instance = content.activate(targetBehavior, std::move(hosts), cancellation);
    math.begin();
    invoking = true;
    const std::array<ScriptValue, 2> arguments{std::int64_t(candidate.date), std::int64_t(candidate.uplinkRating)};
    try {
        if (incident) {
            const std::array<ScriptValue, 2> fileArgs{arguments[0], std::string(request.hacker)};
            const std::array<ScriptValue, 3> args = (hacked || lanCaught)
                ? std::array<ScriptValue, 3>{arguments[0], std::int64_t(request.computer + 1), std::string(request.hacker)}
                : std::array<ScriptValue, 3>{arguments[0], std::string(request.hacker), request.initial};
            const auto result = std::get<std::string>(completed
                ? instance->invoke("file_completed", fileArgs, cancellation)
                : instance->invoke(lanCaught ? "lan_caught" : hacked ? "computer_hacked" : "money_transferred", args, cancellation));
            require(!lanCaught || result == "created", "LAN pursuit requires a trace investigation");
            constexpr std::array outcomes{"created", "trace-action", "chance", "duplicate", "declined"};
            const auto found = std::ranges::find(outcomes, result);
            require(found != outcomes.end(), "Invalid investigation admission outcome");
            require((!transferred && !completed) || result == "created" || result == "chance" || result == "declined",
                    "Invalid completion investigation outcome");
            admission.outcome = TraceAdmissionOutcome(found - outcomes.begin());
            if (admission.outcome == TraceAdmissionOutcome::Created) {
                const auto offer = std::ranges::find(board.offers, firstGeneratedId,
                    [](const auto &o) { return std::uint64_t(o.mission.id); });
                require(board.nextMissionId == firstGeneratedId + 1 && offer != board.offers.end() &&
                    offer->mission.type == 6 && offer->mission.traceHacker == request.hacker &&
                    offer->mission.target == candidate.companyWorld->computers[incidentIndex()].address,
                    "Created investigation has no matching pending mission");
                admission.mission = offer->mission.id;
            } else require(board.nextMissionId == firstGeneratedId, "Rejected investigation created a mission");
        } else if (starter) {
            const bool deletion = request.operation == GenerationOperation::StarterDeletion;
            const std::array<ScriptValue, 2> args{arguments[0], deletion};
            instance->invoke("starter", args, cancellation);
            if (board.nextMissionId != firstGeneratedId) {
                const auto offer = std::ranges::find(board.offers, firstGeneratedId,
                    [](const auto &entry) { return std::uint64_t(entry.mission.id); });
                require(board.nextMissionId == firstGeneratedId + 1 && offer != board.offers.end() &&
                    offer->mission.type == (deletion ? 2u : 1u), "Invalid starter mission offer");
            }
        } else if (initial) instance->invoke("initialize", arguments, cancellation);
        else {
            const std::array<ScriptValue, 3> live{arguments[0], arguments[1],
                candidate.connected ? candidate.route.back() : std::string{}};
            instance->invoke("generate", live, cancellation);
        }
    } catch (...) {
        if (childFailure) std::rethrow_exception(childFailure);
        throw;
    }
    if (childFailure) std::rethrow_exception(childFailure);
    invoking = false;
    math.end();
    stopped();
    candidate.randomSeed = random.state();
    if (news) {
        candidate.news->insert(candidate.news->begin(), std::move(*news));
        admission.newsPublished = true;
    }
    stopped();
    HE_DEBUG(2, Debug::Component::Mission, "Mission generation candidate offers=%zu provider=%s",
             board.offers.size(), instance->provider().c_str());
    admission.randomSeed = candidate.randomSeed;
    return admission;
}
static void validateGenerationProvider(const ResolvedBehavior &selected) {
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *key, std::vector<ScriptKind> args, ScriptKind result) {
        const auto found = exports.find(key);
        return found != exports.end() && found->second.arguments == args && found->second.result == result;
    };
    require(missionGenerationVersion(selected.requirements) != 0 &&
            !selected.declaration.stateSchema &&
            exports.size() == 6 && matches("initialize", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil) &&
            matches("generate", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil) &&
            matches("next_deadline", {ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Integer) &&
            matches("computer_hacked", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String}, ScriptKind::String) &&
            matches("money_transferred", {ScriptKind::Integer, ScriptKind::String, ScriptKind::Boolean}, ScriptKind::String) &&
            matches("file_completed", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::String),
            "Invalid mission-generation-v15 through v25 provider");
}

static void prepareOfferCandidate(const ContentSet &content, SessionState &candidate,
                                  const GenerationRequest &request, const ScriptCancellation &cancellation) {
    candidate.validate(content);
    (void)runOffers(content, candidate, request, cancellation);
}

MissionGeneration::MissionGeneration(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(missionGenerationTarget);
    validateGenerationProvider(selected);
    _provider = selected.provider;
}
bool MissionGeneration::checkActive() {
    if (_cancellation && _cancellation->load()) cancel();
    return !_failed;
}
SessionState MissionGeneration::generate(const SessionState &state, bool initial, const CompanyWorldSource *source) {
    auto candidate = state;
    prepareOffers(candidate, initial, source, {});
    captureOfferContacts(candidate, missionContactFactsTarget);
    return candidate;
}
SessionState MissionGeneration::observeInitialOffers(const SessionState &state, const CompanyWorldSource *source,
                                                      std::vector<MissionGenerationObservation> &observations) {
    observations.clear();
    std::vector<MissionGenerationObservation> staged;
    auto candidate = state;
    prepareOffers(candidate, true, source, {}, &staged);
    captureOfferContacts(candidate, missionContactFactsTarget);
    observations = std::move(staged);
    return candidate;
}
void MissionGeneration::prepareOffers(SessionState &candidate, bool initial, const CompanyWorldSource *source,
                                      std::span<const SecuritySystemState> connectedSystems,
                                      std::vector<MissionGenerationObservation> *observations,
                                      std::string_view target) {
    require(checkActive(), "Mission generation is inactive");
    std::string provider = _provider;
    try {
        if (target != missionGenerationTarget) {
            const auto selected = _content->behavior(target);
            provider = selected.provider;
            validateGenerationProvider(selected);
        }
        prepareOfferCandidate(*_content, candidate,
            {.operation = initial ? GenerationOperation::Initialize : GenerationOperation::Generate,
             .worldSource = source, .connectedSystems = connectedSystems, .observations = observations,
             .target = target}, _cancellation);
    } catch (const ScriptError &error) {
        cancel();
        throw ScriptError(error.reason, "Mission generation failed: " + provider);
    } catch (...) {
        cancel();
        throw std::runtime_error("Mission generation failed: " + provider);
    }
}

void MissionGeneration::captureOfferContacts(SessionState &candidate, std::string_view target) {
    require(checkActive(), "Mission generation is inactive");
    try {
        candidate = prepareMissionContactFacts(*_content, std::move(candidate), _cancellation, target);
    } catch (const ScriptError &error) {
        cancel();
        throw ScriptError(error.reason, "Mission generation failed: " + _provider);
    } catch (...) {
        cancel();
        throw std::runtime_error("Mission generation failed: " + _provider);
    }
}
SessionState MissionGeneration::starter(const SessionState &state, bool deletion, const CompanyWorldSource &source) {
    require(checkActive(), "Mission generation is inactive");
    state.validate(*_content);
    auto candidate = state;
    (void)runOffers(*_content, candidate, {.operation = deletion ? GenerationOperation::StarterDeletion :
        GenerationOperation::StarterTheft, .worldSource = &source}, _cancellation);
    return prepareMissionContactFacts(*_content, std::move(candidate), _cancellation);
}
TraceAdmissionCandidate MissionGeneration::computerHacked(const SessionState &state, std::string_view address,
    const AccessLog &incident, const MissionGenerationSource &source) {
    try {
        state.validate(*_content);
        auto candidate = state;
        const auto result = prepareComputerHack(candidate, address, incident, source);
        candidate.validate(*_content);
        return {std::move(candidate), result};
    } catch (const ScriptError &error) {
        cancel(); throw ScriptError(error.reason,"Investigation admission failed: " + _provider);
    } catch (...) {
        cancel(); throw std::runtime_error("Investigation admission failed: " + _provider);
    }
}
TraceAdmissionResult MissionGeneration::prepareComputerHack(SessionState &candidate, std::string_view address,
    const AccessLog &incident, const MissionGenerationSource &source) {
    require(checkActive(), "Mission generation is inactive");
    try {
        require(candidate.companyWorld.has_value(), "Investigation computer world is unavailable");
        const auto &computers = candidate.companyWorld->computers;
        const auto found = std::ranges::find(computers, address, &SessionComputer::address);
        require(found != computers.end(), "Investigation target is unavailable");
        incident.validate();
        return runOffers(*_content, candidate, {GenerationOperation::ComputerHacked,
            std::size_t(found - computers.begin()), incident.owner, &source, nullptr, false, &incident}, _cancellation);
    } catch (const ScriptError &error) {
        cancel(); throw ScriptError(error.reason, "Investigation admission failed: " + _content->behavior(missionGenerationTarget).provider);
    } catch (...) {
        cancel(); throw std::runtime_error("Investigation admission failed: " + _content->behavior(missionGenerationTarget).provider);
    }
}
TraceAdmissionCandidate MissionGeneration::playerMoneyTransferred(const SessionState &state,
    const MoneyTransferInvestigation &request, bool initial) {
    return moneyTransferred(state, request, {}, initial);
}
TraceAdmissionCandidate MissionGeneration::fileCompleted(const SessionState &state, const SessionMission &mission,
    std::optional<PersonId> person, const MissionGenerationSource &source) {
    try {
        state.validate(*_content);
        require(checkActive() && mission.id && ((mission.type == 2 && !mission.allFileTheft) || (mission.type == 1 && mission.allFileTheft)) &&
                mission.data == "ALL",
                "Unsupported or inactive completed-file investigation");
        if (mission.allFileTheft) mission.allFileTheft->validate();
        std::string hacker = "PLAYER";
        if (person) {
            require(*person && state.population, "File completion actor is unavailable");
            const auto found = std::ranges::find(state.population->people, *person, &SessionPerson::id);
            require(found != state.population->people.end(), "File completion actor is unavailable");
            hacker = found->name;
        }
        auto candidate = state;
        AccessLog{1, {}, hacker}.validate();
        const auto result = runOffers(*_content, candidate, {GenerationOperation::FileCompleted, 0, hacker, &source,
            nullptr, false, nullptr, &mission}, _cancellation);
        candidate.validate(*_content);
        return {std::move(candidate), result};
    } catch (const ScriptError &error) {
        cancel(); throw ScriptError(error.reason, "Completed-file investigation failed: " + _provider);
    } catch (...) { cancel(); throw std::runtime_error("Completed-file investigation failed: " + _provider); }
}
TraceAdmissionCandidate MissionGeneration::lanCaught(const SessionState &state, std::string_view address) {
    require(checkActive() && state.companyWorld, "LAN investigation requires a canonical world");
    const auto &computers = state.companyWorld->computers;
    const auto found = std::ranges::find(computers, address, &SessionComputer::address);
    require(found != computers.end() && found->layout == ComputerLayout::LanRouter,
            "LAN investigation target is unavailable");
    auto candidate = state;
    const auto result = runOffers(*_content, candidate,
        {GenerationOperation::LanCaught, std::size_t(found - computers.begin()), "PLAYER"}, _cancellation);
    candidate.validate(*_content);
    return {std::move(candidate), result};
}
TraceAdmissionCandidate MissionGeneration::npcMoneyTransferred(const SessionState &state,
    const MoneyTransferInvestigation &request, PersonId hacker, bool initial) {
    return moneyTransferred(state, request, hacker, initial);
}
TraceAdmissionCandidate MissionGeneration::moneyTransferred(const SessionState &state,
    const MoneyTransferInvestigation &request, std::optional<PersonId> person, bool initial) {
    require(checkActive(), "Mission generation is inactive");
    try {
        state.validate(*_content);
        require(state.missionBoard.has_value(), "Money-transfer investigation board is unavailable");
        std::string hacker = "PLAYER";
        if (person) {
            require(*person && state.population, "Money-transfer culprit is unavailable");
            const auto found = std::ranges::find(state.population->people, *person, &SessionPerson::id);
            require(found != state.population->people.end(), "Money-transfer culprit is unavailable");
            hacker = found->name;
        }
        auto candidate = state;
        const auto result = runOffers(*_content, candidate,
            {GenerationOperation::MoneyTransferred, 0, hacker, nullptr, &request, initial}, _cancellation);
        candidate.validate(*_content);
        auto checked = candidate;
        checked.randomSeed = state.randomSeed;
        if (result.outcome == TraceAdmissionOutcome::Created) {
            auto &offers = checked.missionBoard->offers;
            const auto found = std::ranges::find(offers, result.mission, [](const auto &offer) { return offer.mission.id; });
            require(found != offers.end() && found->mission.traceReceiver &&
                found->mission.codes.size() == 1 && found->mission.codes.front().address == request.source.bank,
                "Money-transfer investigation requires the captured receiver and source-account grant");
            const auto *computer = state.findComputer(request.source.bank);
            const auto *password = computer ? passwordForAccount(*computer,request.source.number) : nullptr;
            require(password && found->mission.codes.front().value == userIdAccessCode(std::to_string(request.source.number), *password),
                    "Money-transfer investigation changed the source-account grant");
            offers.erase(found);
            checked.missionBoard->nextMissionId = state.missionBoard->nextMissionId;
        }
        require(checked.sameWorld(state), "Money-transfer investigation changed facts outside its offer and RNG");
        return {std::move(candidate), result};
    } catch (const ScriptError &error) {
        cancel(); throw ScriptError(error.reason, "Money-transfer investigation failed: " + _provider);
    } catch (...) {
        cancel(); throw std::runtime_error("Money-transfer investigation failed: " + _provider);
    }
}
ScriptValue MissionGeneration::prepareOfferEvent(MissionOfferEvent world, std::string_view target) {
    require(!std::exchange(world.started, true), "Duplicate mission generation preparation");
    const auto people = world.candidate.population ? world.candidate.population->people.size() : 0;
    prepareOffers(world.candidate, false, &world.source, world.connectedSystems, nullptr, target);
    world.peopleBefore = people;
    return {};
}

ScriptValue MissionGeneration::completeOfferEvent(MissionOfferEvent world, std::string_view target) {
    require(world.peopleBefore.has_value(), "Mission generation requires a prepared attempt");
    captureOfferContacts(world.candidate, target);
    world.generated = true;
    world.npcBorn |= world.candidate.population && world.candidate.population->people.size() > *world.peopleBefore;
    world.peopleBefore.reset();
    return {};
}

ScriptValue MissionGeneration::applyOfferEvent(MissionOfferEvent world, std::string_view generation,
                                               std::string_view contacts) {
    require(!world.started, "Duplicate mission generation preparation");
    invokeCheckedPackEffect(*_content, "hacker-elite:missions.offer-generation-legacy-flow",
                            "legacy-mission-offer-flow-v1", {
        {"prepare_mission_offers", {}, ScriptKind::Nil,
            [this, world, generation](auto) { return prepareOfferEvent(world, generation); }},
        {"capture_offer_contacts", {}, ScriptKind::Nil,
            [this, world, contacts](auto) { return completeOfferEvent(world, contacts); }},
    }, _cancellation, {}, "Mission offer generation effects failed");
    require(world.started && !world.peopleBefore, "Incomplete legacy mission generation");
    return {};
}

const LegacyMissionOfferRules &MissionGeneration::legacyOfferRules(MissionOfferEvent world) {
    require(checkActive(), "Mission generation is inactive");
    if (!world.legacyRules) {
        std::array<std::string, 2> selected;
        try {
            selectPackPolicyTargets(*_content, "hacker-elite:missions.offer-compatibility-rules",
                                    "offer-compatibility-rules-v1", selected, _cancellation);
        } catch (...) {
            cancel();
            throw;
        }
        world.legacyRules.emplace(std::move(selected[0]), std::move(selected[1]));
    }
    return *world.legacyRules;
}

bool MissionGeneration::bindOfferEvent(std::vector<ScriptHostFunction> &actions, const WorldEvent &event,
                                       const ResolvedBehavior &handler, bool effectRegistered, MissionOfferEvent world) {
    using enum ScriptKind;
    if (handler.requirements.contains("pack-mission-offer-effects-v3") && !effectRegistered) return false;
    if (handler.requirements.contains("pack-mission-offer-effects-v2")) {
        actions.push_back(packRuleOperation("prepare_mission_offers", Nil, event.pack->owner, handler,
            "Unavailable offer generation provider",
            [this, world](std::string_view target) { return prepareOfferEvent(world, target); }));
        actions.push_back(packRuleOperation("capture_offer_contacts", Nil, event.pack->owner, handler,
            "Unavailable offer Contact provider",
            [this, world](std::string_view target) { return completeOfferEvent(world, target); }));
        return true;
    }
    if (!handler.requirements.contains("pack-mission-offer-effects-v1")) return false;

    actions.push_back(packRuleOperation("apply_mission_offer_generation", Nil, event.pack->owner, handler,
        "Unavailable offer generation provider",
        [this, world](std::string_view target) {
            return applyOfferEvent(world, target, legacyOfferRules(world).contacts);
        }));
    return true;
}

void MissionGeneration::bindLegacyOfferEvent(std::vector<ScriptHostFunction> &actions, MissionOfferEvent world,
                                             std::optional<std::uint32_t> originalDate) {
    bindLegacyRecurringEvent(actions,
        {"generate_mission_offer", "mission_generation_deadline",
         [this, world] {
             const auto &rules = legacyOfferRules(world);
             applyOfferEvent(world, rules.generation, rules.contacts);
         },
         [world] { return world.started; },
         [this, world](auto date) { return nextDeadline(date, false, legacyOfferRules(world).generation); }},
        originalDate);
}

void MissionGeneration::bindLegacyOfferEffects(std::vector<ScriptHostFunction> &actions, MissionOfferEvent world) {
    actions.push_back({"prepare_mission_generation", {}, ScriptKind::Nil, [this, world](auto) {
        return prepareOfferEvent(world, legacyOfferRules(world).generation);
    }});
    actions.push_back({"complete_mission_generation", {}, ScriptKind::Nil, [this, world](auto) {
        return completeOfferEvent(world, legacyOfferRules(world).contacts);
    }});
}

std::uint32_t MissionGeneration::nextDeadline(std::uint32_t date, bool initial, std::string_view target) {
    require(checkActive(), "Mission generation is inactive");
    auto provider = _provider;
    try {
        if (target != missionGenerationTarget) {
            const auto selected = _content->behavior(target);
            provider = selected.provider;
            validateGenerationProvider(selected);
        }
        auto instance = _content->activate(target, {}, _cancellation);
        const std::array<ScriptValue, 2> args{std::int64_t(date), initial};
        const auto result = std::get<std::int64_t>(instance->invoke("next_deadline", args, _cancellation));
        require(checkActive() && result > 0 && result <= UINT32_MAX && (initial ? result >= date : result > date),
                "Invalid mission generation deadline");
        return static_cast<std::uint32_t>(result);
    } catch (const ScriptError &error) {
        cancel();
        throw ScriptError(error.reason, "Mission generation deadline failed: " + provider);
    } catch (...) {
        cancel();
        throw std::runtime_error("Mission generation deadline failed: " + provider);
    }
}
SessionState prepareInitialMissionOffers(const ContentSet &content, const SessionState &state,
                                        InitialMissionOfferRules rules, const ScriptCancellation &cancellation,
                                        const CompanyWorldSource *source) {
    const auto selected = content.behavior(rules.generation);
    validateGenerationProvider(selected);
    auto candidate = state;
    prepareOfferCandidate(content, candidate,
        {.operation = GenerationOperation::Initialize, .worldSource = source, .target = rules.generation}, cancellation);
    return prepareMissionContactFacts(content, std::move(candidate), cancellation, rules.contacts);
}
SessionState prepareInitialMissionOffers(const ContentSet &content, const SessionState &state,
                                        ScriptCancellation cancellation, const CompanyWorldSource *source) {
    return MissionGeneration(content, std::move(cancellation)).generate(state, true, source);
}
} // namespace HackerElite
