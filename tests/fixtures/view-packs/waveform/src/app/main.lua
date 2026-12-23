-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "bank.voice" then return "waveform:waveform" end
    return ""
end

local function handle(operation, kind, key)
    assert(operation == "bank.voice" and kind == "action")
    if key == "wave" then return "continue" end
    return ""
end

return { open = open, handle = handle, compose = function() return "none" end }
