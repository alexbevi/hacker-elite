-- SPDX-License-Identifier: GPL-3.0-or-later
local function finish()
    local objective = 11
    if not host.objective_completed(objective) then
        host.complete(objective, "hacker-elite:news.protovision.headline", "hacker-elite:news.protovision.details")
    end
    return nil
end

return {finish=finish}
