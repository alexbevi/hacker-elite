-- SPDX-License-Identifier: GPL-3.0-or-later

local phases = {
    ["connection-systems"] = "shell",
    ["player-accounts"] = "before-layout",
}

local function handle(_, snapshot)
    return phases[snapshot] or "after-layout"
end

local function empty()
    return ""
end

return {open = empty, compose = empty, handle = handle}
