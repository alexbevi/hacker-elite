-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "org.hackerelite.base:missions.contact."
local function reply(key) host.reply(prefix .. key) end
local function succeeds(threshold)
    if threshold <= 0 then return false end
    if threshold >= 100 then return true end
    return host.random(0, 99) <= threshold
end
return {
    eligible = function(rank, minimum, known, convictions, kind, hacker)
        if kind == 6 and hacker == "PLAYER" then return "denied" end
        if kind == 6 then return "unsupported" end
        if rank < minimum then return "insufficient-rating" end
        if not known then return "unsupported" end
        if rank == minimum then
            for i = 1, #convictions do
                if string.byte(convictions, i) == 10 then return "criminal-refusal" end
            end
        end
        return "eligible"
    end,
    question = function(question)
        local rank = host.mission_integer("rank")
        local payment, status = host.mission_integer("payment"), host.mission_integer("status")
        local money, upfront = host.mission_flag("money-requested"), host.mission_flag("upfront-requested")
        if question == "money-reason" then
            if not host.answer("money") then reply("money.standard") end
        elseif question == "target" then
            if not host.answer("target") then reply("target.undisclosed") end
        elseif question == "security" then
            if not host.answer("security") then
                local difficulty = host.mission_integer("difficulty")
                if difficulty < 0 or difficulty > 20 then return "unsupported" end
                if difficulty <= 1 then reply("security.none")
                elseif difficulty <= 3 then reply("security.low")
                elseif difficulty <= 5 then reply("security.some")
                elseif difficulty <= 7 then reply("security.high")
                elseif difficulty <= 9 then reply("security.tight")
                else reply("security.extreme") end
                if difficulty >= 7 then reply("security.proxy.certain")
                elseif difficulty >= 5 then reply("security.proxy.possible") end
            end
        elseif question == "more-money" then
            if money then reply("money.already")
            else
                local threshold = (rank - 3 - host.mission_integer("acceptance")) * 30 + 90
                local accepted = succeeds(threshold)
                local maximum = host.mission_integer("maximum")
                if accepted and maximum ~= 0 and maximum ~= payment then
                    payment = maximum
                    reply("money.agreed"); host.reply_integer("payment", payment)
                else reply("money.refused") end
                host.terms(payment, status, true, upfront)
            end
        elseif question == "half-upfront" or question == "all-upfront" then
            if upfront then reply("upfront.already")
            else
                if question == "half-upfront" then
                    if succeeds((rank - 7) * 10 + 100) then status = 1; reply("half.agreed")
                    else reply("half.refused") end
                else
                    if succeeds((rank - 10) * 10 + 100) then status = 2; reply("all.agreed")
                    else reply("all.refused") end
                end
                host.terms(payment, status, money, true)
            end
        elseif question == "agree" then
            if status == 1 then
                host.pay(payment < 0 and -((-payment) // 2) or payment // 2,
                         "org.hackerelite.base:mail.payment.description")
            elseif status == 2 then host.pay(payment, "org.hackerelite.base:mail.payment.description") end
            return "agreed"
        elseif question == "refuse" then
            host.terms(host.mission_integer("original-payment"), host.mission_integer("original-status"), money, upfront)
            return "refused"
        else error("Unsupported Contact question") end
        return "answered"
    end
}
