-- SPDX-License-Identifier: GPL-3.0-or-later

local operations = {
    message = "pane.mail",
    mission = "pane.mission",
}

local function handle(kind, _)
    return operations[kind] or ""
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
