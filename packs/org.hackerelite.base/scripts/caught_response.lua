-- SPDX-License-Identifier: GPL-3.0-or-later
return {respond=function(action, player)
    if action & 2 ~= 0 then
        host.warning("org.hackerelite.base:caught.warning.subject", "org.hackerelite.base:caught.warning.body")
        host.change_codes()
    end
    if action & 4 ~= 0 then
        if player then return "unsupported" end
        host.change_codes()
    end
    return "prepared"
end}
