-- SPDX-License-Identifier: GPL-3.0-or-later
local function handle(state, action, running, ordinal, count)
    if action == "forward" and ordinal + 1 < count then
        host.command("browse", tostring(ordinal + 1))
    end
    return state
end

local function compose(state, address, initial, fields, selected, changed, name, company, ordinal, count)
    assert(ordinal < count and fields > 0)
    local value
    for i = 1, fields do
        if host.value(i, "key", 0) == "Name" then
            value = host.cell(i, "hacker-elite:remote.bank-records.value")
        end
    end
    assert(value)
    host.text("owner", value, "clipped-body", 75, 100, 270, 45, "", "")
    return "form"
end

return {open = function() return "ledger" end, handle = handle, compose = compose}
