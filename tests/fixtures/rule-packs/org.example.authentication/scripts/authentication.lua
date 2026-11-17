-- SPDX-License-Identifier: GPL-3.0-or-later
local internal_operations = {
    ["news.read"] = true, ["missions.list"] = true, ["software.purchase"] = true,
    ["gateway.exchange"] = true, ["rankings.read"] = true, ["help.read"] = true,
}
local function account(address, name, registered_name, registered_code)
    if address == "128.185.0.8" and name == registered_name then return registered_code, 8, 300
    elseif address == "128.185.0.4" and name == "tester" then return "practice", 7, 30 end
end
return {
    password = function(c) host.deny(); return nil end,
    cypher = function() host.deny(); return nil end,
    connection = function() return "allowed" end,
    authenticate = function(address, name, code, registered_name, registered_code)
        local password, security = account(address,name,registered_name,registered_code)
        if password ~= nil and password == code then host.grant(name,security) else host.deny() end
        return nil
    end,
    credential = function(address, name, registered_name, registered_code)
        local code, security, difficulty = account(address,name,registered_name,registered_code)
        if code ~= nil then host.credential(name,code,security,difficulty) else host.deny() end
        return nil
    end,
    permits = function(address, name, security, operation)
        if address == "128.185.0.4" then
            return security <= 10 and (operation == "files.list" or operation == "console.open")
        end
        return address == "128.185.0.8" and internal_operations[operation] == true and security <= 10
    end,
}
