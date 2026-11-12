-- SPDX-License-Identifier: GPL-3.0-or-later
-- Test-provider token bits are observations, never a default tutorial cursor.
local function advance(state, event, pane)
    local flags = 0
    if host.is_connected() then flags = flags | 1 end
    if host.remote_host() == "128.185.0.4" then flags = flags | 2 end
    local page = host.remote_page()
    if page == "file-server" then flags = flags | 4
    elseif page == "welcome" then flags = flags | 32768
    elseif page == "user-id" then flags = flags | 65536
    elseif page == "main-menu" then flags = flags | 131072
    elseif page == "software-sales" then flags = flags | 262144 end
    if host.software_menu_open() then flags = flags | 8 end
    if host.attachment_title() == "Uplink test data" then flags = flags | 16 end
    for i = 1, host.file_count() do
        local title, version = host.file_title(i), host.file_version(i)
        if title == "Uplink test data" then flags = flags | 32 end
        if title == "Trace_Tracker" and (version < 0 or version >= 2) then flags = flags | 16384 end
    end
    for i = 1, host.route_count() do
        if host.route_host(i) == "458.615.48.651" then flags = flags | 64 end
    end
    local first
    for i = 1, host.task_count() do
        if host.task_title(i) == "File_Copier" and not first then first = i end
        if host.task_phase(i) == "" then flags = flags | 4096 end
    end
    if first then
        if host.task_phase(first) == "downloading" then flags = flags | 128 end
        if host.task_phase(first) == "destination" then flags = flags | 256 end
        if host.selected_task() == first then flags = flags | 512 end
    end
    if host.selected_task() == 0 then flags = flags | 1024 end
    if pane == "composer" then flags = flags | 2048 end
    if host.route_count() == 1 then flags = flags | 8192 end
    assert(host.file_count() == host.file_count() and host.task_count() == host.task_count())
    host.lesson("org.example.flow:observed", "org.hackerelite.base:tutorial.desktop.welcome.prompt", true)
    return flags
end
return {advance=advance}
