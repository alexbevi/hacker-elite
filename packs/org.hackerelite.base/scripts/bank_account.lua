local prefix = "org.hackerelite.base:desktop.bank.account."
local last_poll
return {
    start = function()
        host.present(prefix .. "title", prefix .. "subtitle", prefix .. "owner", prefix .. "number",
            prefix .. "close", prefix .. "close.tooltip", prefix .. "loading")
        for _, field in ipairs({"owner", "number", "balance", "loan"}) do
            host.field(field, prefix .. field .. ".label", prefix .. field .. ".tooltip")
        end
        return nil
    end,
    advance = function(now)
        local seconds = now // 1000
        if last_poll and (seconds - last_poll) % 4294967296 <= 5 then return nil end
        local loan = host.loan()
        local rate = loan <= 3000 and 20 or loan <= 7000 and 40 or loan <= 10000 and 70 or 100
        host.update(prefix .. "balance", prefix .. "loan", prefix .. "apr", rate)
        last_poll = seconds
        return nil
    end,
    activate = function(action)
        if action == "close" then host.request("menu") end
        return nil
    end
}
