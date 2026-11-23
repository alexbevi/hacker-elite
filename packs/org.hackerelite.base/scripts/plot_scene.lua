-- SPDX-License-Identifier: GPL-3.0-or-later
local excluded = {Player=true, Government=true, Uplink=true, ["Sample Company"]=true,
    ARC=true, Arunmor=true, ["Darwin Research Associates"]=true}

local function admits(act, scene)
    return scene == 1 and (act == 12 or act == 13)
end

local function delivery_company()
    local pool, eligible = {}, false
    for position = 1, host.company_count() do
        local company = host.company_index(position)
        local name = host.company_name(company)
        pool[position] = not excluded[name] and host.company_type(company) ~= 0 and name
        eligible = eligible or pool[position] ~= false
    end
    if not eligible then return nil end
    local company
    repeat company = pool[host.random(1, #pool)] until company
    return company
end

local function account_password()
    local bytes, words, start = host.delivery_wordlist(), {}, nil
    for i = 1, #bytes + 1 do
        local byte = string.byte(bytes, i)
        if byte == 0 then error("NUL in delivery password pool") end
        if byte == nil or byte == 32 or (byte >= 9 and byte <= 13) then
            if start then
                words[#words + 1] = string.sub(bytes, start, i - 1)
                start = nil
            end
        elseif not start then
            start = i
        end
    end
    if #words == 0 then error("Empty delivery password pool") end
    local capacity = 100 * ((#words + 99) // 100)
    local slot
    repeat slot = host.random(1, capacity) until slot <= #words
    return words[slot]
end

local function run(date, act, scene)
    if not admits(act, scene) then error("Scene handler is unavailable") end
    if act == 13 then
        for _ = 1, 5 do host.set_random_person_status(2) end
        host.news(0, "org.hackerelite.base:plot.directory.losses-headline",
            "org.hackerelite.base:plot.directory.losses-details")
        return nil
    end
    if host.special_completed(10) ~= 0 or host.special_assigned(10) then return nil end
    local company = delivery_company()
    if not company then return nil end
    local address = host.delivery_server(company)
    local password = account_password()
    local letters = {}
    for i = 4, 1, -1 do letters[i] = string.char(97 + host.random(0, 25)) end
    local login = "temp" .. table.concat(letters)
    host.delivery_account(address, login, password, 3)
    host.assign_special_delivery(10, 0, 10, "internal@" .. company .. ".net",
        "org.hackerelite.base:world.company.name", "org.hackerelite.base:plot.directory.assignment",
        "org.hackerelite.base:plot.directory.briefing", address, login, password)
    return nil
end

return {admits=admits, run=run}
