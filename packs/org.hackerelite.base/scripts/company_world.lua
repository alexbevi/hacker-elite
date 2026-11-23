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

local function password_word(words)
    local capacity = ((#words + 99) // 100) * 100
    local slot
    repeat slot = host.random(1, capacity) until slot <= #words
    return words[slot]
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

local function map_position()
    local x, y
    for _ = 1, 33 do
        repeat x, y = host.random(0, 592), host.random(0, 313) until host.land(x, y)
        if not host.occupied(x, y, 1) then break end
    end
    return x, y
end

local function location()
    local x, y = map_position()
    local d, c, b, a = host.random(0, 999), host.random(0, 999), host.random(0, 999), host.random(0, 999)
    return string.format("%d.%d.%d.%d", a, b, c, d), x, y
end

local function access_terminal(company)
    local address, x, y = location()
    host.computer(address, company .. " Access Terminal", company,
        prefix .. "computer.access-terminal", prefix .. "company.name", x, y, true, 1, false,
        0, 20, 1, 0, true, true)
    host.revelation_version(address, 0.0)
    host.access_terminal(address)
end

local function company_dimensions()
    local size = truncate(number(host.ext_store_float(normal(20.0, 20.0))))
    local growth = truncate(number(host.ext_store_float(normal(10.0, 20.0))))
    local alignment = truncate(normal(0.0, 50.0))
    return size, growth, alignment
end

local function public_access(company)
    local public, px, py = location()
    local public_speed = truncate(normal(-1.0, -0x1.99999ap-4))
    host.computer(public, company .. " Public Access Server", company,
        prefix .. "computer.public", prefix .. "company.name", px, py, true, 1, true,
        1, public_speed, 0, 0, true, true)
    host.revelation_version(public, 0.0)
    return public
end

local function build_company(company, kind, size, growth, alignment, passwords)
    local public = public_access(company)
    local function register()
        host.company(company, "internal@" .. company .. ".net", public, kind, size, growth, alignment, false)
    end
    if host.create_internal_services then
        register()
        host.create_internal_services(company)
    else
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
        host.account(internal, "admin", password_word(passwords), 1)
        register()
    end
    host.create_mainframe(company)
    host.create_lan(company)
    for _ = 1, size // 20 do access_terminal(company) end
    host.initialize_stock(company)
end

local function create_company(name, kind, size, growth, alignment)
    host.world()
    local passwords = tokens("data/wordlist.txt", false)
    build_company(name, kind, size, growth, alignment, passwords)
    return nil
end

local function plot_officer()
    local eligible = {}
    for slot = 1, host.person_count() do
        if host.person_targetable(slot) and host.person_status(slot) == 0 then
            eligible[#eligible + 1] = slot
        end
    end
    if #eligible == 0 then return host.create_person() end
    return host.person_name(eligible[host.random(1, #eligible)])
end

local function plot_company(company, kind, size, alignment, terminals, cypher)
    host.company(company, "", "", kind, size, 10, alignment, false)
    local public = public_access(company)
    local internal = host.create_internal_services(company)
    local mainframe = host.create_mainframe(company)
    local lan = host.create_lan(company)
    local function officers(retire)
        host.set_officer(company, "director", plot_officer(), retire)
        host.set_officer(company, "administrator", plot_officer(), retire)
    end
    if cypher then
        host.mainframe_cypher(mainframe, cypher, 10)
        officers(true)
    end
    for _, address in ipairs({public, internal, mainframe, lan}) do host.retire_computer(address) end
    for _ = 1, terminals do access_terminal(company) end
    if not cypher then officers(false) end
    host.attach_mailbox(company, public, "internal@" .. company .. ".net")
    host.initialize_stock(company)
end

local function plot_companies()
    host.world()
    plot_company("ARC", 2, 50, -100, 8, 600)
    local address, x, y = location()
    host.computer(address, "Andromeda Access Terminal", "ARC", prefix .. "population.identity",
        prefix .. "company.name", x, y, true, 1, false, 0, 20, 1, 0, true, true)
    host.revelation_version(address, 0.0)
    plot_company("Arunmor", 2, 50, 0, 8, 600)
    plot_company("Darwin Research Associates", 4, 20, 0, 3)
    return nil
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
        local size, growth, alignment = company_dimensions()
        build_company(company, 2, size, growth, alignment, passwords)
    end
    if host.capture_company_naming_pools then
        host.capture_company_naming_pools(table.concat(a, "\n"), table.concat(b, "\n"))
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
        local source = host.location_index_address(host.random(1, host.location_count()))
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
    host.account(address, "admin", password_word(passwords), 1)
    return address
end
local function complex_password(passwords)
    if #password_word(passwords) > 8 then error("Discarded password exceeds native capacity") end
    local word, buffer = password_word(passwords), {}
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
    host.password_challenge(address, complex_password(tokens("data/wordlist.txt", false)), 300)
    host.challenges(address)
    host.cypher(address, 300)
    host.challenge(address, "password", 10)
    host.challenge(address, "voice", 10)
    host.challenge(address, "cypher", 10)
    return address
end

local upper_lan_layouts = {
    {
        nodes = {
            {"hub", 0, 0, 1}, {"authentication", 0, 1, 2}, {"lock", 0, 2, 2},
            {"hub", 1, 2, 2}, {"authentication", 1, 3, 3}, {"lock", 2, 2, 3},
            {"hub", 3, 2, 2}, {"lock", 3, 3, 2}, {"isolation-bridge", 4, 2, 3},
            {"lock", 4, 3, 3}, {"hub", 3, 4, 3}, {"main-server", 4, 4, 3},
            {"terminal", 2, 0, 1},
        },
        links = {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {3, 5}, {5, 6}, {6, 7}, {6, 8}, {7, 8}, {8, 9}, {9, 10}, {10, 11}, {0, 12}},
        authentication = {{1, 2}, {4, 5}},
        open = {7},
        bridge = {8, 7, 9},
    },
    {
        nodes = {
            {"hub", 0, 0, 1}, {"terminal", 1, 0, 1}, {"authentication", 0, 1, 2}, {"lock", 0, 2, 2},
            {"hub", 1, 2, 2}, {"authentication", 1, 3, 3}, {"terminal", 2, 2, 2},
            {"hub", 3, 3, 2}, {"lock", 4, 3, 3}, {"modem", 3, 1, 3},
            {"main-server", 4, 4, 3}, {"terminal", 2, 4, 3},
        },
        links = {{0, 1}, {0, 2}, {2, 3}, {3, 4}, {4, 5}, {4, 6}, {6, 11}, {9, 7}, {7, 8}, {8, 10}},
        authentication = {{2, 3}, {5, 8, {6}}},
        dial_up_note = {1, 9},
    },
    {
        nodes = {
            {"hub", 1, 0, 1}, {"terminal", 0, 0, 2}, {"radio-transmitter", 2, 0, 2},
            {"radio-receiver", 0, 2, 1}, {"authentication", 0, 3, 2}, {"lock", 0, 4, 3},
            {"radio-receiver", 2, 2, 1}, {"authentication", 2, 3, 3}, {"lock", 2, 4, 3},
            {"radio-receiver", 4, 2, 1}, {"authentication", 4, 3, 3}, {"lock", 4, 4, 3},
            {"main-server", 4, 0, 1}, {"hub", 3, 0, 2},
        },
        links = {{0, 1}, {0, 2}, {0, 13}, {13, 12}, {3, 4}, {4, 5}, {6, 7}, {7, 8}, {9, 10}, {10, 11}},
        authentication = {{4, 5}, {7, 8}, {10, 11}},
        guards = {5, 8, 11},
        radio_note = {1, {3, 6, 9}},
    },
    {
        nodes = {
            {"hub", 0, 0, 1}, {"terminal", 1, 0, 1}, {"authentication", 0, 1, 2}, {"lock", 0, 2, 3},
            {"hub", 1, 2, 2}, {"authentication", 1, 3, 3}, {"lock", 2, 2, 3}, {"terminal", 3, 2, 3},
            {"radio-transmitter", 3, 1, 3}, {"radio-receiver", 4, 3, 3}, {"hub", 3, 4, 2},
            {"lock", 4, 4, 3}, {"authentication", 2, 4, 3}, {"main-server", 4, 5, 3},
        },
        links = {{0, 1}, {0, 2}, {0, 3}, {3, 4}, {4, 5}, {4, 6}, {6, 7}, {6, 8}, {9, 10}, {10, 11}, {10, 12}, {11, 13}},
        authentication = {{2, 3, {1}}, {5, 6}, {12, 11}},
        radio_note = {7, {9}},
    },
}

local function lan_computer(company)
    local size = host.company_size()
    local level = math.min(size < 0 and -((-size) // 10) or size // 10, 4)
    if level < 0 then error("Company size has no native LAN level") end

    local address, x, y = location()
    local choice = host.random(0, ({6, 5, 3, 3, 3})[level + 1])

    host.computer(address, company .. " Local Area Network", company,
        prefix .. "computer.lan", prefix .. "company.name", x, y, false, 1, true,
        0x40, 5, 9, 0, true, true)
    host.revelation_version(address, 0.0)
    host.system(address, 1, 5, true)
    host.system(address, 4, 5, true)

    local passwords = {"god", "admin", "password", "love", "secure"}
    local words = tokens("data/wordlist.txt", false)
    local function easy_password()
        return passwords[host.random(1, #passwords)]
    end
    local function regular_password()
        return password_word(words)
    end
    local function password_for_strength(strength)
        if strength == 1 then return easy_password() end
        if strength == 2 then return regular_password() end
        return complex_password(words)
    end
    local nodes, links = {}, {}
    local function node(kind, nx, ny, difficulty, password, visibility)
        local id = #nodes
        nodes[id + 1] = {kind = kind, x = nx, y = ny, difficulty = difficulty, visibility = visibility or 0,
                          threshold = host.random(0, 1023), password = password or ""}
        return id
    end
    local function link(from, to)
        -- The temporary cluster draws a threshold again when merged into the computer.
        host.random(0, 1023)
        links[#links + 1] = {from, to}
    end

    local function auth_gate(id, lock, subnets)
        local system = nodes[id + 1]
        system.auth_lock = lock
        system.valid_subnets = subnets
    end
    local function isolation_bridge(id, first, second)
        nodes[id + 1].bridge_locks = {first, second}
    end
    local function open_lock(id)
        nodes[id + 1].open = true
    end
    local function main_server(nx, ny, strength, guards)
        host.password_challenge(address, password_for_strength(strength), 500)
        host.challenges(address)
        host.challenge(address, "password", 10)
        host.challenge(address, "voice", 10)
        local id = node("main-server", nx, ny, strength)
        nodes[id + 1].main_server_guards = guards
        return id
    end
    local radio_channels = {}
    local function set_receiver_frequency(receiver)
        local ghz
        repeat
            ghz = host.random(140, 179)
        until not radio_channels[ghz]
        radio_channels[ghz] = true
        nodes[receiver + 1].receiver_frequency = ghz * 10 + host.random(0, 9)
    end
    local function dial_up_modem(nx, ny, difficulty)
        local dial_x, dial_y = map_position()
        local digits = {}
        -- Native builds the number from right to left.
        for i = 10, 1, -1 do digits[i] = tostring(host.random(0, 9)) end
        local number = "0" .. table.concat(digits, "", 1, 4) .. "-" .. table.concat(digits, "", 5)
        local password = difficulty == 2 and regular_password() or complex_password(words)
        local modem = node("modem", nx, ny, difficulty, password)
        nodes[modem + 1].dial_up = {number = number, x = dial_x, y = dial_y}
        return modem
    end

    local function level_zero()
        local input, output, lock
        if choice ~= 6 then
            input = node("hub", (choice == 1 or choice == 3 or choice == 5) and 110 or 10, 100, 1)
        end
        if choice == 0 then
            local terminals = {}
            for i = 0, 3 do
                terminals[i + 1] = node("terminal", 10 + 50 * i, 200, 1, easy_password())
            end
            for _, terminal in ipairs(terminals) do link(input, terminal) end
            output = terminals[host.random(1, #terminals)]
        elseif choice == 1 then
            lock = node("lock", 50, 200, 2)
            local auth = node("authentication", 150, 200, 2, regular_password())
            auth_gate(auth, lock)
            link(input, lock)
            link(input, auth)
        elseif choice == 2 then
            lock = node("lock", 190, 260, 2)
            local auth = node("authentication", 10, 240, 2, regular_password())
            auth_gate(auth, lock)
            link(input, lock)
            link(lock, auth)
            link(input, auth)
        elseif choice == 3 then
            lock = node("lock", 190, 200, 1)
            local second_lock = node("lock", 110, 280, 2)
            local bridge = node("isolation-bridge", 197, 273, 2)
            local terminal = node("terminal", 10, 200, 1, easy_password())
            open_lock(lock)
            isolation_bridge(bridge, lock, second_lock)
            link(input, lock)
            link(lock, bridge)
            link(input, terminal)
            link(terminal, second_lock)
            link(second_lock, bridge)
            output = second_lock
        elseif choice == 4 then
            local auth = node("authentication", 110, 100, 2, regular_password())
            lock = node("lock", 190, 100, 2)
            local terminal = node("terminal", 10, 260, 1, easy_password())
            auth_gate(auth, lock)
            link(input, auth)
            link(auth, lock)
            link(input, terminal)
        elseif choice == 5 then
            local valid_subnets = {}
            for i = 1, 3 do
                valid_subnets[i] = node("terminal", 10, 100 + 66 * i, 1, easy_password())
            end
            output = node("terminal", 170, 200, 1, easy_password())
            nodes[output + 1].valid_subnets = valid_subnets
            for _, terminal in ipairs(valid_subnets) do link(input, terminal) end
            link(input, output)
        else
            lock = node("lock", 10, 100, 1)
            local bridge = node("isolation-bridge", 10, 200, 2)
            local second_lock = node("lock", 190, 200, 2)
            local modem = dial_up_modem(110, 260, 2)
            open_lock(lock)
            isolation_bridge(bridge, lock, second_lock)
            link(lock, bridge)
            link(bridge, second_lock)
            link(bridge, modem)
            input, output = lock, second_lock
        end
        return input, output or lock
    end

    local function level_one()
        if choice == 0 then
            local input = node("hub", 146, 100, 1)
            local hub = node("hub", 10, 236, 1)
            local auth = node("authentication", 146, 315, 2, regular_password())
            local lock = node("lock", 265, 315, 2)
            local terminals = {}
            for _, ny in ipairs({166, 216, 266}) do
                terminals[#terminals + 1] = node("terminal", 146, ny, 1, easy_password())
            end
            auth_gate(auth, lock, terminals)
            link(input, hub)
            link(hub, auth)
            link(input, lock)
            link(lock, auth)
            for _, terminal in ipairs(terminals) do link(hub, terminal) end
            return input, lock
        elseif choice == 1 then
            local input = node("hub", 146, 100, 1)
            local first = node("lock", 10, 236, 1)
            local auth = node("authentication", 146, 236, 2, regular_password())
            local second = node("lock", 265, 335, 1)
            local bridge = node("isolation-bridge", 146, 335, 2)
            auth_gate(auth, first)
            isolation_bridge(bridge, first, second)
            link(input, first)
            link(input, auth)
            link(first, bridge)
            link(input, second)
            link(second, bridge)
            return input, second
        elseif choice == 3 then
            local input = node("hub", 20, 100, 1)
            local terminal = node("terminal", 108, 100, 1, easy_password())
            local auth = node("authentication", 108, 188, 2, regular_password())
            local lock = node("lock", 108, 276, 2)
            local hub = node("hub", 196, 276, 2)
            local transmitter = node("radio-transmitter", 196, 100, 2)
            local service = node("terminal", 196, 364, 1, easy_password())
            local decoy = node("radio-receiver", 20, 364, 2)
            local receiver = node("radio-receiver", 284, 188, 3)
            set_receiver_frequency(decoy)
            set_receiver_frequency(receiver)
            nodes[terminal + 1].terminal_radios = {receiver}
            auth_gate(auth, lock)
            link(input, terminal)
            link(terminal, auth)
            link(auth, lock)
            link(lock, hub)
            link(hub, transmitter)
            link(hub, service)
            return input, receiver
        elseif choice == 4 then
            local input = node("hub", 28, 110, 1)
            local transmitter = node("radio-transmitter", 28, 202, 1)
            local terminal = node("terminal", 120, 110, 1, easy_password())
            local receiver = node("radio-receiver", 120, 202, 2)
            local hub = node("hub", 212, 202, 2)
            local auth = node("authentication", 212, 110, 2, regular_password())
            local lock = node("lock", 212, 294, 2)
            local first_note = node("terminal", 120, 294, 2, regular_password())
            local second_note = node("terminal", 304, 294, 3, complex_password(words))
            local relay = node("radio-transmitter", 304, 202, 2)
            local output = node("radio-receiver", 396, 110, 3)
            set_receiver_frequency(receiver)
            set_receiver_frequency(output)
            nodes[terminal + 1].terminal_radios = {receiver}
            local note = host.random(0, 1) == 0 and first_note or second_note
            nodes[note + 1].terminal_radios = {output}
            auth_gate(auth, lock)
            link(input, transmitter)
            link(input, terminal)
            link(receiver, hub)
            link(hub, auth)
            link(hub, lock)
            link(lock, first_note)
            link(lock, second_note)
            link(hub, relay)
            return input, output
        elseif choice == 5 then
            local input = node("hub", 10, 100, 1)
            local subnet = node("terminal", 10, 304, 1, easy_password())
            local auth = node("authentication", 146, 100, 2, regular_password())
            local lock = node("lock", 146, 236, 2)
            local terminal = node("terminal", 146, 304, 2, regular_password())
            local modem = dial_up_modem(214, 100, 3)
            nodes[terminal + 1].terminal_dial_up = modem
            auth_gate(auth, lock, {subnet})
            link(input, subnet)
            link(input, auth)
            link(input, lock)
            link(lock, terminal)
            return input, modem
        end

        local input = node("hub", 10, 168, 1)
        local first_auth = node("authentication", 78, 168, 1, easy_password())
        local first_lock = node("lock", 146, 168, 1)
        local subnet = node("terminal", 214, 168, 1, easy_password())
        local terminal = node("terminal", 146, 100, 1, easy_password())
        local second_auth = node("authentication", 146, 236, 2, regular_password())
        local second_lock = node("lock", 146, 304, 2)
        local exit_terminal = node("terminal", 78, 304, 2, regular_password())
        auth_gate(first_auth, first_lock)
        auth_gate(second_auth, second_lock, {subnet})
        link(input, first_auth)
        link(first_auth, first_lock)
        link(first_lock, subnet)
        link(first_lock, terminal)
        link(first_lock, second_auth)
        link(second_auth, second_lock)
        link(second_lock, exit_terminal)
        return input, second_lock
    end

    local function level_two()
        if choice == 0 then
            local input = node("hub", 120, 100, 1)
            local entry_auth = node("authentication", 40, 180, 2, regular_password())
            local entry_lock = node("lock", 40, 260, 2)
            local terminal = node("terminal", 40, 340, 2, regular_password())
            local exit_auth = node("authentication", 120, 340, 3, complex_password(words))
            local exit_lock = node("lock", 200, 180, 3)
            local server_hub = node("hub", 200, 260, 2)
            local main = main_server(280, 260, 3)
            auth_gate(entry_auth, entry_lock)
            auth_gate(exit_auth, exit_lock)
            link(input, entry_auth)
            link(entry_auth, entry_lock)
            link(entry_lock, terminal)
            link(terminal, exit_auth)
            link(input, exit_lock)
            link(exit_lock, server_hub)
            link(server_hub, main)
            return input
        elseif choice == 1 then
            local input = node("hub", 70, 100, 1)
            local terminal = node("terminal", 150, 100, 1, easy_password())
            local transmitter = node("radio-transmitter", 70, 180, 2)
            local receiver = node("radio-receiver", 230, 180, 3)
            local first = node("lock", 230, 260, 2)
            local bridge = node("isolation-bridge", 150, 260, 3)
            local second = node("lock", 70, 260, 3)
            local main = main_server(70, 340, 3)
            set_receiver_frequency(receiver)
            nodes[terminal + 1].terminal_radios = {receiver}
            open_lock(first)
            isolation_bridge(bridge, first, second)
            link(input, terminal)
            link(input, transmitter)
            link(receiver, first)
            link(receiver, bridge)
            link(first, bridge)
            link(bridge, second)
            link(second, main)
            return input
        elseif choice == 2 then
            local input = node("hub", 120, 100, 1)
            local left = node("hub", 40, 180, 2)
            local right = node("hub", 200, 180, 2)
            local auth, guards = {}, {}
            for _, nx in ipairs({40, 120, 200}) do
                local control = node("authentication", nx, 260, 2, regular_password())
                local lock = node("lock", nx, 340, 3)
                auth[#auth + 1], guards[#guards + 1] = control, lock
                auth_gate(control, lock)
            end
            local main = main_server(280, 100, 1, guards)
            link(input, left)
            link(left, right)
            for i, control in ipairs(auth) do
                link(i == 1 and left or right, control)
                link(control, guards[i])
            end
            link(input, main)
            return input
        end

        local input = node("hub", 40, 100, 1)
        local terminal = node("terminal", 120, 100, 1, easy_password())
        local transmitter = node("radio-transmitter", 40, 180, 2)
        local receiver = node("radio-receiver", 280, 180, 3)
        local remote_auth = node("authentication", 280, 260, 3, complex_password(words))
        local remote_lock = node("lock", 280, 340, 3)
        local hub = node("hub", 120, 180, 2)
        local local_auth = node("authentication", 200, 180, 3, complex_password(words))
        local local_lock = node("lock", 200, 260, 3)
        local subnet_auth = node("authentication", 120, 260, 2, regular_password())
        local subnet_lock = node("lock", 120, 340, 3)
        local main = main_server(200, 100, 1, {remote_lock, local_lock, subnet_lock})
        set_receiver_frequency(receiver)
        nodes[terminal + 1].terminal_radios = {receiver}
        auth_gate(remote_auth, remote_lock)
        auth_gate(local_auth, local_lock)
        auth_gate(subnet_auth, subnet_lock, {terminal})
        link(input, terminal)
        link(input, transmitter)
        link(input, hub)
        link(receiver, remote_auth)
        link(remote_auth, remote_lock)
        link(hub, local_auth)
        link(local_auth, local_lock)
        link(hub, subnet_auth)
        link(subnet_auth, subnet_lock)
        link(hub, main)
        return input
    end

    local function level_high()
        local layout = upper_lan_layouts[choice + 1]
        for _, spec in ipairs(layout.nodes) do
            local kind, nx, ny, strength = spec[1], 40 + 90 * spec[2], 100 + 90 * spec[3], spec[4]
            if kind == "main-server" then
                main_server(nx, ny, strength, layout.guards)
            elseif kind == "modem" then
                dial_up_modem(nx, ny, strength)
            else
                local password = (kind == "terminal" or kind == "authentication") and password_for_strength(strength)
                node(kind, nx, ny, strength, password)
            end
        end
        for _, auth in ipairs(layout.authentication) do auth_gate(auth[1], auth[2], auth[3]) end
        for _, lock in ipairs(layout.open or {}) do open_lock(lock) end
        if layout.bridge then isolation_bridge(layout.bridge[1], layout.bridge[2], layout.bridge[3]) end
        if layout.dial_up_note then
            nodes[layout.dial_up_note[1] + 1].terminal_dial_up = layout.dial_up_note[2]
        end
        if layout.radio_note then
            local receivers = layout.radio_note[2]
            for _, receiver in ipairs(receivers) do set_receiver_frequency(receiver) end
            nodes[layout.radio_note[1] + 1].terminal_radios = receivers
        end
        for _, edge in ipairs(layout.links) do link(edge[1], edge[2]) end
        return 0
    end

    local generate = ({level_zero, level_one, level_two, level_high, level_high})[level + 1]
    local input, output = generate()
    local input_node = nodes[input + 1]
    local router = node("router", input_node.x - 70, input_node.y - 100, 1, nil, 2)
    link(router, input)
    if output then
        local output_node = nodes[output + 1]
        local main = main_server(output_node.x + 70, output_node.y + 120, 1)
        link(output, main)
    end
    local turns = host.random(0, 3)
    local pivot = ({{110, 200}, {147, 237}, {160, 220}, {180, 320}, {180, 320}})[level + 1]
    local pivot_x, pivot_y = pivot[1], pivot[2]

    host.lan(address)
    for _, system in ipairs(nodes) do
        for _ = 1, turns do
            system.x, system.y = pivot_x - (system.y - pivot_y), pivot_y + (system.x - pivot_x)
        end
        local node_password = (system.kind == "terminal" or system.kind == "modem") and system.password or ""
        host.lan_node(address, system.kind, system.x, system.y, system.visibility, system.threshold,
                      system.difficulty, node_password)
    end
    for index, system in ipairs(nodes) do
        local id = index - 1
        if system.kind == "lock" then
            host.lan_lock_state(address, id, not system.open, false)
        elseif system.auth_lock then
            host.lan_authentication(address, id, system.password, 10, 10, system.auth_lock, -1, -1)
        elseif system.bridge_locks then
            host.lan_isolation_bridge(address, id, system.bridge_locks[1], system.bridge_locks[2])
        elseif system.dial_up then
            local dial_up = system.dial_up
            host.lan_dial_up(address, id, dial_up.number, dial_up.x, dial_up.y)
        end
        if system.valid_subnets then
            for _, subnet in ipairs(system.valid_subnets) do host.lan_valid_subnet(address, id, subnet) end
        end
        if system.terminal_dial_up then host.lan_terminal_dial_up(address, id, system.terminal_dial_up) end
        if system.receiver_frequency then host.lan_radio_frequency(address, id, system.receiver_frequency) end
        for _, receiver in ipairs(system.terminal_radios or {}) do
            host.lan_terminal_radio(address, id, receiver)
        end
        local guards = system.main_server_guards
        if guards then
            host.lan_main_server_guards(address, id, guards[1], guards[2], guards[3])
        end
    end
    for _, edge in ipairs(links) do host.lan_link(address, edge[1], edge[2], 0, host.random(0, 1023), 1) end
    background_files(address, company, 4.0)
    background_logs(address)
    host.account(address, "admin", complex_password(words), 1)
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
        local delta = ((size - system[1] + 0x80000000) & 0xffffffff) - 0x80000000
        host.system(address, system[2], math.max(1, math.min(5, delta // 3)), true)
    end
    host.challenges(address)
    host.challenge(address, "password", 10)
    host.challenge(address, "voice", 10)
    background_files(address, company, 4.0)
    background_logs(address)
    host.account(address, "admin", complex_password(tokens("data/wordlist.txt", false)), 1)
    return address
end
local authored_kinds = {
    ROUTER = "router", HUB = "hub", TERMINAL = "terminal", MAINSERVER = "main-server",
    MODEM = "modem", AUTHENTICATION = "authentication", LOCK = "lock", ISOLATIONBRIDGE = "isolation-bridge",
    LOGSERVER = "log-server", FAXPRINTER = "fax-printer", SESSIONKEYSERVER = "session-key-server",
    RADIOTRANSMITTER = "radio-transmitter", RADIORECEIVER = "radio-receiver"
}

local function authored_lan(company, address, name, x, y)
    host.world()
    local size = truncate(normal(20.0, 20.0))
    local growth = truncate(normal(10.0, 20.0))
    local alignment = truncate(normal(0.0, 50.0))
    local words = tokens("data/wordlist.txt", false)
    build_company(company, 2, size, growth, alignment, words)
    host.authored_officials()
    local identity = "org.hackerelite.base:world.population.identity"
    host.computer(address, name, company, identity, identity, x, y, true, 1, false, 0x40, 5, 9, 0, true, true)
    host.revelation_version(address, 0.0)
    host.system(address, 1, 5, true)
    host.system(address, 4, 5, true)
    host.lan(address)

    local easy = {"god", "admin", "password", "love", "secure"}
    local function password(strength)
        if strength == 1 then return easy[host.random(1, #easy)] end
        if strength == 2 then return password_word(words) end
        return complex_password(words)
    end
    local node_count = host.authored_node_count()
    local main_servers = 0
    for id = 0, node_count - 1 do
        if host.authored_node_text(id, "kind") == "MAINSERVER" then main_servers = main_servers + 1 end
    end
    local guards = {}
    local value = host.authored_node_value
    for id = 0, node_count - 1 do
        local kind = authored_kinds[host.authored_node_text(id, "kind")]
        local strength = value(id, "security")
        local secret = ""
        local dial, px, py
        if kind == "modem" then
            px, py = map_position()
            dial = host.authored_node_text(id, "phone")
            if #dial < 3 or dial:sub(1, 1) ~= "0" then
                local digits = {}
                for i = 10, 1, -1 do digits[i] = tostring(host.random(0, 9)) end
                dial = "0" .. table.concat(digits, "", 1, 4) .. "-" .. table.concat(digits, "", 5)
            end
        end
        if kind == "terminal" or kind == "modem" or kind == "log-server" then
            secret = password(strength)
        elseif kind == "main-server" then
            secret = password(strength)
            if main_servers == 1 then
                host.password_challenge(address, secret, 500)
                host.challenges(address)
                host.challenge(address, "password", 10)
                host.challenge(address, "voice", 10)
            end
        elseif kind == "authentication" then
            secret = password(strength)
        end
        local visibility = kind == "router" and 2 or 0
        local node_password = (kind == "authentication" or kind == "main-server") and "" or secret
        host.lan_node(address, kind, value(id, "x"), value(id, "y"), visibility, host.random(0, 1023), strength,
            node_password)
        if kind == "main-server" and main_servers > 1 then
            host.lan_main_server_security(address, id, secret, 10, 10)
        end
        if dial then host.lan_dial_up(address, id, dial, px, py) end
        local first, second, third = value(id, "first"), value(id, "second"), value(id, "third")
        if kind == "lock" then
            host.lan_lock_state(address, id, first == 1, second == 1)
        elseif kind == "authentication" then
            host.lan_authentication(address, id, secret, 10, 10, first, second, third)
        elseif kind == "isolation-bridge" then
            host.lan_isolation_bridge(address, id, first, second)
        elseif kind == "radio-receiver" then
            local frequency = value(id, "frequency")
            if frequency >= 0 then host.lan_radio_frequency(address, id, frequency) end
        elseif kind == "main-server" and (first >= 0 or second >= 0 or third >= 0) then
            guards[#guards + 1] = {id, first, second, third}
        end
    end
    for _, slots in ipairs(guards) do host.lan_main_server_guards(address, table.unpack(slots)) end
    local link_count = host.authored_link_count()
    for _ = 1, link_count do host.random(0, 1023) end
    for index = 0, link_count - 1 do host.authored_link(address, index, host.random(0, 1023)) end
    host.authored_annotations(address)
    background_files(address, company, 4.0)
    background_logs(address)
    host.account(address, "admin", complex_password(words), 1)
    return nil
end

return {lan_computer=lan_computer, central_mainframe=central_mainframe, initialize=initialize, file_server=file_server,
    internal_services=internal_services, public_bank=public_bank, authored_lan=authored_lan, plot_companies=plot_companies,
    create_company=create_company}
