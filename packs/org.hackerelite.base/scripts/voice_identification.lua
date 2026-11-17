-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    authenticate = function(name)
        if not host.administrator_known() then error("Voice administrator is unknown") end
        if name == host.administrator_name() then host.grant("Admin", 1)
        else host.deny() end
        return nil
    end,
}
