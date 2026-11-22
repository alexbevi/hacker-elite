-- SPDX-License-Identifier: GPL-3.0-or-later
local function finish(completed)
    if not completed then
        host.complete("org.hackerelite.base:news.protovision.headline", "org.hackerelite.base:news.protovision.details")
    end
    return nil
end

return {finish=finish}
