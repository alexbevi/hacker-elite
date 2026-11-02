// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <nlohmann/json.hpp>

#include <cstdint>
#include <span>
#include <string_view>

namespace HackerElite::ContentDetail {

// Internal parser shared by catalog files and the probe's argument input.
nlohmann::json parseJson(std::span<const std::uint8_t> bytes, std::string_view context);

} // namespace HackerElite::ContentDetail
