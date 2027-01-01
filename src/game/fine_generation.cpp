// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/fine_generation.h"
#include "game/game_date_text.h"
#include "game/session_random.h"
#include "i18n/utf8.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid fine generation contract or scope");
}
std::int32_t integer(const ScriptValue &value, std::int32_t low = INT32_MIN, std::int32_t high = INT32_MAX) {
    const auto number = std::get<std::int64_t>(value);
    require(number >= low && number <= high); return std::int32_t(number);
}
std::uint32_t date(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    require(number > 0 && number <= UINT32_MAX); return std::uint32_t(number);
}
const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }
struct FineDateRecipe {
    std::string key;
    bool namedMonth;
};
std::string formatDueDate(const ContentSet &content, std::uint32_t due, const std::optional<FineDateRecipe> &recipe) {
    const auto gameDate = GameDate(due);
    if (!recipe) return formatGameDate(content.catalogs(), "en", gameDate).longText.message.text;

    const auto fields = gameDate.fields();
    std::optional<CatalogSelection> month;
    if (recipe->namedMonth) month = formatGameMonth(content.catalogs(), "en", fields.month);
    const auto args = gameDateArguments(fields, month ? std::optional<std::string_view>(month->message.text)
                                                     : std::nullopt);
    return content.format(fineGenerationTarget, "en", recipe->key, args).message.text;
}
}
GeneratedFine generateFine(const ContentSet &content, const SessionState &state,
        const FineGenerationRequest &request, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Fine generation cancelled");
    };
    stopped(); state.validate(content);
    const auto actor = state.actorFacts(request.payer);
    require(actor && state.companyWorld && state.missionBoard && request.dueDate &&
        state.missionBoard->nextMissionId <= UINT32_MAX);
    const auto employer = std::ranges::find(state.companyWorld->companies, request.company, &SessionCompany::name);
    require(employer != state.companyWorld->companies.end());
    const auto offence = formatSessionText(content, "en", request.offence);
    const auto selected = content.behavior(fineGenerationTarget);
    const auto entry = selected.declaration.exports.find("generate");
    require(selected.requirements.contains("fine-mission-v2") && !selected.declaration.stateSchema &&
        selected.declaration.exports.size() == 1 && entry != selected.declaration.exports.end() &&
        entry->second.arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String} &&
        entry->second.result == ScriptKind::Nil);
    SessionRandom random(state.randomSeed);
    std::optional<SessionMission> generated;
    std::optional<FineDateRecipe> dateRecipe;
    bool running = false;
    const auto active = [&] { stopped(); require(running); };
    const auto computer = [&](const ScriptValue &value) -> const SessionComputer & {
        active(); const auto &values = state.companyWorld->computers;
        return values[integer(value, 1, std::int32_t(values.size())) - 1];
    };
    const auto bank = [&](const ScriptValue &value) -> const FinancialBank & {
        const auto *found = state.findFinancialBank(computer(value).address);
        require(found); return *found;
    };
    std::vector<ScriptHostFunction> hosts{
        {"computer_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(state.companyWorld->computers.size());
        }},
        {"computer_compare", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                return std::int64_t(computer(a[0]).name.compare(computer(a[1]).name));
            }},
        {"computer_type", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(computer(a[0]).security.type); }},
        {"computer_owner", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return std::string(state.nativeCompanyName(computer(a[0]).company)); }},
        {"computer_running", {ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return computer(a[0]).running; }},
        {"computer_targetable", {ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return state.findHost(computer(a[0]).address)->targetable.value(); }},
        {"account_count", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(bank(a[0]).entries().size()); }},
        {"company_name", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::string(employer->nativeName());
        }},
        {"player_name", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return state.profile.registration.name;
        }},
        {"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); return std::int64_t(random.draw(integer(a[0]), integer(a[1])));
            }},
        {"fine_due_recipe", {ScriptKind::String, ScriptKind::Boolean}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active();
                require(!generated && !dateRecipe);
                dateRecipe = FineDateRecipe{string(a[0]), std::get<bool>(a[1])};
                return {};
            }},
        {"fine", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); require(!generated);
                const auto &target = computer(a[0]); const auto &accounts = bank(a[0]).entries();
                const auto number = accounts[integer(a[1], 1, std::int32_t(accounts.size())) - 1].number;
                const auto due = date(a[3]);
                SessionMission mission;
                mission.id = std::uint32_t(state.missionBoard->nextMissionId); mission.type = 20;
                mission.difficulty = std::uint32_t(integer(a[8], 0, 65535));
                mission.payment = integer(a[6]); mission.paymentStatus = integer(a[7], -1, 2);
                mission.contact = string(a[5]); mission.target = target.address;
                mission.employer = {std::string(fineGenerationTarget), string(a[9]), {{"company", employer->name}}};
                mission.description = {std::string(fineGenerationTarget), string(a[10]), {{"amount", std::int64_t(integer(a[2]))}}};
                mission.details = {std::string(fineGenerationTarget), string(a[11]), {
                    {"offence", offence}, {"bank", target.name}, {"address", target.address},
                    {"account", std::int64_t(number)}, {"amount", std::int64_t(integer(a[2]))},
                    {"due", formatDueDate(content, due, dateRecipe)},
                    {"contact", mission.contact}}};
                mission.fine = FineObjective{{target.address, number}, string(a[4]), integer(a[2]), due, request.offence};
                mission.fine->validate();
                require(mission.contact.size() <= 127 && mission.contact.find('\0') == mission.contact.npos &&
                    validUtf8(mission.contact));
                for (const auto *text : {&mission.employer, &mission.description, &mission.details})
                    (void)formatSessionText(content, "en", *text);
                generated = std::move(mission); return {};
            }}
    };
    try {
        auto instance = content.activate(fineGenerationTarget, std::move(hosts), cancellation);
        running = true;
        const std::array<ScriptValue, 3> args{std::int64_t(request.amount), std::int64_t(request.dueDate),
            std::string(actor->name)};
        (void)instance->invoke("generate", args, cancellation);
        running = false; stopped(); require(generated.has_value());
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Fine generation failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Fine generation failed: " + selected.provider); }
    return {std::move(*generated), random.state()};
}
}
