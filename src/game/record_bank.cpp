// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/record_bank.h"
#include <algorithm>
#include <limits>
#include <nlohmann/json.hpp>
#include <set>
#include <stdexcept>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid record bank fields or references");
}
void text(std::string_view value, std::size_t limit) {
    require(value.size() <= limit && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
void field(const std::string &key, const std::string &value) {
    require(!key.empty());
    text(key, RecordBank::maxKeyBytes);
    text(value, RecordBank::maxValueBytes);
}
void fields(const RecordFields &values) {
    require(values.size() <= RecordBank::maxFields);
    for (const auto &[key, value] : values) field(key, value);
}
} // namespace
const std::string *DataRecord::field(std::string_view key) const {
    const auto found = fields.find(key);
    return found == fields.end() ? nullptr : &found->second;
}
RecordBank RecordBank::restore(std::vector<DataRecord> records, RecordId nextId) {
    RecordBank bank;
    bank._records = std::move(records);
    bank._nextId = nextId;
    bank.validate();
    return bank;
}
const DataRecord *RecordBank::find(RecordId id) const {
    const auto found = std::ranges::find(_records, id, &DataRecord::id);
    return found == _records.end() ? nullptr : &*found;
}
const DataRecord *RecordBank::first(std::string_view key, std::string_view value) const {
    for (const auto &record : _records)
        if (const auto *stored = record.field(key); stored && *stored == value) return &record;
    return nullptr;
}
RecordId RecordBank::insert(RecordFields values, std::size_t index) {
    fields(values);
    require(_records.size() < maxRecords && _nextId != std::numeric_limits<RecordId>::max());
    _records.insert(_records.begin() + index, DataRecord{_nextId, std::move(values)});
    return _nextId++;
}
RecordId RecordBank::append(RecordFields fields) { return insert(std::move(fields), _records.size()); }
RecordId RecordBank::insertSorted(RecordFields values, std::string_view sortField) {
    const auto sort = values.find(sortField);
    require(sort != values.end());
    std::size_t index = 0;
    for (; index < _records.size(); ++index) {
        const auto *value = _records[index].field(sortField);
        require(value);
        if (*value > sort->second) break;
    }
    return insert(std::move(values), index);
}
bool RecordBank::setField(RecordId id, std::string key, std::string value) {
    field(key, value);
    for (auto &record : _records)
        if (record.id == id) {
            require(record.fields.contains(key) || record.fields.size() < maxFields);
            record.fields.insert_or_assign(std::move(key), std::move(value));
            return true;
        }
    return false;
}
bool RecordBank::eraseField(RecordId id, std::string_view key) {
    for (auto &record : _records)
        if (record.id == id) {
            const auto found = record.fields.find(key);
            if (found == record.fields.end()) return false;
            record.fields.erase(found);
            return true;
        }
    return false;
}
bool RecordBank::erase(RecordId id) {
    const auto found = std::ranges::find(_records, id, &DataRecord::id);
    if (found == _records.end()) return false;
    _records.erase(found);
    return true;
}
void RecordBank::validate() const {
    require(_records.size() <= maxRecords && _nextId != 0);
    std::set<RecordId> ids;
    for (const auto &record : _records) {
        require(record.id != 0 && record.id < _nextId && ids.emplace(record.id).second);
        fields(record.fields);
    }
}
} // namespace HackerElite
