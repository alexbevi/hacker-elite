// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace HackerElite::Debug {
// Counts attempts on the calling thread, including a rejected encode.
std::uint64_t sessionRecordEncodes() noexcept;
}
