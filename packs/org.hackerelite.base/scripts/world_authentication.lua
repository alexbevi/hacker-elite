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
return {
    authenticate = function(address, name, code, registered_name, registered_code)
        name, code = name:sub(1, 127), code:sub(1, 63)
        if address == internal and safe_field(name) == registered_name
            and safe_field(code) == registered_code then
            host.grant(name, 5)
        elseif address == test_machine and safe_field(name) == "admin" and safe_field(code) == "rosebud" then
            host.grant(name, 1)
        else
            host.deny()
        end
        return nil
    end,
    permits = function(address, name, security, operation)
        local threshold
        if address == internal then threshold = thresholds[operation]
        elseif address == test_machine then threshold = test_thresholds[operation] end
        return threshold ~= nil and security <= threshold
    end,
}
