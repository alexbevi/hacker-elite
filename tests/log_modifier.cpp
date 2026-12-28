// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/log_modifier.h"
#include "game/log_trace.h"
#include "game/log_undeleter.h"
#include "game/session_account.h"
#include <iostream>
#include <utility>

namespace {
using namespace HackerElite;

void check(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

void verifyPairedEdit(const ContentSet &content) {
    const AccessLog old{100, "40.0.0.1", "operator", 5, 1, {"50.0.0.1", std::nullopt, ""}};
    AccessLog visible{101, "40.0.0.2", "relay user", 4, 0, {std::nullopt, "", "preserve"}};
    const auto bank = AccessLogBank::restore({{old, old}, {visible, old}, {std::nullopt, old}, {}});
    const std::string source = "192.0.2.4";
    const LogModificationDraft draft{5, source + "\nignored", "60.0.0.1\nbogus"};
    LogModifierRule rule(content);

    check(!rule.commit(bank, 2, 2.0f, draft) && !rule.commit(bank, 3, 2.0f, draft) &&
              !rule.commit(bank, 4, 2.0f, draft),
          "Original-only and blank slots must not become editable");
    auto work = rule.commit(bank, 1, 1.0f, draft);
    check(work && work->remaining > 1, "Cannot prepare paired edit fixture");
    const auto remaining = work->remaining;
    const auto partial = rule.advance(bank, *work, remaining - 1, true);
    check(!partial.bank, "Partial work published an evidence candidate");
    work->remaining = partial.remaining;
    const auto finished = rule.advance(bank, *work, 1, true);

    const AccessLog amended{101, source, "relay user", 5, 0, {"60.0.0.1", "", "preserve"}};
    check(finished.bank == AccessLogBank::restore({{old, old}, {amended, amended}, {std::nullopt, old}, {}}),
          "Commit failed to replace both copies or changed another row");
    check(bank.entries()[1] == AccessLogPair{visible, old}, "Private commit changed the input bank");
    work->remaining = remaining;
    const auto burst = rule.advance(bank, *work, remaining, true);
    check(burst.bank == finished.bank, "Batched work changed the resulting bank");

    LogTraceRule trace(content);
    const std::array computers{source};
    const auto route = trace.step(*finished.bank, {"60.0.0.1", 101, 10, 2, 1}, computers);
    check(route.outcome == LogTraceOutcome::Follow && route.slot == 1 && route.next == source &&
              route.recoveries.empty(),
          "High-skill route lookup failed to follow the edited evidence");

    LogUndeleterRule recovery(content);
    const auto admitted = recovery.target(*finished.bank, {}, 1.0f, 1);
    const auto recovered = recovery.advance(*finished.bank, admitted.work, 1.0f, 61, true);
    check(recovered.restoredSlot == 1 && recovered.bank == *finished.bank,
          "Recovery resurrected pre-edit evidence");

    const std::string prefix(22, 'x');
    const auto clear = rule.commit(bank, 1, 1.0f, {0, prefix + "é", ""});
    check(clear.has_value(), "Empty edit was refused");
    const auto cleared = rule.advance(bank, *clear, clear->remaining, true);
    check(cleared.bank && cleared.bank->entries()[1].visible->data[0] == std::string{} &&
              cleared.bank->entries()[1].visible->source == prefix,
          "Commit lost an allocated empty field or kept a partial UTF-8 character");
}

void verifyInvalidTarget(const ContentSet &content) {
    for (const auto &[phase, visible] : {std::pair{LogModifierPhase::Target, false},
                                         std::pair{LogModifierPhase::Working, true}}) {
        LogModifierRule rule(content);
        bool rejected = false;
        try {
            (void)rule.admitsTarget(phase, visible);
        } catch (const std::runtime_error &) {
            rejected = true;
        }
        check(rejected, "Provider admitted a missing row or interrupted pending work");
    }
}

void verifyFailure(const ContentSet &content) {
    const AccessLog log{100, "40.0.0.1", "operator", 5, 1, {"50.0.0.1", std::nullopt, ""}};
    AccessLogBank bank;
    bank.append(log);
    LogModifierRule rule(content);
    const auto work = rule.commit(bank, 0, 1.0f, {5, "30.0.0.1", ""});
    check(work.has_value(), "Failure setup did not admit work");
    for (const bool connected : {false, true}) {
        bool rejected = false;
        try {
            (void)rule.advance(bank, *work, work->remaining, connected);
        } catch (const std::runtime_error &) {
            rejected = true;
        }
        check(rejected && bank.entries()[0] == AccessLogPair{log, log},
              "Unauthorized edit published or the failed rule was reused");
    }
}

void verifyStatement(const ContentSet &content) {
    const SessionAccountLog catalog{100, "unknown", "operator", 1, 0,
        {"hacker-elite:session.initialize", "hacker-elite:session.mail.welcome.subject", {}}};
    SessionAccountLogBank account;
    account.append(catalog);
    account.append(catalog);
    const auto captured = account.editingEvidence();
    LogModifierRule rule(content);
    const auto work = rule.commit(captured, 0, 1.0f, {1, "192.0.2.4", "edited"});
    check(work.has_value(), "Statement did not admit a catalog-backed row");
    const auto result = rule.advance(captured, *work, work->remaining, true);
    check(result.bank.has_value(), "Statement edit did not prepare paired evidence");
    const auto edited = account.applyModification(0, *result.bank);
    check(edited.editingEvidence() == *result.bank && edited.entries()[1] == account.entries()[1] &&
              std::holds_alternative<AccessLog>(*edited.entries()[0].original) &&
              std::holds_alternative<AccessLog>(*edited.entries()[0].visible),
          "Statement edit did not preserve neighboring catalog recipes");
}
} // namespace

int main(int argc, char **argv) try {
    check(argc == 5, "Expected ICU data, base, invalid replacement and admission replacement paths");
    const IcuData icu(argv[1]);
    const auto base = ContentSet::load({argv[2]}, &icu);
    verifyPairedEdit(base);
    verifyStatement(base);
    const auto denied = ContentSet::load({argv[2], argv[4]}, &icu);
    LogModifierRule rule(denied);
    check(!rule.admitsTarget(LogModifierPhase::Target, true),
          "Independent admission replacement did not override the bundled work provider");
    const auto invalid = ContentSet::load({argv[2], argv[3]}, &icu);
    LogModifierRule legacy(invalid);
    check(!legacy.shouldRetire(1), "Legacy retirement override was ignored");
    verifyInvalidTarget(invalid);
    verifyFailure(invalid);
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
