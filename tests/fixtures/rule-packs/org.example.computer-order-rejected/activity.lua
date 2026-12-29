-- SPDX-License-Identifier: GPL-3.0-or-later

local function update(computers)
    local index = host.visit_computer(1, "storage")
    host.random(0, 999)
    assert(host.add_file(index, "discarded", 1))
    if computers == 1 then host.visit_computer(2, "storage") end
    if computers == 3 then host.visit_computer(1, "storage") end
    if computers == 4 then host.add_file(2, "unvisited", 1) end
    return nil
end

return {update = update}
