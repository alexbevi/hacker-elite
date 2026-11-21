-- SPDX-License-Identifier: GPL-3.0-or-later
local function delete(directory)
    if host.system_running(1) then return "proxy" end
    if directory == "usr" then
        return host.system_running(2) and "firewall" or "ready"
    elseif directory == "log" then return "ready"
    elseif directory == "sys" then return host.file_count() == 0 and "ready-format" or "ready" end
    return "inaccessible"
end
local function erase(directory)
    if directory == "usr" then host.format_files()
    elseif directory == "log" then
        for i = 0, host.log_count() - 1 do
            if host.log_present(i) then host.replace_log(i, "Unknown", " ", -1, 0) end
        end
    else error("Unsupported console erase directory") end
    return true
end
local function shutdown(system_files_deleted)
    if host.system_running(1) then return "proxy" end
    if not system_files_deleted then return "reboot" end
    if host.stoppable() then host.stop() end
    return "kernel-missing"
end
return {delete=delete, erase=erase, shutdown=shutdown}
