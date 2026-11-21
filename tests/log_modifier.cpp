// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/log_modifier.h"
#include "game/log_trace.h"
#include "game/log_undeleter.h"
#include "game/session_account.h"
#include <iostream>

namespace {
using namespace HackerElite;
using Outcome = LogModificationOutcome;

void check(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

void verify(const ContentSet &content, std::int32_t cost) {
    const AccessLog old{100, "40.0.0.1", "operator", 5, 1, {"50.0.0.1", std::nullopt, ""}};
    AccessLog visible{101, "40.0.0.2", "relay user", 4, 0, {std::nullopt, "", "preserve"}};
    const auto bank = AccessLogBank::restore({{old, old}, {visible, old}, {std::nullopt, old}, {}});
    const std::string source = "192.0.2.4";
    const LogModificationDraft draft{5, source + "\nignored", "60.0.0.1\nbogus"};
    LogModifierRule rule(content);

    check(!rule.commit(bank, 2, 2.0f, draft) && !rule.commit(bank, 3, 2.0f, draft) &&
              !rule.commit(bank, 4, 2.0f, draft),
          "Original-only and blank slots must not become editable");
    for (const auto version : {1.0f, 2.0f}) {
        auto work = rule.commit(bank, 1, version, draft);
        check(work && work->remaining == cost, "Commit work disagrees with the selected rule");
        const auto idle = rule.advance(bank, *work, 0, false);
        check(idle.outcome == Outcome::Idle && !idle.bank && idle.remaining == cost, "Zero CPU changed work");
        const auto gone = AccessLogBank::restore({{old, old}, {std::nullopt, old}});
        const auto lost = rule.advance(gone, *work, 1, false);
        check(lost.outcome == Outcome::LostSlot && !lost.bank, "Lost row did not precede connection check");
        const auto disconnected = rule.advance(bank, *work, cost, false);
        check(disconnected.outcome == Outcome::Disconnected && !disconnected.bank,
              "Disconnected work produced an edit");
        const auto partial = rule.advance(bank, *work, cost - 1, true);
        check(partial.outcome == Outcome::Working && partial.remaining == 1 && !partial.bank,
              "Row changed before the last CPU unit");
        work->remaining = partial.remaining;
        const auto finished = rule.advance(bank, *work, 1, true);
        check(finished.outcome == Outcome::Applied && finished.bank && finished.remaining == 0,
              "Last CPU unit did not produce an edit");

        const AccessLog amended{101, source, "relay user", 5, 0, {"60.0.0.1", "", "preserve"}};
        check(*finished.bank == AccessLogBank::restore({{old, old}, {amended, amended}, {std::nullopt, old}, {}}),
              "Commit failed to replace both copies or changed another row");
        check(bank.entries()[1] == AccessLogPair{visible, old}, "Private commit changed the input bank");
        work->remaining = cost;
        const auto burst = rule.advance(bank, *work, 500, true);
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
    }
    const std::string prefix(22, 'x');
    const auto clear = rule.commit(bank, 1, 1.0f, {0, prefix + "é", ""});
    check(clear.has_value(), "Empty edit was refused");
    const auto cleared = rule.advance(bank, *clear, cost, true);
    check(cleared.bank && cleared.bank->entries()[1].visible->data[0] == std::string{} &&
              cleared.bank->entries()[1].visible->source == prefix,
          "Commit lost an allocated empty field or kept a partial UTF-8 character");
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
            (void)rule.advance(bank, *work, 50, connected);
        } catch (const std::runtime_error &) {
            rejected = true;
        }
        check(rejected && bank.entries()[0] == AccessLogPair{log, log},
              "Unauthorized edit published or the failed rule was reused");
    }
}

void verifyStatement(const ContentSet &content) {
    const SessionAccountLog catalog{100, "unknown", "operator", 1, 0,
        {"org.hackerelite.base:session.initialize", "org.hackerelite.base:session.mail.welcome.subject", {}}};
    SessionAccountLogBank account;
    account.append(catalog);
    account.append(catalog);
    const auto captured = account.editingEvidence();
    LogModifierRule rule(content);
    const auto work = rule.commit(captured, 0, 1.0f, {1, "192.0.2.4", "edited"});
    check(work.has_value(), "Statement did not admit a catalog-backed row");
    const auto result = rule.advance(captured, *work, 50, true);
    check(result.bank.has_value(), "Statement edit did not prepare paired evidence");
    const auto edited = account.applyModification(0, *result.bank);
    check(edited.editingEvidence() == *result.bank && edited.entries()[1] == account.entries()[1] &&
              std::holds_alternative<AccessLog>(*edited.entries()[0].original) &&
              std::holds_alternative<AccessLog>(*edited.entries()[0].visible),
          "Statement edit did not preserve neighboring catalog recipes");
}
} // namespace

int main(int argc, char **argv) try {
    check(argc == 5, "Expected ICU data, base, replacement and invalid replacement paths");
    const IcuData icu(argv[1]);
    const auto base = ContentSet::load({argv[2]}, &icu);
    verify(base, 50);
    verifyStatement(base);
    verify(ContentSet::load({argv[2], argv[3]}, &icu), 2);
    verifyFailure(ContentSet::load({argv[2], argv[4]}, &icu));
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
