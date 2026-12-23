-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    assert(operation == "links.list" or operation == "internic.directory")
    host.collection("links")
    return "hacker-elite:links"
end

local function handle(operation, kind, key)
    if kind == "action" and key ~= "link" then return key end
    return ""
end

return { open = open, handle = handle, compose = function() return "none" end }
