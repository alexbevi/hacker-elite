-- SPDX-License-Identifier: GPL-3.0-or-later

local operations = {
    compact = "hacker-elite:compact-map",
    expanded = "hacker-elite:expanded-map",
}

local function handle(kind, _)
    return operations[kind] or ""
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
