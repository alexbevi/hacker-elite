-- SPDX-License-Identifier: GPL-3.0-or-later
local function supported(kind)
    return kind == 1 or kind == 2
end

return {
    prepare = function(count, history_available)
        if history_available then host.prepare_convictions() end
        for index = 1, count do
            if supported(host.candidate_integer(index, "type")) then host.prepare_mission(index) end
        end
        return nil
    end,
    convictions = function() return "None" end,
    mission = function()
        local kind = host.mission_integer("type")
        if not supported(kind) then return false end
        local payment = host.mission_integer("payment")
        if kind == 1 and host.mission_text("producer") == "hacker-elite:session.initialize" and
            host.mission_text("description") == "hacker-elite:session.mission.test.description" then
            host.terms(payment, "", "", "")
        else
            local maximum = host.ext_truncate(host.ext_mul(host.ext_integer(payment), host.ext_number(1.1)))
            local money = ""
            local difficulty = host.mission_integer("difficulty")
            if kind == 1 and difficulty > 3 then money = "hacker-elite:missions.theft.money_reason" end
            if kind == 2 and difficulty > 4 then money = "hacker-elite:missions.deletion.money_reason" end
            host.terms(maximum, money, "", "")
        end
        return true
    end
}
