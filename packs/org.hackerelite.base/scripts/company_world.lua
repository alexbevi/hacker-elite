-- SPDX-License-Identifier: GPL-3.0-or-later
-- Supported population and native differences: docs/evidence/ordinary-missions.md.
local prefix = "org.hackerelite.base:world."
local number, integer = host.ext_number, host.ext_integer
local add, sub, mul, div = host.ext_add, host.ext_sub, host.ext_mul, host.ext_div
local truncate, compare = host.ext_truncate, host.ext_compare

local function tokens(path, remove_last)
    local bytes, result, start = host.resource(path), {}, nil
    for i = 1, #bytes + 1 do
        local b = string.byte(bytes, i)
        local space = b == nil or b == 32 or (b >= 9 and b <= 13)
        if space then
            if start then result[#result + 1] = string.sub(bytes, start, i - 1); start = nil end
        elseif not start then start = i end
    end
    if remove_last then table.remove(result) end
    if #result == 0 then error("Empty company-world token pool") end
    return result
end

local function normal(mean, variation)
    local sum, last = 0.0
    local scale = number(0x1p-31)
    for _ = 1, 12 do
        last = add(mul(integer(host.random31()), scale), number(sum))
        sum = host.ext_store_float(last)
    end
    mean, variation = number(mean), number(variation)
    local value = add(mul(div(variation, integer(3)), sub(last, integer(6))), mean)
    local low, high = sub(mean, variation), add(mean, variation)
    if compare(value, low) < 0 then value = low end
    if compare(value, high) > 0 then value = high end
    return value
end

local function location()
    local x, y
    for _ = 1, 33 do
        repeat x, y = host.random(0, 592), host.random(0, 313) until host.land(x, y)
        if not host.occupied(x, y, 1) then break end
    end
    local d, c, b, a = host.random(0, 999), host.random(0, 999), host.random(0, 999), host.random(0, 999)
    return string.format("%d.%d.%d.%d", a, b, c, d), x, y
end

local function initialize()
    host.world()
    local a, b = tokens("data/companya.txt", true), tokens("data/companyb.txt", true)
    local passwords = tokens("data/wordlist.txt", false)
    local function name()
        if #a == 0 then a = tokens("data/companya.txt", true) end
        local ai = host.random(1, #a)
        local bi = host.random(1, #b)
        local value = a[ai] .. " " .. b[bi]
        if #value > 63 then error("Company name exceeds native capacity") end
        table.remove(a, ai)
        return value
    end
    for _ = 1, 30 do
        name()
        local company = name()
        local size = truncate(number(host.ext_store_float(normal(20.0, 20.0))))
        local growth = truncate(number(host.ext_store_float(normal(10.0, 20.0))))
        local alignment = truncate(normal(0.0, 50.0))
        local public, px, py = location()
        local public_speed = truncate(normal(-1.0, -0x1.99999ap-4))
        host.computer(public, company .. " Public Access Server", company,
            prefix .. "computer.public", prefix .. "company.name", px, py, true, 1, true,
            1, public_speed, 0, 0, true, true)
        host.revelation_version(public, 0.0)
        local internal, ix, iy = location()
        local speed = truncate(normal(15.0, 1.5))
        local action = size < 5 and 3 or size < 12 and 5 or 9
        local difficulty = truncate(normal(45.0, 6.75))
        host.computer(internal, company .. " Internal Services Machine", company,
            prefix .. "computer.internal", prefix .. "company.name", ix, iy, true, 1, true,
            2, speed, action, difficulty, true, true)
        host.revelation_version(internal, 0.0)
        for _, system in ipairs({{1, 4}, {8, 1}, {10, 2}}) do
            if size > system[1] then
                host.system(internal, system[2], math.max(1, math.min(5, (size - system[1]) // 3)), true)
            end
        end
        local capacity = truncate(normal(100.0, 40.0))
        host.bank(internal, capacity)
        host.account(internal, "admin", passwords[host.random(1, #passwords)], 1)
        host.company(company, "internal@" .. company .. ".net", public, 2, size, growth, alignment, false)
    end
    return nil
end
local function file_server(company)
    local name = company .. " File Server"
    local existing = host.computer_named(name)
    if existing ~= "" then return existing end
    local address, x, y = location()
    host.computer(address, name, company, prefix .. "computer.file-server", prefix .. "company.name",
        x, y, false, 1, false, 0, 0, 1, 1, true, true)
    host.revelation_version(address, 0.0)
    host.bank(address, 100)
    return address
end
local function background_files(address, company, variation)
    host.bank(address, truncate(normal(100.0, 40.0)))
    local count = truncate(normal(10.0, 5.0))
    for _ = 1, count do
        local kind = host.random(1, 2)
        local bytes = truncate(normal(6.0, variation))
        local encryption, compression = host.random(0, 1), host.random(0, 1)
        local suffix = host.random(0, 99998)
        local title = #company < 3 and company or string.sub(company, 1, 3) ..
            (kind == 1 and "-data-" or "-prog-") .. suffix
        if compression ~= 0 then compression = host.random(0, 4) end
        if encryption ~= 0 then encryption = host.random(0, 4) end
        host.file(address, title, kind, bytes, encryption, compression, 1.0, 0)
    end
end

local function background_logs(address)
    local logs = host.random(0, 9)
    for _ = 1, logs do
        local source = host.location_address(host.random(1, host.location_count()))
        host.log(address, host.world_date(), source, " ", 1, 0,
            "org.hackerelite.base:access-log.file-access")
    end
end

local function internal_services(company)
    local address, x, y = location()
    local size = host.company_size()
    local speed = truncate(normal(15.0, 1.5))
    local action = size < 5 and 3 or size < 12 and 5 or 9
    local difficulty = truncate(normal(45.0, 6.75))
    host.computer(address, company .. " Internal Services Machine", company,
        prefix .. "computer.internal", prefix .. "company.name", x, y, true, 1,
        company ~= "Government", 2, speed, action, difficulty, true, true)
    host.revelation_version(address, 0.0)
    for _, system in ipairs({{1, 4}, {8, 1}, {10, 2}}) do
        if size > system[1] then
            host.system(address, system[2], math.max(1, math.min(5, (size - system[1]) // 3)), true)
        end
    end
    background_files(address, company, 6.0)
    background_logs(address)
    local passwords = tokens("data/wordlist.txt", false)
    host.account(address, "admin", passwords[host.random(1, #passwords)], 1)
    return address
end
local function complex_password()
    local passwords = tokens("data/wordlist.txt", false)
    if #passwords[host.random(1, #passwords)] > 8 then error("Discarded password exceeds native capacity") end
    local word, buffer = passwords[host.random(1, #passwords)], {}
    for i = 1, 8 do buffer[i] = string.byte(word, i) or 0 end
    for _ = 1, host.random(0, 4) do
        local index = host.random(1, 8)
        buffer[index] = 97 + host.random(0, 25)
    end
    local password = {}
    for i = 1, 8 do
        if buffer[i] == 0 then break end
        password[#password + 1] = string.char(buffer[i])
    end
    return table.concat(password)
end

local function public_bank(company)
    local address, x, y = location()
    local previous = host.random(0, 999998)
    host.computer(address, company .. " International Bank", company,
        prefix .. "computer.bank", prefix .. "company.name", x, y, true, 1, true, 8, 5, 9, 100, true, true)
    host.revelation_version(address, 0.0)
    host.system(address, 1, 5, true)
    host.system(address, 4, 5, true)
    host.financial_bank(address, previous)
    host.password_challenge(address, complex_password(), 300)
    host.challenges(address)
    host.cypher(address, 300)
    host.challenge(address, "password", 10)
    host.challenge(address, "voice", 10)
    host.challenge(address, "cypher", 10)
    return address
end

local function lan_computer(company)
    local size = host.company_size()
    local level = size < 41 and size // 10 or 4
    if level ~= 0 then return "" end

    local address, x, y = location()
    -- Preserve the layout draw even when the selected branch is unavailable.
    if host.random(0, 6) ~= 0 then return "" end

    host.computer(address, company .. " Local Area Network", company,
        prefix .. "computer.lan", prefix .. "company.name", x, y, false, 1, true,
        0x40, 5, 9, 0, true, true)
    host.revelation_version(address, 0.0)
    host.system(address, 1, 5, true)
    host.system(address, 4, 5, true)

    local passwords = {"god", "admin", "password", "love", "secure"}
    local function easy_password()
        return passwords[host.random(1, #passwords)]
    end
    local nodes, links = {}, {}
    local function node(kind, nx, ny, visibility, password)
        local id = #nodes
        nodes[id + 1] = {kind = kind, x = nx, y = ny, visibility = visibility,
                          threshold = host.random(0, 1023), password = password or ""}
        return id
    end
    local function link(from, to)
        -- The temporary cluster draws a threshold again when merged into the computer.
        host.random(0, 1023)
        links[#links + 1] = {from, to}
    end

    local hub = node("hub", 10, 100, 0)
    local terminals = {}
    for i = 0, 3 do
        terminals[i + 1] = node("terminal", 10 + 50 * i, 200, 0, easy_password())
    end
    for _, terminal in ipairs(terminals) do link(hub, terminal) end
    local output = terminals[host.random(1, #terminals)]
    local router = node("router", -60, 0, 2)
    link(router, hub)
    host.password_challenge(address, easy_password(), 500)
    host.challenges(address)
    host.challenge(address, "password", 10)
    host.challenge(address, "voice", 10)
    local main = node("main-server", nodes[output + 1].x + 70, 320, 0)
    link(output, main)
    local turns = host.random(0, 3)

    host.lan(address)
    for _, system in ipairs(nodes) do
        for _ = 1, turns do system.x, system.y = 110 - (system.y - 200), 200 + (system.x - 110) end
        host.lan_node(address, system.kind, system.x, system.y, system.visibility, system.threshold, 1, system.password)
    end
    for _, edge in ipairs(links) do host.lan_link(address, edge[1], edge[2], 0, host.random(0, 1023), 1) end
    background_files(address, company, 4.0)
    background_logs(address)
    host.account(address, "admin", complex_password(), 1)
    return address
end

local function central_mainframe(company)
    local address, x, y = location()
    local speed = truncate(normal(5.0, 0.5))
    local difficulty = truncate(normal(80.0, 12.0))
    host.computer(address, company .. " Central Mainframe", company,
        prefix .. "computer.mainframe", prefix .. "company.name", x, y, false, 1,
        company ~= "Government", 4, speed, 9, difficulty, true, false)
    host.revelation_version(address, 0.0)
    local size = host.company_size()
    for _, system in ipairs({{1, 4}, {8, 1}, {10, 2}}) do
        host.system(address, system[2], math.max(1, math.min(5, (size - system[1]) // 3)), true)
    end
    host.challenges(address)
    host.challenge(address, "password", 10)
    host.challenge(address, "voice", 10)
    background_files(address, company, 4.0)
    background_logs(address)
    host.account(address, "admin", complex_password(), 1)
    return address
end
return {lan_computer=lan_computer, central_mainframe=central_mainframe, initialize=initialize, file_server=file_server, internal_services=internal_services, public_bank=public_bank}
