-- SPDX-License-Identifier: GPL-3.0-or-later

local function update(computers, locations)
    for index = 1, computers do
        if host.running(index) and host.has_files(index) then
            host.random(0, 999)
            if host.add_file(index, "custom-ambient", 3) then
                host.add_log(index, math.min(3, locations), "hacker-elite:access-log.file-access")
                return nil
            end
        end
    end
    return nil
end

return {update = update}
