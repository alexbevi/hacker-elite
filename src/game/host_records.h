// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "game/record_edit_access.h"
#include <memory>

namespace HackerElite {
class GameSession;
struct HostRecordField {
    std::string key, value;
    int lines;
};
// A captured display, including the stored fields used to reject a stale Commit.
// Only GameSession creates these values; the page cannot author record changes.
class HostRecordView {
public:
    const std::string &address() const { return _address; }
    const std::string &title() const { return _title; }
    bool isCompany() const { return _company; }
    std::size_t ordinal() const { return _ordinal; }
    std::size_t count() const { return _count; }
    RecordId id() const { return _id; }
    const std::vector<HostRecordField> &fields() const { return _fields; }
private:
    friend class GameSession;
    HostRecordView() = default;
    std::string _address, _title;
    bool _company = false;
    std::size_t _ordinal = 0, _count = 0;
    RecordId _id = 0;
    RecordFields _source;
    std::vector<HostRecordField> _fields;
};
// The session outlives this single-use entry/Commit candidate. Display, record,
// log and authentication publication share its complete-world guard.
class SessionHostRecords {
public:
    SessionHostRecords(SessionHostRecords &&) noexcept;
    SessionHostRecords &operator=(SessionHostRecords &&) noexcept;
    ~SessionHostRecords();
    SessionHostRecords(const SessionHostRecords &) = delete;
    SessionHostRecords &operator=(const SessionHostRecords &) = delete;
    RecordEditAccess outcome() const;
    const HostRecordView &view() const;
    const SessionState *state() const;
private:
    friend class GameSession;
    struct Data;
    explicit SessionHostRecords(std::unique_ptr<Data> data);
    std::unique_ptr<Data> _data;
};
} // namespace HackerElite
