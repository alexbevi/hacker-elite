-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    permits = function(security, source_player, proxy_running)
        if security > 10 then return "access-denied" end
        if not source_player and proxy_running then return "proxy-denied" end
        return "allowed"
    end,
}
