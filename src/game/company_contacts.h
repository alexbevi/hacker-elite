// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <array>

namespace HackerElite {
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
bool matchesCompanyLinkName(std::string_view name, std::string_view prefix);
} // namespace HackerElite
