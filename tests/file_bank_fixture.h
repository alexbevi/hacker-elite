// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/file_bank.h"
#include <initializer_list>
#include <stdexcept>

namespace HackerElite::Test {
struct PlacedFile {
    FileData data;
    std::int32_t slot;
};
inline FileBank placedFiles(std::size_t capacity, std::initializer_list<PlacedFile> values) {
    FileBank bank(capacity);
    for (const auto &value : values)
        if (!bank.insert(value.data, value.slot)) throw std::runtime_error("Invalid placed-file fixture");
    return bank;
}
inline void resizeBank(FileBank &bank, std::size_t capacity) {
    auto memory = bank.memory();
    memory.resize(capacity, -1);
    bank = FileBank::restore(bank.entries(), std::move(memory), bank.formatted(), bank.nextId());
}
template <class F> void editFile(FileBank &bank, std::int32_t index, F edit) {
    auto entries = bank.entries();
    edit(entries.at(index)->data);
    bank = FileBank::restore(std::move(entries), bank.memory(), bank.formatted(), bank.nextId());
}
} // namespace HackerElite::Test
