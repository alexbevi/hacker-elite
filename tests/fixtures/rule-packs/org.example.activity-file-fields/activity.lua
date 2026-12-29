-- SPDX-License-Identifier: GPL-3.0-or-later

local function update(computers)
    host.random(0, 999)
    local inserted = host.add_file(1, "backup-tool", 3, 2, 4, 5, 2.25, 6)
    if not inserted then
        assert(host.add_log(1, 1, "hacker-elite:access-log.file-access"))
    end

    if computers == 2 then
        host.add_file(2, "invalid-encryption", 2, 1, -1, 0, 1.0, 0)
    elseif computers == 3 then
        host.add_file(2, "empty-ambient", 0, 1, 0, 0, 1.0, 0)
    elseif computers == 4 then
        host.add_file(2, "version-overflow", 2, 1, 0, 0, 1000.000001, 0)
    elseif computers == 5 then
        host.add_file(2, "category-overflow", 2, 1, 0, 0, 1.0, 2147483648)
    end
    return nil
end

return {update = update}
