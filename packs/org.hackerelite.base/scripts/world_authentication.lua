-- SPDX-License-Identifier: GPL-3.0-or-later
local internal = "128.185.0.8"
local test_machine = "128.185.0.4"
local function safe_field(value)
    -- Pattern functions are excluded from the VM; inputs are already byte-bounded.
    local bytes = {}
    for i = 1, #value do
        local byte = value:sub(i, i)
        bytes[i] = byte == ";" and "." or byte
    end
    return table.concat(bytes)
end
local thresholds = {
    ["news.read"] = 10, ["missions.list"] = 10,
    ["software.purchase"] = 10, ["hardware.purchase"] = 10,
    ["gateway.exchange"] = 10, ["rankings.read"] = 10,
    ["help.read"] = 10, ["host.admin"] = 1,
}
local test_thresholds = { ["files.list"] = 10, ["logs.read"] = 10, ["console.open"] = 10 }
local function account(address, name, registered_name, registered_code)
    if address == internal and name == registered_name then
        return registered_code, 5, 300
    elseif address == test_machine and name == "admin" then
        return "rosebud", 1, 30
    end
end
return {
    authenticate = function(address, name, code, registered_name, registered_code)
        name, code = name:sub(1, 127), code:sub(1, 63)
        local password, security = account(address, safe_field(name), registered_name, registered_code)
        if password ~= nil and safe_field(code) == password then host.grant(name, security)
        else host.deny() end
        return nil
    end,
    credential = function(address, name, registered_name, registered_code)
        local code, security, difficulty = account(address, name, registered_name, registered_code)
        if code ~= nil then host.credential(name, code, security, difficulty)
        else host.deny() end
        return nil
    end,
    permits = function(address, name, security, operation)
        local threshold
        if address == internal then threshold = thresholds[operation]
        elseif address == test_machine then threshold = test_thresholds[operation] end
        return threshold ~= nil and security <= threshold
    end,
}
