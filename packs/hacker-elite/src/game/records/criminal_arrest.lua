-- SPDX-License-Identifier: GPL-3.0-or-later
local function visible(security)
    return security < 3
end
return {
    visible = visible,
    authorise = function(security, proxy, has_history, history)
        if not visible(security) then return "denied" end
        if proxy then return "proxy-denied" end
        if not has_history then return "denied" end
        local lines, parole = 0, false
        for i = 1, #history do
            local value = history:byte(i)
            if value == 10 then lines = lines + 1 end
            if (value == 80 or value == 112) and history:sub(i + 1, i + 5) == "arole" then
                parole = true
            end
            if lines > 1 and parole then
                local arrest = host.arrest(180 * 60, "hacker-elite:remote.criminal.arrest.reason")
                host.schedule(arrest)
                host.warning(arrest, 178 * 60)
                return "allowed"
            end
        end
        return "denied"
    end
}
