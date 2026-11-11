// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/file_server_rows.h"

namespace HackerElite {
std::vector<FileServerRow> fileServerRows(const FileBank &bank) {
    std::vector<FileServerRow> rows;
    const auto &memory = bank.memory();
    for (std::size_t start = 0; start < memory.size();) {
        auto end = start + 1;
        while (end < memory.size() && memory[end] == memory[start])
            ++end;
        const auto *file = bank.at(memory[start]);
        rows.push_back({file ? std::optional(file->id) : std::nullopt, static_cast<std::int32_t>(start),
                        static_cast<std::int32_t>(end - start)});
        start = end;
    }
    return rows;
}
} // namespace HackerElite
