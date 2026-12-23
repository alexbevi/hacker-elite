-- SPDX-License-Identifier: GPL-3.0-or-later
return {resolve=function()
    local result = host.query()
    if result == "caught" then
        host.caught("org.hackerelite.base:bank.robbery.disavowed.reason")
    elseif result == "clear" then
        host.clear(150, 0)
    else
        host.unsupported()
    end
    return nil
end}
