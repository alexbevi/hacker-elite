// SPDX-License-Identifier: GPL-3.0-or-later
#include "content/content_set.h"
#include "game/pack_contract.h"

namespace HackerElite {

ContentSet ContentSet::load(const std::vector<std::filesystem::path> &directories, const IcuData *data) {
    return load(directories, hackerElitePackContract(), data);
}

} // namespace HackerElite
