// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {
using RecordId = std::uint64_t;
using RecordFields = std::map<std::string, std::string, std::less<>>;
struct DataRecord {
    RecordId id;
    RecordFields fields;
    const std::string *field(std::string_view key) const;
    bool operator==(const DataRecord &) const = default;
};

// IDs belong to one computer's bank. Removing a record never makes an old ID
// refer to a replacement; indices and field values are not handles.
class RecordBank {
  public:
    static constexpr std::size_t maxRecords = 4096, maxFields = 64, maxKeyBytes = 127, maxValueBytes = 32768;
    static RecordBank restore(std::vector<DataRecord> records, RecordId nextId);
    const auto &entries() const { return _records; }
    RecordId nextId() const { return _nextId; }
    const DataRecord *find(RecordId id) const;
    const DataRecord *first(std::string_view field, std::string_view value) const;
    RecordId append(RecordFields fields);
    // Insert before the first greater value. Existing order and equal values
    // stay intact; every compared record must contain the sort field.
    RecordId insertSorted(RecordFields fields, std::string_view sortField);
    bool setField(RecordId id, std::string key, std::string value);
    bool eraseField(RecordId id, std::string_view key);
    bool erase(RecordId id);
    void validate() const;
    bool operator==(const RecordBank &) const = default;

  private:
    RecordId insert(RecordFields fields, std::size_t index);
    std::vector<DataRecord> _records;
    RecordId _nextId = 1;
};
} // namespace HackerElite
