-- SPDX-License-Identifier: GPL-3.0-or-later

local forbidden = [[:/\?.,"<>|*]]
local reserved = {"admin", "readwrite", "readonly"}

local function reject(placeholder, has_password, passwords_match)
    if placeholder then return "username" end
    if host.name_contains_any(forbidden) then return "characters" end
    for _, name in ipairs(reserved) do
        if host.name_is(name) then return "reserved" end
    end
    if not has_password then return "password" end
    if not passwords_match then return "mismatch" end
    return ""
end

return { reject = reject }
