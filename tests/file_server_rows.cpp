// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/file_server_rows.h"
#include <iostream>
#include <stdexcept>
#include <utility>

namespace {
using namespace HackerElite;
void require(bool valid, const char *message) {
    if (!valid) throw std::runtime_error(message);
}
FileData data(std::string title, std::int32_t size) { return {std::move(title), 1, size, 0, 0, 1, 0}; }
void run() {
    require(fileServerRows(FileBank(0)).empty(), "A zero-capacity bank displayed a row");
    FileBank empty(12);
    require(fileServerRows(empty) == std::vector<FileServerRow>{{{}, 0, 12}}, "Empty memory did not form one free run");
    require(empty.insert(data("Unmapped", 0)).has_value(), "Cannot prepare zero-sized data");
    require(fileServerRows(empty) == std::vector<FileServerRow>{{{}, 0, 12}},
            "Unmapped metadata appeared as a memory row");

    FileBank test(20);
    const auto first = test.insert(data("Uplink test data", 6));
    const auto second = test.insert({"Random file", 1, 3, 4, 1, 1, 0});
    const auto third = test.insert({"Sample program", 2, 2, 0, 0, 1, 0});
    require(first && second && third, "Cannot prepare the three native test files");
    require(fileServerRows(test) ==
                std::vector<FileServerRow>{{first, 0, 6}, {second, 6, 3}, {third, 9, 2}, {{}, 11, 9}},
            "The native test bank lost its three files or trailing free space");

    FileBank sparse(20);
    const auto later = sparse.insert(data("Duplicate", 3), 12);
    const auto earlier = sparse.insert(data("Duplicate", 2), 3);
    require(later && earlier, "Cannot prepare reverse file/memory order");
    const std::vector<FileServerRow> expected{{{}, 0, 3}, {earlier, 3, 2}, {{}, 5, 7}, {later, 12, 3}, {{}, 15, 5}};
    const auto before = sparse;
    require(fileServerRows(sparse) == expected && sparse == before,
            "Projection sorted by file index/title, lost a free run or mutated the bank");
    require(sparse.erase(*earlier), "Cannot remove the earlier file");
    require(fileServerRows(sparse) == std::vector<FileServerRow>{{{}, 0, 12}, {later, 12, 3}, {{}, 15, 5}},
            "Deleting a sparse entry failed to merge the neighboring free runs");
    const auto replacement = sparse.insert(data("Duplicate", 2), 3);
    auto reused = expected;
    reused[1].file = replacement;
    require(replacement && replacement != earlier && fileServerRows(sparse) == reused,
            "Reused memory addressed the removed file identity");

    FileBank adjacent(6);
    const auto left = adjacent.insert(data("Duplicate", 2), 0);
    const auto right = adjacent.insert(data("Duplicate", 2), 2);
    require(left && right &&
                fileServerRows(adjacent) == std::vector<FileServerRow>{{left, 0, 2}, {right, 2, 2}, {{}, 4, 2}},
            "Adjacent equal titles collapsed distinct file identities");
    adjacent.format();
    require(fileServerRows(adjacent) == std::vector<FileServerRow>{{{}, 0, 6}},
            "Formatting lost the full free-memory run");
    require(fileServerRows(FileBank(FileBank::maxCapacity)) ==
                std::vector<FileServerRow>{{{}, 0, std::int32_t(FileBank::maxCapacity)}},
            "Maximum supported memory size overflowed the row length");
}
} // namespace
int main() {
    try {
        run();
        std::cout << "File-server memory order, free runs, sparse identities and native test-bank rows passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
