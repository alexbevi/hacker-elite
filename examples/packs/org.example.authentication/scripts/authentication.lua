-- SPDX-License-Identifier: GPL-3.0-or-later
local internal_operations = {
    ["news.read"] = true, ["missions.list"] = true, ["software.purchase"] = true,
    ["gateway.exchange"] = true, ["rankings.read"] = true, ["help.read"] = true,
}
return {
    authenticate = function(address, name, code, registered_name, registered_code)
        if address == "128.185.0.8" and name == registered_name and code == registered_code then
            host.grant(name, 8)
        elseif address == "128.185.0.4" and name == "tester" and code == "practice" then
            host.grant(name, 7)
        else
            host.deny()
        end
        return nil
    end,
    permits = function(address, name, security, operation)
        if address == "128.185.0.4" then
            return security <= 10 and (operation == "files.list" or operation == "console.open")
        end
        return address == "128.185.0.8" and internal_operations[operation] == true and security <= 10
    end,
}
