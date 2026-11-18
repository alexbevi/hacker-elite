// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <array>
#include <memory>
#include <utility>
#include <stdexcept>

namespace HackerElite {
class GameSession;
enum class CompanyContactRole { ManagingDirector, Administrator };
struct CompanyContactPerson {
    std::optional<std::string> name, phone;
    bool operator==(const CompanyContactPerson &) const = default;
};
struct CompanyContacts {
    std::string address, company;
    std::array<CompanyContactPerson, 2> people;
    bool operator==(const CompanyContacts &) const = default;
};
CompanyContacts companyContacts(const SessionState &state, std::string_view address);
// Session outlives this move-only value. Publication checks the captured world
// and connection before swapping prepared links and revealing the target.
class SessionCompanyPhoneLink {
public:
    SessionCompanyPhoneLink(const SessionCompanyPhoneLink &) = delete;
    SessionCompanyPhoneLink &operator=(const SessionCompanyPhoneLink &) = delete;
    SessionCompanyPhoneLink(SessionCompanyPhoneLink &&other) noexcept
        : _owner(std::exchange(other._owner, nullptr)), _revision(other._revision), _epoch(other._epoch),
          _before(std::move(other._before)), _after(std::move(other._after)), _phone(std::move(other._phone)) {}
    const SessionState &state() const {
        if (!_owner) throw std::logic_error("Consumed company phone-link preparation");
        return *_after;
    }
private:
    friend class GameSession;
    SessionCompanyPhoneLink(const GameSession *owner, std::uint64_t revision, std::uint64_t epoch,
        std::unique_ptr<SessionState> before, std::unique_ptr<SessionState> after, std::optional<std::string> phone)
        : _owner(owner), _revision(revision), _epoch(epoch), _before(std::move(before)),
          _after(std::move(after)), _phone(std::move(phone)) {}
    const GameSession *_owner;
    std::uint64_t _revision, _epoch;
    std::unique_ptr<SessionState> _before, _after;
    std::optional<std::string> _phone;
};
} // namespace HackerElite
