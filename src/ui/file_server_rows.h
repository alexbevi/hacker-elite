// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/file_bank.h"

namespace HackerElite {
struct FileServerRow {
    std::optional<FileId> file;
    std::int32_t memoryStart, size;
    bool operator==(const FileServerRow &) const = default;
};
// Memory order, including free runs. Rebuild after bank changes before using a
// row as a target; file IDs are independent of displayed row and memory indices.
std::vector<FileServerRow> fileServerRows(const FileBank &bank);
} // namespace HackerElite
