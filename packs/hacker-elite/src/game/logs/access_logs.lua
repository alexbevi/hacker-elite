-- SPDX-License-Identifier: GPL-3.0-or-later
local function append(computer, source, kind, suspicious, data)
    local slot = host.append(computer, host.now(), source, host.connection_owner(), kind, suspicious)
    if data ~= nil then host.set_data(computer, slot, 0, data) end
end

local function prepare()
    for c = 0, host.computer_count() - 1 do
        if not host.known(c) then host.capture_empty(c) end
    end
    return nil
end

local function connect()
    local complete, last = true, host.route_count() - 1
    for hop = 0, last do
        local c = host.route_computer(hop)
        if c == -1 then
            complete = false
        elseif hop == last then
            append(c, host.route_address(hop - 1), 2, 0)
        elseif hop == 0 then
            append(c, "LOCAL", 4, 0, host.route_address(hop + 1))
        else
            append(c, host.route_address(hop - 1), 5, 0, host.route_address(hop + 1))
        end
    end
    return complete
end

local function login(name, security)
    local last = host.route_count() - 1
    local c = host.route_computer(last)
    if c == -1 then return false end
    append(c, host.route_address(last - 1), 1, 0, host.login_text(name, security))
    return true
end

local function disconnect(tracing, traced)
    local last = host.route_count() - 1
    local c = host.route_computer(last)
    if c == -1 then return false end
    local source, suspicious = host.route_address(last - 1), 0
    if tracing and not traced then
        suspicious = 1
        for slot = host.count(c) - 1, 0, -1 do
            if host.present(c, slot) then
                if host.date(c, slot) + 300 < host.now() then break end
                if host.type(c, slot) == 2 and host.owner(c, slot) == host.connection_owner() and host.source(c, slot) == source then
                    host.mark_suspicious(c, slot, 1)
                    suspicious = 0
                    break
                end
            end
        end
    end
    append(c, source, 3, suspicious)
    return true
end

local function password()
    local last = host.route_count() - 1
    local c = host.route_computer(last)
    if c == -1 then return false end
    append(c, host.route_address(last - 1), 1, 0, host.password_text())
    return true
end

local function file_server()
    local last = host.route_count() - 1
    local c = host.route_computer(last)
    if c == -1 then return false end
    append(c, host.route_address(last - 1), 1, 0, host.file_server_text())
    return true
end

local function file_row()
    local last = host.route_count() - 1
    local c = host.route_computer(last)
    if c == -1 or not host.known(c) then return false end
    append(c, host.route_address(last - 1), 1, 0, host.file_row_text())
    return true
end

local function records()
    local last = host.route_count() - 1
    local c = host.route_computer(last)
    if c == -1 then return false end
    append(c, host.route_address(last - 1), 1, 0, host.records_text())
    return true
end

local function record_commit(ordinal)
    local last = host.route_count() - 1
    local c = host.route_computer(last)
    if c == -1 then return false end
    append(c, host.route_address(last - 1), 1, 0, host.record_commit_text(ordinal))
    return true
end

local function console()
    local last = host.route_count() - 1
    local c = host.route_computer(last)
    if c == -1 then return false end
    append(c, host.route_address(last - 1), 1, 0, host.console_text())
    return true
end

return {console = console, prepare = prepare, connect = connect, login = login, password = password,
        file_server = file_server, file_row = file_row, disconnect = disconnect, records = records,
        record_commit = record_commit}
