-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation ~= "internic.password" then return "" end
    host.collection("codes")
    return "passcode:passcode"
end

local function handle(operation, kind, control)
    assert(operation == "internic.password" and kind == "action")
    if control == "remember" then return "" end
    if control == "skip" then return "remember" end
    assert(control == "aim")
    return control
end

local function compose(operation, role)
    assert(operation == "internic.password" and role == "form")
    return "other"
end

return { open = open, handle = handle, compose = compose }
