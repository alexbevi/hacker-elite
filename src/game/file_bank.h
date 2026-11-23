// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace HackerElite {
struct FileData {
    std::string title;
    std::int32_t type = 0, size = 0, encrypted = 0, compressed = 0;
    float version = 1;
    std::int32_t softwareType = 0;
    void validate() const;
    bool operator==(const FileData &) const = default;
};
using FileId = std::uint64_t;
struct FileInstance {
    FileId id;
    FileData data;
    bool operator==(const FileInstance &) const = default;
};

// IDs belong to this bank within its session. Indices and memory slots are not
// handles; removing a file never makes its ID address a replacement.
class FileBank {
  public:
    enum class Placement { Free, Occupied, Outside };
    static constexpr std::size_t maxFiles = 256, maxCapacity = 65536;
    explicit FileBank(std::size_t capacity = 0);
    static FileBank restore(std::vector<std::optional<FileInstance>> files, std::vector<std::int32_t> memory,
                            bool formatted, FileId nextId);
    const auto &entries() const { return _files; }
    const auto &memory() const { return _memory; }
    void acknowledgeDeletion() noexcept { _formatted = false; }
    bool formatted() const { return _formatted; }
    FileId nextId() const { return _nextId; }
    const FileInstance *at(std::int32_t index) const;
    const FileInstance *find(FileId id) const;
    const FileInstance *atMemory(std::int32_t slot) const;
    std::int32_t memoryIndex(std::int32_t index) const;
    Placement placement(const FileData &data, std::int32_t start) const;
    std::optional<std::int32_t> findPlacement(const FileData &data) const;
    // Failure preserves the bank and counter. No automatic capacity growth.
    std::optional<FileId> insert(FileData data, std::optional<std::int32_t> start = {});
    bool erase(FileId id);
    // Metadata publication preserves identity, placement and all other fields.
    bool setEncryption(FileId id, std::int32_t encrypted);
    void format();
    void grow(std::size_t capacity);
    void shrink(std::size_t capacity);
    void validate() const;
    bool operator==(const FileBank &) const = default;

  private:
    std::vector<std::optional<FileInstance>> _files;
    std::vector<std::int32_t> _memory;
    bool _formatted = false;
    FileId _nextId = 1;
};
} // namespace HackerElite
