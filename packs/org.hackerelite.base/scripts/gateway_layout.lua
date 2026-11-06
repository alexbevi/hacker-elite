local prefix = "org.hackerelite.base:gateway.layout."
return {
    start = function()
        host.present(prefix .. "title")
        local cpus, blocks, security = host.value("cpu-count"), host.value("memory") // 8, host.value("security-count")
        for index = 1, host.count("cpu") do
            local filled = index <= cpus
            host.place("cpu", index, filled, prefix .. (filled and "cpu" or "empty.cpu"), filled and host.cpu(index) or 0, "")
        end
        for index = 1, host.count("memory") do
            local filled = index <= blocks
            host.place("memory", index, filled, prefix .. (filled and "memory" or "empty.memory"), 0, "")
        end
        for index = 1, host.count("security") do
            local filled = index <= security
            host.place("security", index, filled, prefix .. (filled and "security" or "empty.security"), 0, filled and host.security(index) or "")
        end
        host.place("modem", 1, true, prefix .. "modem", math.min(host.value("modem"), host.value("bandwidth-limit")), "")
        host.place("power", 1, true, prefix .. "power", 0, "")
        return nil
    end,
    activate = function(action)
        if action == "close" then host.request_close() end
        return nil
    end
}
