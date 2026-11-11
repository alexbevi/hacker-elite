-- SPDX-License-Identifier: GPL-3.0-or-later
local internal = "128.185.0.8"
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
return {
    authenticate = function(address, name, code, registered_name, registered_code)
        name, code = name:sub(1, 127), code:sub(1, 63)
        if address == internal and safe_field(name) == registered_name
            and safe_field(code) == registered_code then
            host.grant(name, 5)
        else
            host.deny()
        end
        return nil
    end,
    permits = function(address, name, security, operation)
        local threshold = thresholds[operation]
        return address == internal and threshold ~= nil and security <= threshold
    end,
}
