-- SPDX-License-Identifier: GPL-3.0-or-later
local original = (...).criminal_records

local function handle(state, action, first, ...)
    if action == "feedback" and first == "arrest-allowed" then
        local key = host.date_month() == 1 and "org.example.flow:missing-date" or "hacker-elite:calendar.short"
        host.date_text(key, "")
        host.command("notice", "hacker-elite:remote.criminal.arrest.approved")
        return state
    end
    return original.handle(state, action, first, ...)
end

return { open = original.open, compose = original.compose, handle = handle }
