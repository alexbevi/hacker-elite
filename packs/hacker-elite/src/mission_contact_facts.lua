-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    convictions = function() return "None" end,
    mission = function()
        local kind = host.mission_integer("type")
        if kind ~= 1 and kind ~= 2 then return false end
        local payment = host.mission_integer("payment")
        if kind == 1 and host.mission_text("producer") == "org.hackerelite.base:session.initialize" and
            host.mission_text("description") == "org.hackerelite.base:session.mission.test.description" then
            host.terms(payment, "", "", "")
        else
            local maximum = host.ext_truncate(host.ext_mul(host.ext_integer(payment), host.ext_number(1.1)))
            local money = ""
            local difficulty = host.mission_integer("difficulty")
            if kind == 1 and difficulty > 3 then money = "org.hackerelite.base:missions.theft.money_reason" end
            if kind == 2 and difficulty > 4 then money = "org.hackerelite.base:missions.deletion.money_reason" end
            host.terms(maximum, money, "", "")
        end
        return true
    end
}
