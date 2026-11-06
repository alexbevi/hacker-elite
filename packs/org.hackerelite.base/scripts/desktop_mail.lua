local prefix = "org.hackerelite.base:desktop.mail."
local last_poll
local function format(key, value) return host.format(prefix .. key, value) end
local function name(address)
    if host.has_host(address) then return host.host_name(address) end
    return format("invalid", address)
end
-- Addresses are protocol bytes; host locale must not change their order.
local function address_before(a, b)
    for index = 1, math.min(#a.address, #b.address) do
        local left, right = string.byte(a.address, index), string.byte(b.address, index)
        if left ~= right then return left < right end
    end
    return #a.address < #b.address
end
return {
    start = function()
        host.present(prefix .. "title", prefix .. "title.tooltip", prefix .. "close", prefix .. "close.tooltip",
            prefix .. "reply", prefix .. "reply.tooltip", prefix .. "delete", prefix .. "delete.tooltip",
            prefix .. "scroll.up", prefix .. "scroll.track", prefix .. "scroll.down")
        host.caption("sender", prefix .. "sender", host.value("sender"), 100)
        host.caption("date", prefix .. "date", host.date("org.hackerelite.base:calendar.short"), 100)
        host.caption("subject", prefix .. "subject", host.value("subject"), 100)
        local body = host.value("body")
        if host.count("links") > 0 then
            body = body .. host.text(prefix .. "links.heading")
            for index = 0, host.count("links") - 1 do
                body = body .. format("link", name(host.address("links", index)))
            end
        end
        if host.count("codes") > 0 then
            body = body .. host.text(prefix .. "codes.heading")
            local codes = {}
            for index = 0, host.count("codes") - 1 do
                codes[#codes + 1] = {index = index, address = host.address("codes", index)}
            end
            table.sort(codes, address_before)
            for _, code in ipairs(codes) do
                body = body .. format("code.host", name(code.address)) .. format("code.value", host.code(code.index))
            end
        end
        host.body(prefix .. "body", body)
        return nil
    end,
    activate = function(action, current)
        if action == "close" or not current then host.close()
        elseif action == "delete" then host.erase()
        elseif action == "reply" then host.reply(host.value("sender"), host.text(prefix .. "reply.subject"), format("reply.body", host.value("subject"))) end
        return nil
    end,
    poll = function(seconds, current)
        if not last_poll or ((seconds - last_poll) & 0xffffffff) > 1 then
            last_poll = seconds
            if not current then host.close() end
        end
        return nil
    end
}
