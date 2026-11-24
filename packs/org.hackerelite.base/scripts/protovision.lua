-- SPDX-License-Identifier: GPL-3.0-or-later
local function finish()
    local objective = 11
    if not host.objective_completed(objective) then
        host.complete(objective, "org.hackerelite.base:news.protovision.headline", "org.hackerelite.base:news.protovision.details")
    end
    return nil
end

return {finish=finish}
