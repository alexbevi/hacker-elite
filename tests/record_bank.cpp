// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/record_bank.h"
#include "game/session_state.h"
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using namespace HackerElite;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected record rejection");
}
void run() {
    RecordBank bank;
    const auto z = bank.append({{"Name", "Z"}}), a = bank.append({{"Name", "A"}, {"Empty", ""}});
    const auto a2 = bank.insertSorted({{"Name", "A"}}, "Name");
    require(bank.entries()[0].id == a2 && bank.entries()[1].id == z && bank.entries()[2].id == a &&
                bank.first("Name", "A")->id == a2 && !bank.first("name", "A") && !bank.first("Name", "a") &&
                bank.find(a)->field("Empty") && bank.find(a)->field("Empty")->empty() && !bank.find(a)->field("Absent"),
            "Sorted insertion reordered the bank or lookup lost exact/missing/empty semantics");
    const auto before = bank;
    rejects([&] { bank.insertSorted({{"Missing", "B"}}, "Name"); });
    rejects([&] { bank.append({{"Name", std::string("bad\0data", 8)}}); });
    rejects([&] { bank.setField(a, "Name", std::string("\xff", 1)); });
    require(bank == before, "Rejected fields consumed IDs or changed a record");
    require(bank.setField(a, "Name", "Renamed") && bank.setField(a, "New", "Résumé\r\n") &&
                bank.find(a)->field("New") && *bank.find(a)->field("New") == "Résumé\r\n" &&
                bank.eraseField(a, "Empty") && !bank.eraseField(a, "Empty"),
            "Edits did not preserve ID/raw values or create/remove fields");
    require(bank.erase(a2) && !bank.erase(a2), "Record deletion failed");
    const auto replacement = bank.append({{"Name", "A"}});
    require(replacement > a2 && !bank.find(a2) && !bank.setField(a2, "Name", "stale") &&
                !bank.eraseField(a2, "Name") && *bank.find(replacement)->field("Name") == "A",
            "An old ID edited a replacement record");
    require(RecordBank::restore(bank.entries(), bank.nextId()) == bank, "Restoration changed fields/order/IDs");
    auto invalid = bank.entries(); invalid[1].id = invalid[0].id;
    rejects([&] { RecordBank::restore(invalid, bank.nextId()); });
    rejects([&] { RecordBank::restore(bank.entries(), replacement); });
    rejects([&] { RecordBank::restore({}, 0); });
    auto exhausted = RecordBank::restore({}, std::numeric_limits<RecordId>::max());
    rejects([&] { exhausted.append({}); });
    require(exhausted.entries().empty(), "Exhausted counter published a record");
    RecordBank sorted;
    const auto one = sorted.insertSorted({{"Name", "Same"}}, "Name");
    const auto two = sorted.insertSorted({{"Name", "Same"}}, "Name");
    sorted.insertSorted({{"Name", "Before"}}, "Name");
    require(sorted.entries()[1].id == one && sorted.entries()[2].id == two,
            "Equal sort values lost insertion order");
    sorted.append({{"Different", "field"}});
    const auto missingSort = sorted;
    rejects([&] { sorted.insertSorted({{"Name", "Z"}}, "Name"); });
    require(sorted == missingSort, "Missing compared sort field changed the bank");
    RecordFields full;
    for (std::size_t i = 0; i < RecordBank::maxFields; ++i) full.emplace("key" + std::to_string(i), "");
    RecordBank limits;
    const auto id = limits.append(full);
    require(limits.setField(id, "key0", std::string(RecordBank::maxValueBytes, 'X')), "Boundary field value rejected");
    const auto bounded = limits;
    rejects([&] { limits.setField(id, "extra", ""); });
    rejects([&] { limits.setField(id, "key0", std::string(RecordBank::maxValueBytes + 1, 'X')); });
    rejects([&] { limits.append({{std::string(RecordBank::maxKeyBytes + 1, 'K'), ""}}); });
    rejects([&] { limits.append({{"", ""}}); });
    full.emplace("extra", "");
    rejects([&] { limits.append(full); });
    require(limits == bounded, "Field bounds changed the bank");
    std::vector<DataRecord> many;
    for (RecordId i = 1; i <= RecordBank::maxRecords; ++i) many.push_back({i, {}});
    auto fullBank = RecordBank::restore(many, RecordBank::maxRecords + 1);
    rejects([&] { fullBank.append({}); });
    many.push_back({RecordBank::maxRecords + 1, {}});
    rejects([&] { RecordBank::restore(many, RecordBank::maxRecords + 2); });

    SessionComputer computer;
    computer.records.append({{"Name", "admin"}, {"College", ""}});
    computer.addAccount({"admin", "secret", 2});
    require(computer.accounts() == std::vector<SessionComputerAccount>{{"admin", "secret", 2}},
            "Ordinary data shadowed an account with the same name");
    computer.records.setField(2, "Password", "changed");
    require(computer.accounts()[0].password == "changed", "Account observations retained a separate credential copy");
    const auto canonical = computer.records;
    rejects([&] { computer.addAccount({"admin", "duplicate", 1}); });
    require(computer.records == canonical, "Duplicate account consumed an ID");
    computer.records.setField(2, "Security", "02");
    rejects([&] { computer.accounts(); });
    computer.records.eraseField(2, "Security");
    rejects([&] { computer.accounts(); });
    computer.records.eraseField(2, "Password");
    require(computer.accounts().empty(), "Password-free data became an account");
}
} // namespace
int main() {
    try { run(); std::cout << "Record order, exact fields, stable IDs, bounds and canonical account observations passed\n"; }
    catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
