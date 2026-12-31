-- SPDX-License-Identifier: GPL-3.0-or-later
local name_tree = (...).name_tree
local timed_shutdown = "spread stop format-files clear-logs untrack recover"
local ambient_file = {kind = 1, encryption = 0, compression = 0, version = 1.0, software_type = 0}

local function scaled_draw(bound)
    return (host.random(0, 0x7fffffff) * bound) >> 31
end

local function shutdown(index)
    local sequence = timed_shutdown
    if host.dialed_address() == host.computer_address(index) then
        sequence = sequence .. " disconnect"
    end
    host.shutdown_infected_in_order(index, sequence)
end

local function preorder(bytes)
    local sorted = {}
    for offset = 1, #bytes, 2 do
        sorted[#sorted + 1] = string.unpack("<I2", bytes, offset)
    end
    return name_tree.preorder_from_sorted(sorted)
end

local function update()
    local addresses
    local visits = preorder(host.computer_name_order())
    for _, computer in ipairs(visits) do
        local index = host.visit_computer(computer, "storage")
        if host.running(index) then
            if host.infection_version(index) > 1 and host.infection_age(index) > 180 then
                shutdown(index)
            end
            if host.has_files(index) and scaled_draw(1000) == 0 then
                local title = "com-data-" .. scaled_draw(99999)
                local size = scaled_draw(10) + 1
                host.add_file(index, title, size, ambient_file.kind, ambient_file.encryption,
                    ambient_file.compression, ambient_file.version, ambient_file.software_type)
            end
            if scaled_draw(1000) == 0 then
                local locations = host.location_count()
                local position = scaled_draw(locations) + 1
                if not addresses or #addresses ~= locations then
                    addresses = preorder(host.location_address_order())
                end
                host.add_log(index, addresses[position], "hacker-elite:access-log.file-access", " ", 1, 0, "storage")
            end
        end
    end
    return nil
end

return {update = update}
