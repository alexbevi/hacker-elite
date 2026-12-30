-- SPDX-License-Identifier: GPL-3.0-or-later

local function resolve()
    local result = host.query()
    if result == "caught" then
        host.caught("hacker-elite:bank.robbery.disavowed.reason")
    elseif result == "clear" then
        host.rating_delta("uplink", 150)
        host.rating_delta("neuromancer", 0)
        host.complete_clear()
    else
        host.unsupported()
    end
    return nil
end

return {resolve = resolve}
