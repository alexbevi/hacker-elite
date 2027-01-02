-- SPDX-License-Identifier: GPL-3.0-or-later

local function finish_caught(reason)
    host.capture_obituary_with_date(reason, "hacker-elite:calendar.long", true)
    host.pause_session()
    host.complete_caught()
    return nil
end

local function resolve()
    local result = host.query_robbery_receipts("bank.robbery")
    if result == "caught" then
        finish_caught("hacker-elite:bank.robbery.disavowed.reason")
    elseif result == "clear" then
        host.rating_delta("uplink", 150)
        host.rating_delta("neuromancer", 0)
        host.complete_clear()
    else
        host.unsupported()
    end
    return nil
end

return {resolve = resolve, run = finish_caught}
