// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/financial_bank.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>

namespace {
using namespace HackerElite;
void require(bool value, const char *reason) {
    if (!value)
        throw std::runtime_error(reason);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected financial bank rejection");
}
FinancialAccount account(std::int32_t number) { return {number, OwnedFinancialAccount{7, -200, 3000, {}}}; }
struct Node {
    std::int32_t number;
    std::unique_ptr<Node> left, right;
};
void add(std::unique_ptr<Node> &root, std::int32_t number) {
    if (!root) {
        root = std::make_unique<Node>(Node{number, {}, {}});
        return;
    }
    add(std::to_string(number) < std::to_string(root->number) ? root->left : root->right, number);
}
void visit(const std::unique_ptr<Node> &root, std::vector<std::int32_t> &numbers) {
    if (!root)
        return;
    numbers.push_back(root->number);
    visit(root->left, numbers);
    visit(root->right, numbers);
}
void order() {
    std::vector<std::int32_t> input{-1, 0, 1, 2, 10, 30, 100};
    unsigned cases = 0;
    do {
        FinancialBank bank(1234);
        std::unique_ptr<Node> root;
        for (auto number : input) {
            bank.insert(account(number));
            add(root, number);
        }
        std::vector<std::int32_t> expected, actual;
        visit(root, expected);
        for (const auto &entry : bank.entries())
            actual.push_back(entry.number);
        require(actual == expected && bank.previousNumber() == input.back(),
                "Creation lost native decimal-key preorder or the allocation cursor");
        require(FinancialBank::restore(bank.entries(), bank.previousNumber()) == bank,
                "Restoration changed tree order, data or cursor");
        const auto before = bank;
        rejects([&] { bank.insert(account(input.front())); });
        require(bank == before, "Duplicate creation changed accounts or cursor");
        ++cases;
    } while (std::next_permutation(input.begin(), input.end()));
    require(cases == 5040, "Permutation fixture was incomplete");

    auto invalid = std::vector{account(50), account(3), account(6), account(40)};
    rejects([&] { FinancialBank::restore(invalid, 40); });
    invalid = {account(1), account(1)};
    rejects([&] { FinancialBank::restore(invalid, 1); });
    rejects([&] { FinancialBank::restore({FinancialAccount{}}, 0); });
    FinancialBank unknown;
    rejects([&] { unknown.insert(account(0)); });
    require(unknown.entries().empty() && !unknown.previousNumber(), "An unknown cursor was guessed");
    auto known = FinancialBank::restore({}, 0);
    known.insert(account(0));
    known.insert(account(std::numeric_limits<std::int32_t>::min()));
    known.insert(account(std::numeric_limits<std::int32_t>::max()));
    require(known.find(0) && known.find(std::numeric_limits<std::int32_t>::min()) &&
                std::get<OwnedFinancialAccount>(known.find(0)->value).balance == -200,
            "Zero/signed account keys or negative native balance were normalized");
    const auto before = known;
    auto bad = account(44);
    std::get<OwnedFinancialAccount>(bad.value).person = 0;
    rejects([&] { known.insert(bad); });
    require(known == before, "Invalid owner consumed an account or cursor");
    known.insert({7, CurrentFinancialAccount{}});
    const auto current = known;
    rejects([&] { known.insert({8, CurrentFinancialAccount{}}); });
    require(known == current, "A bank acquired two aliases to the current account");

    FinancialBank full(0);
    for (std::int32_t i = 0; i < std::int32_t(FinancialBank::maxAccounts); ++i)
        full.insert(account(i));
    const auto bounded = full;
    rejects([&] { full.insert(account(9999)); });
    require(full == bounded, "Capacity failure advanced the cursor");
    auto oversized = full.entries();
    oversized.push_back(account(9999));
    rejects([&] { FinancialBank::restore(oversized, 9999); });
}
void logs() {
    AccessLog log{42, "1.2.3.4", "Renée",
                     6,  0,         {std::string("5.6.7.8 123"), std::string("500"), std::nullopt}};
    AccessLogBank bank;
    bank.append(log);
    log.data[0] = "caller changed";
    auto changed = bank.entries();
    changed[0].visible->data[0] = "visible changed";
    changed[0].visible->data[2] = "";
    changed.push_back({{}, {}});
    changed.push_back({{}, changed[0].original});
    auto restored = AccessLogBank::restore(changed);
    require(restored.entries()[0].original->data[0] == "5.6.7.8 123" &&
                !restored.entries()[0].original->data[2] && restored.entries()[0].visible->data[2] == "" &&
                bank.entries()[0].visible->data[0] == "5.6.7.8 123",
            "Visible edits/caller values aliased originals or lost null versus empty data");
    restored.append(log);
    require(restored.entries().size() == 4 && restored.entries()[3].visible == log &&
                restored.entries()[3].original == log && !restored.entries()[1].visible,
            "Append reused a hole or failed to retain an independent original");
    auto invalid = changed;
    invalid[0].original.reset();
    rejects([&] { AccessLogBank::restore(invalid); });
    const auto before = bank;
    FinancialBank accounts(1);
    accounts.insert(account(12));
    accounts.insert({99, CurrentFinancialAccount{}});
    accounts.appendLog(12, log);
    require(std::get<OwnedFinancialAccount>(accounts.find(12)->value).logs.entries()[0].visible == log &&
                accounts.previousNumber() == 99, "Owned log append changed account order or cursor");
    const auto accepted = accounts;
    auto player = accounts;
    player.insert({-17, PlayerFinancialAccount{INT32_MIN, INT32_MAX, {}}});
    player.appendLog(-17, log);
    require(player.playerLogs(-17) && player.playerLogs(-17)->editingEvidence().entries()[0].visible == log &&
                std::get<PlayerFinancialAccount>(player.find(-17)->value).balance == INT32_MIN &&
                std::get<PlayerFinancialAccount>(player.find(-17)->value).loan == INT32_MAX &&
                FinancialBank::restore(player.entries(), player.previousNumber()) == player,
            "Player-owned raw account lost values, paired logs or tree order");
    const auto playerBefore = player;
    auto invalidPlayerLog = log; invalidPlayerLog.date = 0;
    rejects([&] { player.appendLog(-17, invalidPlayerLog); });
    require(player == playerBefore, "Rejected Player-owned log changed account values");
    rejects([&] { accounts.appendLog(99, log); });
    rejects([&] { accounts.appendLog(13, log); });
    auto badLog = log;
    badLog.date = 0;
    rejects([&] { accounts.appendLog(12, badLog); });
    require(accounts == accepted, "Rejected owned/current log append changed accounts");
    for (unsigned problem = 0; problem < 5; ++problem) {
        auto bad = log;
        if (problem == 0)
            bad.date = 0;
        if (problem == 1)
            bad.source = std::string(24, 'x');
        if (problem == 2)
            bad.owner = std::string(128, 'x');
        if (problem == 3)
            bad.data[1] = std::string("x\0y", 3);
        if (problem == 4)
            bad.data[2] = std::string("\xff", 1);
        rejects([&] { bank.append(bad); });
    }
    require(bank == before, "Rejected log data published a visible/original pair");
    log.data = {std::string(AccessLogBank::maxDataBytes, 'x'), "", std::nullopt};
    bank.append(log);
    const auto boundary = bank;
    log.data[0]->push_back('x');
    rejects([&] { bank.append(log); });
    require(bank == boundary, "Oversized log data changed accepted pairs");
    std::vector<AccessLogPair> slots(AccessLogBank::maxSlots);
    auto full = AccessLogBank::restore(slots);
    rejects([&] { full.append(*before.entries()[0].visible); });
    require(full.entries() == slots, "A full log bank changed on append failure");
    slots.push_back({});
    rejects([&] { AccessLogBank::restore(slots); });
}
} // namespace
int main() {
    try {
        order();
        logs();
        std::cout << "Financial preorder, cursor/alias integrity, paired logs and rollback passed\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
