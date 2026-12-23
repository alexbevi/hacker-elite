-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    register = function(name, password, confirmation)
        if password ~= confirmation then return false end
        host.accept(host.utf8_prefix(name, 32), host.utf8_prefix(password, 32), 3)
        return true
    end,
}
