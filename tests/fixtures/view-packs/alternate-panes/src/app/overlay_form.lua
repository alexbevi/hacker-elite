-- SPDX-License-Identifier: GPL-3.0-or-later

local operations = {
    ["hacker-elite:software-launcher"] = "hacker-elite:software-launcher",
    ["gateway-layout"] = "overlay.gateway",
}

local function handle(kind, overlay)
    if overlay == "expanded" then
        return "criminal.challenges"
    end
    return operations[kind]
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
