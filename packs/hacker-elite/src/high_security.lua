-- SPDX-License-Identifier: GPL-3.0-or-later
local function satisfied(kind, security)
    return security ~= 10
end
return {
    satisfied = satisfied,
    initialize = function(family, cypher_known)
        if family == "bank" then
            if not cypher_known then host.cypher(300) end
        elseif family ~= "criminal" then error("Unknown high security family")
        elseif not cypher_known then error("High security requires cypher setup") end
        host.require("password", 10)
        if family == "bank" then host.require("voice", 10) end
        host.require("cypher", 10)
        return nil
    end,
    review = function(returned_kind, security, monitor_running)
        for i = 0, host.count() - 1 do
            if host.kind(i) == returned_kind and security < 10 then host.level(i, security) end
            if satisfied(host.kind(i), host.security(i)) and monitor_running then host.trace(i) end
        end
        return nil
    end,
    finish = function()
        local security = 1
        for i = 0, host.count() - 1 do security = math.max(security, host.security(i)) end
        if security >= 10 then host.deny(); return nil end
        host.grant("Valid", security)
        for i = 0, host.count() - 1 do host.level(i, 10) end
        return nil
    end,
}
