local prefix = "org.hackerelite.base:desktop.finance."
local last_poll, previous
return {
    start = function()
        host.present(prefix .. "title", prefix .. "close.tooltip", prefix .. "heading.number",
            prefix .. "heading.bank", prefix .. "heading.balance", prefix .. "loading", prefix .. "account.tooltip")
        return nil
    end,
    advance = function(now)
        local seconds = now // 1000
        if last_poll and (seconds - last_poll) % 4294967296 <= 5 then return nil end
        local balance = host.balance()
        local delta, key = 0, ""
        if previous and previous ~= -1 and previous ~= balance then
            delta = (balance - previous + 2147483648) % 4294967296 - 2147483648
            key = prefix .. (balance > previous and "delta.positive" or "delta.negative")
        end
        host.update(prefix .. "total", prefix .. "account.number", prefix .. "account.bank",
            prefix .. "account.balance", key, delta)
        previous, last_poll = balance, seconds
        return nil
    end,
    activate = function(action)
        host.request(action)
        return nil
    end
}
