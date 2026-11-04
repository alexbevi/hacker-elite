-- SPDX-License-Identifier: GPL-3.0-or-later
-- Script36/40/41/42 timing and ordering are recorded in provenance/gateway-boot.json.
local prefix = "org.hackerelite.base:boot."
local packages = {
    {5, "core"}, {10, "kernel"}, {15, "loader"}, {20, "gateway"},
    {25, "memory"}, {30, "status"}, {35, "finance"}, {40, "mail"},
    {45, "mission"}, {50, "clock"}, {55, "multitasking"}, {60, "map"},
    {75, "communications"}, {80, "security"}, {85, "utilities"},
    {90, "tutorial"}, {95, "renderer"}, {100, "connect"}
}
local checks = {
    "cpu", "modem", "memory", "integrity", "security", "files", "tsr",
    "run-kernel", "kernel-init", "network", "copier", "deleter", "tasks", "gui"
}
local phase, next_check = "waiting", 1

local function start()
    host.cache_sound("sounds/done.wav")
    host.wait(100)
    return nil
end

local function advance()
    if phase == "waiting" then
        host.begin_download(prefix .. "download", prefix .. "download-tooltip", prefix .. "percent", 5000)
        phase = "downloading"
        host.wait(100)
    elseif phase == "downloading" then
        local percent = host.download_width() // 2
        local package = ""
        for _, item in ipairs(packages) do
            if percent < item[1] then
                package = prefix .. "package." .. item[2]
                break
            end
        end
        host.progress(percent, prefix .. "percent", package)
        if percent >= 100 then
            phase = "checking"
            host.wait(500)
        else
            host.wait(100)
        end
    elseif phase == "checking" then
        if next_check <= #checks then
            host.check(prefix .. "check." .. checks[next_check], prefix .. "ok")
            host.play_sound("sounds/done.wav", 0.25)
            next_check = next_check + 1
        else
            phase = "finishing"
        end
        host.wait(250)
    elseif phase == "finishing" then
        host.request_completion()
        phase = "complete"
    end
    return nil
end

return {start = start, advance = advance}
