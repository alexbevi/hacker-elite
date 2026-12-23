-- SPDX-License-Identifier: GPL-3.0-or-later
local after = (...).connection.after
local boot = {}
local text = "hacker-elite:boot."
local bar = "downloadingUOS"
local progress = bar .. "_prog"
local current = bar .. "_current"
local packages = {
    {5, "core"}, {10, "kernel"}, {15, "loader"}, {20, "gateway"},
    {25, "memory"}, {30, "status"}, {35, "finance"}, {40, "mail"},
    {45, "mission"}, {50, "clock"}, {55, "multitasking"}, {60, "map"},
    {75, "communications"}, {80, "security"}, {85, "utilities"},
    {90, "tutorial"}, {95, "renderer"}, {100, "connect"},
}
local checks = {
    "cpu", "modem", "memory", "integrity", "security", "files", "tsr",
    "run-kernel", "kernel-init", "network", "copier", "deleter", "tasks", "gui",
}

function boot.open()
    return "start"
end

function boot.compose()
    host.cache("done.wav")
    host.show_panel(false)
    host.label(bar .. "_title", text .. "download", 180, 180, 300, 20)
    host.progress(bar, text .. "download-tooltip", 190, 210, 200, 15, 5000)
    host.label(progress, "", 150, 210, 40, 15)
    host.format_label(progress, text .. "percent", "percent", 0, true)
    host.label(current, " ", 190, 230, 300, 15)
    return after(100, "download")
end

local function sample()
    local percent = host.width(bar) // 2
    host.format_label(progress, text .. "percent", "percent", percent, false)
    if percent >= 100 then return after(500, "0") end
    for _, package in ipairs(packages) do
        if percent < package[1] then
            host.set_label(current, text .. "package." .. package[2])
            break
        end
    end
    return after(100, "sample")
end

local function check(row)
    if row == #checks then return after(250, "finish") end
    local y = 130 + row * 20
    if row == 0 then
        host.clear_panel()
    else
        host.label("syscheckUOS_OK_" .. (row - 1), text .. "ok", 450, y - 20, 30, 15)
    end
    host.label("syscheckUOS_" .. row, text .. "check." .. checks[row + 1], 20, y, 400, 15)
    host.play("done.wav", 25)
    return after(250, tostring(row + 1))
end

function boot.handle(phase)
    if phase == "download" then
        host.show_panel(true)
        return after(100, "sample")
    end
    if phase == "sample" then return sample() end
    if phase == "finish" then
        host.finish()
        return ""
    end
    return check(tonumber(phase))
end

return boot
