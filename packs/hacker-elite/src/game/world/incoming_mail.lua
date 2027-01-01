-- SPDX-License-Identifier: GPL-3.0-or-later
local function prepare(kind)
    assert(kind == "person" or kind == "agent" or kind == "mailbox")
    return false
end
local function consume(kind)
    assert(kind == "person" or kind == "agent" or kind == "mailbox")
    return true
end
return {preserve_history=function() return true end, prepare=prepare, consume=consume}
