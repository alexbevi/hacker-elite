// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/sha256.h"
#include <picosha2.h>

namespace HackerElite::ContentDetail {
std::string sha256(std::string_view bytes) {
    return picosha2::hash256_hex_string(bytes.begin(), bytes.end());
}
}
