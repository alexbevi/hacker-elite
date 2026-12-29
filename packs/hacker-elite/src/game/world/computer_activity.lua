-- SPDX-License-Identifier: GPL-3.0-or-later
local stop, format_files, clear_logs = 1, 2, 4
local untrack, spread, recover = 8, 16, 32
local ambient_file = {kind = 1, encryption = 0, compression = 0, version = 1.0, software_type = 0}

local function scaled_draw(bound)
    return (host.random(0, 0x7fffffff) * bound) >> 31
end

local function update(computers)
    for position = 1, computers do
        local index = host.visit_computer(position, "name-preorder")
        if host.running(index) then
            if host.infection_version(index) > 1 and host.infection_age(index) > 180 then
                host.shutdown_infected_effects(index, stop | format_files | clear_logs | untrack | spread | recover)
            end
            if host.has_files(index) and scaled_draw(1000) == 0 then
                local title = "com-data-" .. scaled_draw(99999)
                local size = scaled_draw(10) + 1
                host.add_file(index, title, size, ambient_file.kind, ambient_file.encryption,
                    ambient_file.compression, ambient_file.version, ambient_file.software_type)
            end
            if scaled_draw(1000) == 0 then
                local source = scaled_draw(host.location_count()) + 1
                host.add_log(index, source, "hacker-elite:access-log.file-access", " ", 1, 0)
            end
        end
    end
    return nil
end

return {update = update}
