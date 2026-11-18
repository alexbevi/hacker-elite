-- SPDX-License-Identifier: GPL-3.0-or-later
local function schedule(now)
    host.schedule("warning", now + 178 * 60)
    host.schedule("seizure", now + 180 * 60)
    return nil
end
local function warning(proximity)
    return 2
end
local function resolve()
    if not host.is_player() then host.outcome("none", 0, 0)
    elseif host.current_id() == host.captured_id() then host.outcome("disavow", 0, 0)
    else host.outcome("escape", -30, 150) end
    return nil
end
return {schedule=schedule, warning=warning, resolve=resolve}
