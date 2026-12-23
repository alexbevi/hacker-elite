-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    assert(operation == "records.read")
    host.snapshot("record")
    return "ledger:ledger"
end

local function handle(operation, kind, key)
    if kind == "key" and key == "F9" then return "forward" end
    return ""
end

return { open = open, handle = handle, compose = function() return "other" end }
