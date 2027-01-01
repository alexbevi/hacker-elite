-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_services(kind)
    if kind == "decypher" then
        host.services("decypher", "decypher-panels")
    else
        host.services("progress-tools", "")
    end
    return nil
end

return {select = select_services}
