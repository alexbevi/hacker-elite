-- SPDX-License-Identifier: GPL-3.0-or-later
local stop, format_files, clear_logs = 1, 2, 4
local untrack, spread, recover = 8, 16, 32

local function update(computers, locations)
    for index = 1, computers do
        if host.running(index) then
            if host.infection_version(index) > 1 and host.infection_age(index) > 180 then
                host.shutdown_infected_effects(index, stop | format_files | clear_logs | untrack | spread | recover)
            end
            if host.has_files(index) and host.random(0, 999) == 0 then
                local title = "background-data-" .. host.random(0, 99998)
                local size = host.random(1, 10)
                host.add_file(index, title, size)
            end
            if host.random(0, 999) == 0 then
                local source = host.random(1, host.location_count())
                host.add_log(index, source, "org.hackerelite.base:access-log.file-access")
            end
        end
    end
    return nil
end

return {update = update}
