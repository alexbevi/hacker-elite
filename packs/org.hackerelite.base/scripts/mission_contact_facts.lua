-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    convictions = function() return "None" end,
    mission = function()
        if host.mission_integer("type") ~= 1 then return false end
        local payment = host.mission_integer("payment")
        if host.mission_text("producer") == "org.hackerelite.base:session.initialize" and
            host.mission_text("description") == "org.hackerelite.base:session.mission.test.description" then
            host.terms(payment, "", "", "")
        else
            local maximum = host.ext_truncate(host.ext_mul(host.ext_integer(payment), host.ext_number(1.1)))
            local money = host.mission_integer("difficulty") > 3 and
                "org.hackerelite.base:missions.theft.money_reason" or ""
            host.terms(maximum, money, "", "")
        end
        return true
    end
}
