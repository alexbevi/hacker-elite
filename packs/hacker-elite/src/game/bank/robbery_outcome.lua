-- SPDX-License-Identifier: GPL-3.0-or-later

local function resolve()
    local result = host.query()
    if result == "caught" then
        host.caught("hacker-elite:bank.robbery.disavowed.reason")
    elseif result == "clear" then
        host.clear(150, 0)
    else
        host.unsupported()
    end
    return nil
end

return {resolve = resolve}
