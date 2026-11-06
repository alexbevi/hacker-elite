local prefix = "org.hackerelite.base:desktop.hardware."
local function items(kind, count, empty_newline)
    if count == 0 then return host.text(prefix .. "none") .. empty_newline end
    local result = ""
    for index = 1, count do result = result .. host.item(kind, index) .. "\n" end
    return result
end
return {
    start = function()
        host.present(prefix .. "title", prefix .. "close.tooltip", prefix .. "heading.hardware",
            prefix .. "heading.upgrades", prefix .. "layout", prefix .. "layout.tooltip")
        local speed = 0
        for index = 1, host.value("cpu-count") do speed = speed + host.cpu(index) end
        host.stat("cpu", prefix .. "cpu", speed, 50, 0)
        host.stat("bandwidth", prefix .. "bandwidth", math.min(host.value("modem"), host.value("bandwidth-limit")), 50, 0)
        host.stat("memory", prefix .. "memory", host.value("memory"), 50, 0)
        host.list("devices", prefix .. "devices", items("devices", host.value("device-count"), ""), 0, 1000)
        host.list("upgrades", prefix .. "upgrades", items("upgrades", host.value("upgrade-count"), "\n"), 50, 0)
        return nil
    end,
    activate = function(action)
        host.request(action)
        return nil
    end
}
