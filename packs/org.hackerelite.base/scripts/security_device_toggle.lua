-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    decide = function(kind, enabled, bypassed, proxy_running, other_monitor_running)
        if proxy_running then return "denied" end
        if other_monitor_running or (kind == 4 and not enabled and not bypassed) then
            return "trace"
        end
        return "toggle"
    end
}
