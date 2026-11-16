-- SPDX-License-Identifier: GPL-3.0-or-later
local function can_edit(security) return security < 3 end
local function contains_none(history)
    for i = 1, #history - 3 do
        if string.byte(history, i) == 78 and string.byte(history, i+1) == 111
            and string.byte(history, i+2) == 110 and string.byte(history, i+3) == 101 then return true end
    end
    return false
end
local function change(action, security, proxy, known, history, conviction)
    if not can_edit(security) then host.publish("access-denied", false, ""); return nil end
    if proxy then host.publish("proxy-denied", false, ""); return nil end
    if action == "clear" then
        host.publish("allowed", true, "None")
    elseif not known then
        host.publish("allowed", false, "")
    elseif contains_none(history) then
        host.publish("allowed", true, conviction)
    else
        host.publish("allowed", true, history .. "\n" .. conviction)
    end
    return nil
end
return {can_edit=can_edit, change=change}
