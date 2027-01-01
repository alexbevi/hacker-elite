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
    ["help.read"] = 10, ["campaign.versions.read"] = 10, ["host.admin"] = 1,
    ["files.list"] = 1, ["logs.read"] = 1,
}
local test_thresholds = { ["files.list"] = 10, ["logs.read"] = 10, ["console.open"] = 10 }
local company_thresholds = {
    ["files.list"] = 10, ["records.read"] = 10, ["links.list"] = 10,
    ["host.admin"] = 1, ["logs.read"] = 1, ["console.open"] = 1,
}
local function account(address, name, registered_name, registered_code, matching_code)
    if host.computer_type() >= 0 then
        for i = 0, host.account_count() - 1 do
            if host.account_name(i) == name then
                local code = host.account_code(i)
                if matching_code == nil or code == matching_code then
                    return code, host.account_security(i), host.login_difficulty()
                end
            end
        end
        return nil
    end
    if host.initialized_known() then return nil end
    if address == internal and name == registered_name then
        return registered_code, 5, 300
    elseif address == test_machine and name == "admin" then
        return "rosebud", 1, 30
    end
end
return {
    connection = function(address, source_address, company, source_company, running, externally_open)
        if not running then return "offline" end
        if not externally_open and company ~= source_company then return "private" end
        return "allowed"
    end,
    authenticate = function(address, name, code, registered_name, registered_code)
        name, code = name:sub(1, 127), code:sub(1, 63)
        local checked_code = safe_field(code)
        local password, security = account(address, safe_field(name), registered_name, registered_code, checked_code)
        if password ~= nil and checked_code == password then host.grant(name, security)
        else host.deny() end
        return nil
    end,
    credential = function(address, name, registered_name, registered_code)
        local code, security, difficulty = account(address, safe_field(name), registered_name, registered_code)
        if code ~= nil then host.credential(name, code, security, difficulty)
        else host.deny() end
        return nil
    end,
    cypher = function(unlocked)
        if host.cypher_known() and unlocked == 0 then host.grant("Admin", 1)
        else host.deny() end
        return nil
    end,
    password = function(code)
        if host.password_known() and code == host.password_code() then host.grant("Admin", 1)
        else host.deny() end
        return nil
    end,
    permits = function(address, name, security, operation)
        local threshold
        local role = host.computer_role()
        if role == "file-server" then return operation == "files.list" end
        if role == "uplink-internal" then threshold = thresholds[operation]
        elseif role == "uplink-test" then threshold = test_thresholds[operation]
        elseif role == "lan-main-server" then
            threshold = ({["files.list"]=3, ["logs.read"]=1, ["console.open"]=1})[operation]
        elseif role == "lan-log-server" then
            threshold = operation == "logs.read" and 1 or nil
        elseif role == "criminal" then
            threshold = ({["records.read"]=10, ["logs.read"]=1, ["host.admin"]=1})[operation]
        elseif role == "internic" then
            threshold = (operation == "logs.read" or operation == "host.admin") and 10 or nil
        elseif role == "stock-market" then
            threshold = ({["records.read"]=3, ["logs.read"]=1, ["stocks.browse"]=10, ["stocks.trade"]=9, ["host.admin"]=1})[operation]
        elseif role == "introversion" then
            threshold = ({["records.read"]=3, ["logs.read"]=1, ["project.read"]=10})[operation]
        elseif role == "protovision" then
            threshold = ({["records.read"]=3, ["logs.read"]=1, ["games.browse"]=1})[operation]
        elseif role == "plot-personal" then
            threshold = (operation == "personal.browse" or operation == "files.list") and 10 or nil
        elseif role == "ocp-notice" or role == "sjgames-notice" or role == "uplink-credits" then
            threshold = ({["records.read"]=3, ["logs.read"]=1})[operation]
        elseif role == "player-bank" then
            threshold = (operation == "bank.account.read" or operation == "bank.account.manage" or operation == "bank.statement.read" or operation == "records.read" or
                operation == "logs.read" or operation == "host.admin") and 10 or nil
        elseif role ~= "" then threshold = nil
        elseif host.computer_type() >= 0 then
            if host.computer_type() == 2 then threshold = company_thresholds[operation]
            elseif host.computer_type() == 4 then
                threshold = ({["files.list"]=3, ["logs.read"]=1, ["console.open"]=1})[operation]
            elseif host.computer_type() == 0 then
                threshold = ({["records.read"]=3, ["logs.read"]=1})[operation]
            elseif host.computer_type() == 8 then
                threshold = (operation == "bank.account.read" or operation == "bank.account.manage" or operation == "bank.statement.read" or operation == "records.read" or
                    operation == "logs.read" or operation == "host.admin") and 10 or nil
            end
        elseif not host.initialized_known() then
            if address == internal then threshold = thresholds[operation]
            elseif address == test_machine then threshold = test_thresholds[operation] end
        end
        return threshold ~= nil and security <= threshold
    end,
}
