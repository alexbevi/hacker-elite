-- SPDX-License-Identifier: GPL-3.0-or-later

local function update(computers)
    for position = computers, 1, -1 do
        local index = host.visit_computer(position, "storage")
        local draw = host.random(0, 999)
        assert(host.add_file(index, "visit-" .. draw, 1))
    end
    return nil
end

return {update = update}
