// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string_view>

namespace HackerElite::ProfileDetail {

// Portable single-component names; rejects controls and Windows device aliases.
bool flatName(std::string_view name);

} // namespace HackerElite::ProfileDetail
