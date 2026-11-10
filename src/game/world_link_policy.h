// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"

namespace HackerElite {
// One selected, host-free permission rule per prepared session.
class WorldLinkPolicy {
public:
    explicit WorldLinkPolicy(const ContentSet &content, ScriptCancellation cancellation = {});
    WorldLinkPolicy(const WorldLinkPolicy &) = delete;
    WorldLinkPolicy &operator=(const WorldLinkPolicy &) = delete;
    bool canRemove(std::string_view address);
    // Observing cancellation retires the VM, even if the token is later cleared.
    bool checkActive();

private:
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    bool _failed = false;
};
} // namespace HackerElite
