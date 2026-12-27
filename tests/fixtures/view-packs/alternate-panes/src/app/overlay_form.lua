-- SPDX-License-Identifier: GPL-3.0-or-later

local operations = {
    ["hacker-elite:software-launcher"] = "hacker-elite:software-launcher",
    ["hacker-elite:gateway-layout"] = "hacker-elite:gateway-layout",
}

local function handle(kind, overlay)
    if overlay == "expanded" then
        if kind == "hacker-elite:gateway-layout" then return "hacker-elite:hardware-pane" end
        return "criminal.challenges"
    end
    return operations[kind]
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
