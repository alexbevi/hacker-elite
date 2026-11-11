-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    authenticate = function(address, name, code, registered_name, registered_code)
        if address == "128.185.0.8" and name == registered_name and code == registered_code then
            host.grant(name, 8)
        else
            host.deny()
        end
        return nil
    end,
    permits = function(address, name, security, operation)
        return address == "128.185.0.8" and operation ~= "hardware.purchase"
            and operation ~= "host.admin" and security <= 10
    end,
}
