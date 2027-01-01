-- SPDX-License-Identifier: GPL-3.0-or-later
return {admit=function()
    if not host.player_account(0) and host.player_account(1) and host.actor_player() then
        host.schedule(host.now() + 120)
    end
    return nil
end}
