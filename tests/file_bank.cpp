// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/file_bank.h"
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace HackerElite;
namespace {
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected file-bank rejection");
}
void run() {
    FileBank bank(8);
    const FileData a{"A", 1, 1, 4, 1, 1.1f, 0}, b{"B", 2, 2, 0, 0, 2.04f, 3};
    const auto first = *bank.insert(a, 3), second = *bank.insert(b, 0);
    require(bank.memoryIndex(0) == 3 && bank.memoryIndex(1) == 0 && bank.atMemory(1)->id == second,
            "File indices were confused with memory positions");
    auto large = a;
    large.size = 6;
    require(bank.placement(large, 3) == FileBank::Placement::Occupied,
            "Later bounds failure hid an earlier occupied slot");
    large.size = 5;
    require(bank.placement(large, 4) == FileBank::Placement::Outside, "Out-of-bank placement succeeded");
    const auto before = bank;
    require(!bank.insert(large, 4) && !bank.insert(large) && bank == before,
            "Failed placement changed entries, map, capacity or next ID");
    const auto copy = bank.find(first)->data;
    require(bank.erase(first) && !bank.find(first) && copy == a && bank.entries().size() == 2 && !bank.entries()[0],
            "Deletion lost a copy, retained a stale ID or shifted the sparse table");
    const auto third = *bank.insert(a, 6);
    require(third > second && bank.at(0)->id == third && !bank.erase(first), "Hole reuse aliased a removed file ID");
    require(bank.erase(second) && bank.entries().size() == 2 && !bank.entries()[1],
            "Deleting the last index trimmed trailing holes");
    require(bank.erase(third) && bank.formatted(), "Deleting the last file lost formatted history");
    bank.insert(b, 2);
    require(bank.formatted(), "Insertion reset the native formatted flag");
    const auto next = bank.nextId();
    bank.format();
    require(bank.memory().size() == 8 && bank.entries().empty() && bank.nextId() == next && bank.formatted(),
            "Format lost capacity/history or reused identities");
    bank.insert(b);
    require(bank.memoryIndex(0) == 0, "Automatic placement did not use the first available run");
    bank.validate();

    FileData empty{"Empty", 0, 0, 0, 0, 1, 0};
    FileBank zero;
    require(!zero.insert(empty) && zero.insert(empty, INT32_MAX) && zero.memoryIndex(0) == -1,
            "Zero-size explicit and automatic placement lost their distinct contracts");
    zero.validate();
    empty.size = -1;
    rejects([&] { zero.insert(empty, 0); });
    auto bad = a;
    bad.version = std::numeric_limits<float>::quiet_NaN();
    rejects([&] { bank.insert(bad); });
    require(bank.nextId() == next + 1, "Malformed insertion advanced the ID counter");

    FileBank valid(4);
    valid.insert(b, 1);
    const auto entries = valid.entries();
    rejects([&] { FileBank::restore(entries, {-1, 0, -1, 0}, false, valid.nextId()); });
    rejects([&] { FileBank::restore(entries, {-1, 0, 7, -1}, false, valid.nextId()); });
    rejects([&] { FileBank::restore(entries, valid.memory(), false, entries[0]->id); });
    auto duplicate = entries;
    duplicate.push_back(duplicate.front());
    rejects([&] { FileBank::restore(duplicate, {0, 0, 1, 1}, false, valid.nextId()); });
    const auto exhaustedId = std::numeric_limits<FileId>::max();
    auto lastId = FileBank::restore(entries, valid.memory(), false, exhaustedId - 1);
    require(lastId.insert(a) == exhaustedId - 1, "The last allocatable file ID could not be assigned");
    const auto exhausted = lastId;
    require(lastId.findPlacement(a) && !lastId.insert(a) && lastId == exhausted,
            "An exhausted ID counter changed the bank or reused an identity");

    auto oversized = b;
    oversized.size = 65537;
    rejects([&] { valid.insert(oversized); });
    require(FileBank::restore(entries, valid.memory(), true, valid.nextId()).at(0)->data == b,
            "Restore changed binary32 or file metadata");
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Sparse file identity, placement, copies and restoration pass\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
