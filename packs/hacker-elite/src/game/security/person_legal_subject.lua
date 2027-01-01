-- SPDX-License-Identifier: GPL-3.0-or-later

local function is_player(name, registered_name)
    return name == "PLAYER" or name == registered_name
end

return {is_player = is_player}
