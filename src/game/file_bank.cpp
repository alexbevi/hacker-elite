// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/file_bank.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <nlohmann/json.hpp>
#include <set>
#include <stdexcept>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid file bank fields or references");
}
} // namespace
void FileData::validate() const {
    require(!title.empty() && title.size() <= 63 && title.find('\0') == title.npos);
    (void)nlohmann::json(title).dump();
    require(type >= 0 && size >= 0 && size <= static_cast<std::int32_t>(FileBank::maxCapacity) && encrypted >= 0 &&
            compressed >= 0 && softwareType >= 0 && std::isfinite(version) && version >= 0 && version <= 1000);
}
FileBank::FileBank(std::size_t capacity) {
    require(capacity <= maxCapacity);
    _memory.assign(capacity, -1);
}
FileBank FileBank::restore(std::vector<std::optional<FileInstance>> files, std::vector<std::int32_t> memory,
                           bool formatted, FileId nextId) {
    FileBank bank;
    bank._files = std::move(files);
    bank._memory = std::move(memory);
    bank._formatted = formatted;
    bank._nextId = nextId;
    bank.validate();
    return bank;
}
const FileInstance *FileBank::at(std::int32_t index) const {
    return index >= 0 && std::size_t(index) < _files.size() && _files[index] ? &*_files[index] : nullptr;
}
const FileInstance *FileBank::find(FileId id) const {
    for (const auto &file : _files)
        if (file && file->id == id) return &*file;
    return nullptr;
}
const FileInstance *FileBank::atMemory(std::int32_t slot) const {
    return slot >= 0 && std::size_t(slot) < _memory.size() ? at(_memory[slot]) : nullptr;
}
std::int32_t FileBank::memoryIndex(std::int32_t index) const {
    if (!at(index)) return -1;
    const auto found = std::ranges::find(_memory, index);
    return found == _memory.end() ? -1 : static_cast<std::int32_t>(found - _memory.begin());
}
FileBank::Placement FileBank::placement(const FileData &data, std::int32_t start) const {
    data.validate();
    if (start < 0) return Placement::Outside;
    // Native reports the first failure in slot order, including overlap before
    // a later out-of-bank slot. Zero-size values do not touch the map.
    for (std::int64_t slot = start; slot < std::int64_t(start) + data.size; ++slot) {
        if (std::uint64_t(slot) >= _memory.size()) return Placement::Outside;
        if (_memory[slot] != -1) return Placement::Occupied;
    }
    return Placement::Free;
}
std::optional<std::int32_t> FileBank::findPlacement(const FileData &data) const {
    data.validate();
    std::int32_t free = 0;
    for (std::size_t slot = 0; slot < _memory.size(); ++slot) {
        free = _memory[slot] == -1 ? free + 1 : 0;
        if (data.size == 0 || free >= data.size)
            return data.size == 0 ? 0 : static_cast<std::int32_t>(slot) - data.size + 1;
    }
    return {};
}
std::optional<FileId> FileBank::insert(FileData data, std::optional<std::int32_t> start) {
    data.validate();
    if (_nextId == std::numeric_limits<FileId>::max()) return {};
    if (!start) start = findPlacement(data);
    if (!start || placement(data, *start) != Placement::Free) return {};
    const auto hole = std::ranges::find_if(_files, [](const auto &file) { return !file; });
    const auto index = static_cast<std::int32_t>(hole - _files.begin());
    if (hole == _files.end() && _files.size() == maxFiles) return {};
    FileInstance file{_nextId, std::move(data)};
    const auto size = file.data.size;
    if (hole == _files.end()) _files.emplace_back(std::move(file));
    else *hole = std::move(file);
    for (std::int64_t slot = *start; slot < std::int64_t(*start) + size; ++slot)
        _memory[slot] = index;
    return _nextId++;
}
bool FileBank::erase(FileId id) {
    for (std::size_t index = 0; index < _files.size(); ++index)
        if (_files[index] && _files[index]->id == id) {
            _files[index].reset();
            std::replace(_memory.begin(), _memory.end(), static_cast<std::int32_t>(index), -1);
            if (std::ranges::none_of(_files, [](const auto &file) { return file.has_value(); })) _formatted = true;
            return true;
        }
    return false;
}
bool FileBank::setEncryption(FileId id, std::int32_t encrypted) {
    require(encrypted >= 0);
    for (auto &file : _files)
        if (file && file->id == id) {
            file->data.encrypted = encrypted;
            return true;
        }
    return false;
}
void FileBank::format() {
    _files.clear();
    std::ranges::fill(_memory, -1);
    _formatted = true;
}
void FileBank::grow(std::size_t capacity) {
    require(capacity >= _memory.size() && capacity <= maxCapacity);
    _memory.resize(capacity, -1);
}
void FileBank::shrink(std::size_t capacity) {
    require(capacity <= _memory.size());
    for (std::size_t slot = capacity; slot < _memory.size(); ++slot)
        if (const auto *file = atMemory(slot)) erase(file->id);
    _memory.resize(capacity);
}
void FileBank::validate() const {
    require(_memory.size() <= maxCapacity && _files.size() <= maxFiles && _nextId != 0);
    std::set<FileId> ids;
    std::vector<std::int32_t> counts(_files.size());
    for (std::size_t slot = 0; slot < _memory.size(); ++slot) {
        const auto index = _memory[slot];
        require(index == -1 || at(index));
        if (index < 0) continue;
        // Ordinary stored files occupy one contiguous run. Relayout operations
        // must preserve that invariant when they are added.
        require(counts[index] == 0 || (slot > 0 && _memory[slot - 1] == index));
        ++counts[index];
    }
    for (std::size_t index = 0; index < _files.size(); ++index)
        if (const auto &file = _files[index]) {
            file->data.validate();
            require(file->id && file->id < _nextId && ids.insert(file->id).second && counts[index] == file->data.size);
        }
}
} // namespace HackerElite
