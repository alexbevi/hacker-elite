-- SPDX-License-Identifier: GPL-3.0-or-later

local month = 30 * 24 * 60 * 60
local text = "org.hackerelite.base:membership-fee."

local function next_deadline(date, initial)
    if initial then return date - date % month + month + 3661 end
    return date + month
end

local function collect(count)
    for actor = 1, count do
        if host.rank(actor) > 0 then
            host.charge(actor, 300, text .. "receipt", text .. "sender", text .. "subject", text .. "body")
        end
    end
    return nil
end

return {next_deadline = next_deadline, collect = collect}
