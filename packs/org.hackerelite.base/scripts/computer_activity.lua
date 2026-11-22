-- SPDX-License-Identifier: GPL-3.0-or-later
local function update(computers, locations)
    for index = 1, computers do
        if host.running(index) then
            if host.infection_version(index) > 1 and host.infection_age(index) > 180 then
                host.shutdown_infected(index)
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
