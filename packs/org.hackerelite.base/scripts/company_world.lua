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

local function scaled_draw(bound)
    return (host.random(0, 0x7fffffff) * bound) >> 31
end

local function password_word(words)
    local capacity = ((#words + 99) // 100) * 100
    local slot
    repeat slot = scaled_draw(capacity) + 1 until slot <= #words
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

local function map_position(pending)
    local x, y
    for _ = 1, 33 do
        repeat x, y = scaled_draw(593), scaled_draw(314) until host.land(x, y)
        local occupied = host.occupied(x, y, 1)
        for _, position in ipairs(pending or {}) do
            if math.abs(x - position[1]) <= 1 and math.abs(y - position[2]) <= 1 then
                occupied = true
                break
            end
        end
        if not occupied then break end
    end
    return x, y
end

local function location()
    local x, y = map_position()
    local d, c, b, a = scaled_draw(1000), scaled_draw(1000), scaled_draw(1000), scaled_draw(1000)
    return string.format("%d.%d.%d.%d", a, b, c, d), x, y
end

local function dial_up_number()
    local digits = {}
    -- The first draw supplies the rightmost digit.
    for i = 10, 1, -1 do digits[i] = tostring(scaled_draw(10)) end
    return "0" .. table.concat(digits, "", 1, 4) .. "-" .. table.concat(digits, "", 5)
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
    return host.person_name(eligible[scaled_draw(#eligible) + 1])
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
        local ai = scaled_draw(#a) + 1
        local bi = scaled_draw(#b) + 1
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
        local kind = scaled_draw(2) + 1
        local bytes = truncate(normal(6.0, variation))
        local encryption = scaled_draw(2)
        local compression = scaled_draw(2)
        local suffix = scaled_draw(99999)
        local title = #company < 3 and company or string.sub(company, 1, 3) ..
            (kind == 1 and "-data-" or "-prog-") .. suffix
        if compression ~= 0 then compression = scaled_draw(5) end
        if encryption ~= 0 then encryption = scaled_draw(5) end
        host.file(address, title, kind, bytes, encryption, compression, 1.0, 0)
    end
end

local function background_logs(address)
    local logs = scaled_draw(10)
    for _ = 1, logs do
        local source = host.location_index_address(scaled_draw(host.location_count()) + 1)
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
    for _ = 1, scaled_draw(5) do
        local index = scaled_draw(8) + 1
        buffer[index] = 97 + scaled_draw(26)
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
    local previous = scaled_draw(999999)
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

local function discovery_threshold()
    return scaled_draw(1024)
end

local function lan_computer(company)
    local size = host.company_size()
    local level = math.min(size < 0 and -((-size) // 10) or size // 10, 4)
    if level < 0 then error("Company size has no native LAN level") end

    local address, x, y = location()
    local choice = scaled_draw(({7, 6, 4, 4, 4})[level + 1])

    host.computer(address, company .. " Local Area Network", company,
        prefix .. "computer.lan", prefix .. "company.name", x, y, false, 1, true,
        0x40, 5, 9, 0, true, true)
    host.revelation_version(address, 0.0)
    host.system(address, 1, 5, true)
    host.system(address, 4, 5, true)

    local passwords = {"god", "admin", "password", "love", "secure"}
    local words = tokens("data/wordlist.txt", false)
    local function easy_password()
        return passwords[scaled_draw(#passwords) + 1]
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
                          threshold = discovery_threshold(), password = password or ""}
        return id
    end
    local function link(from, to, anchors)
        -- The temporary cluster draws a threshold again when merged into the computer.
        discovery_threshold()
        links[#links + 1] = {from, to, anchors}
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
            ghz = 140 + scaled_draw(40)
        until not radio_channels[ghz]
        radio_channels[ghz] = true
        nodes[receiver + 1].receiver_frequency = ghz * 10 + scaled_draw(10)
    end
    local dial_up_positions = {}
    local function dial_up_modem(nx, ny, difficulty)
        local dial_x, dial_y = map_position(dial_up_positions)
        dial_up_positions[#dial_up_positions + 1] = {dial_x, dial_y}
        local number = dial_up_number()
        local password = difficulty == 2 and regular_password() or complex_password(words)
        local modem = node("modem", nx, ny, difficulty, password)
        nodes[modem + 1].dial_up = {number = number, x = dial_x, y = dial_y}
        return modem
    end

    local function level_zero(choice)
        local input, output, lock
        if choice ~= 6 then
            input = node("hub", (choice == 1 or choice == 3 or choice == 5) and 110 or 10, 100, 1)
        end
        if choice == 0 then
            local terminals = {}
            for i = 0, 3 do
                terminals[i + 1] = node("terminal", 10 + 50 * i, 200, 1, easy_password())
            end
            for i, x in ipairs({0x1.99999ap-3, 0x1.99999ap-2, 0x1.333334p-1, 0x1.99999ap-1}) do
                link(input, terminals[i], {x, 1.0, 0.5, 0.0})
            end
            output = terminals[scaled_draw(#terminals) + 1]
        elseif choice == 1 then
            lock = node("lock", 50, 200, 2)
            local auth = node("authentication", 150, 200, 2, regular_password())
            auth_gate(auth, lock)
            link(input, lock, {0.5, 1.0, 0.5, 0.0})
            link(input, auth, {1.0, 0.5, 0.5, 0.0})
        elseif choice == 2 then
            lock = node("lock", 190, 260, 2)
            local auth = node("authentication", 10, 240, 2, regular_password())
            auth_gate(auth, lock)
            link(input, lock, {1.0, 0.5, 0.5, 0.0})
            link(lock, auth, {0.0, 0.5, 1.0, 0.5})
            link(input, auth, {0.5, 1.0, 0.5, 0.0})
        elseif choice == 3 then
            lock = node("lock", 190, 200, 1)
            local second_lock = node("lock", 110, 280, 2)
            local bridge = node("isolation-bridge", 197, 273, 2)
            local terminal = node("terminal", 10, 200, 1, easy_password())
            open_lock(lock)
            isolation_bridge(bridge, lock, second_lock)
            link(input, lock, {1.0, 0.5, 0.5, 0.0})
            link(lock, bridge, {0.5, 1.0, 0.5, 0.0})
            link(input, terminal, {0.0, 0.5, 0.5, 0.0})
            link(terminal, second_lock, {0.5, 1.0, 0.0, 0.5})
            link(second_lock, bridge, {1.0, 0.5, 0.0, 0.5})
            output = second_lock
        elseif choice == 4 then
            local auth = node("authentication", 110, 100, 2, regular_password())
            lock = node("lock", 190, 100, 2)
            local terminal = node("terminal", 10, 260, 1, easy_password())
            auth_gate(auth, lock)
            link(input, auth, {1.0, 0.5, 0.0, 0.5})
            link(auth, lock, {1.0, 0.5, 0.0, 0.5})
            link(input, terminal, {0.5, 1.0, 0.5, 0.0})
        elseif choice == 5 then
            local valid_subnets = {}
            for i = 1, 3 do
                valid_subnets[i] = node("terminal", 10, 100 + 66 * i, 1, easy_password())
            end
            output = node("terminal", 170, 200, 1, easy_password())
            nodes[output + 1].valid_subnets = valid_subnets
            for i, terminal in ipairs(valid_subnets) do
                link(input, terminal, {i * 0.25, 1.0, 1.0, 0.5})
            end
            link(input, output, {1.0, 0.5, 0.5, 0.0})
        else
            lock = node("lock", 10, 100, 1)
            local bridge = node("isolation-bridge", 10, 200, 2)
            local second_lock = node("lock", 190, 200, 2)
            local modem = dial_up_modem(110, 260, 2)
            open_lock(lock)
            isolation_bridge(bridge, lock, second_lock)
            link(lock, bridge, {0.5, 1.0, 0.5, 0.0})
            link(bridge, second_lock, {1.0, 0.5, 0.0, 0.5})
            link(bridge, modem, {0.5, 1.0, 0.0, 0.5})
            input, output = lock, second_lock
        end
        return input, output or lock
    end

    local function level_one(choice, span)
        local left, top = 10, 100
        span = span or 275
        local quarter = span // 4
        local x1, x2, x3 = left + quarter, left + 2 * quarter, left + 3 * quarter
        local y1, y2, y3 = top + quarter, top + 2 * quarter, top + 3 * quarter
        local right, bottom = left + span, top + span
        if choice == 0 then
            local input = node("hub", x2, top, 1)
            local hub = node("hub", left, y2, 1)
            local auth = node("authentication", x2, bottom - 60, 2, regular_password())
            local lock = node("lock", right - 20, bottom - 60, 2)
            local terminals = {}
            for _, ny in ipairs({y2 - 70, y2 - 20, y2 + 30}) do
                terminals[#terminals + 1] = node("terminal", x2, ny, 1, easy_password())
            end
            auth_gate(auth, lock, terminals)
            link(input, hub, {0.0, 0.5, 0.5, 0.0})
            link(hub, auth, {0.5, 1.0, 0.0, 0.5})
            link(input, lock, {1.0, 0.5, 0.5, 0.0})
            link(lock, auth, {0.0, 0.5, 1.0, 0.5})
            for index, terminal in ipairs(terminals) do
                link(hub, terminal, {1.0, index * 0.25, 0.0, 0.5})
            end
            return input, lock
        elseif choice == 1 then
            local input = node("hub", x2, top, 1)
            local first = node("lock", left, y2, 1)
            local auth = node("authentication", x2, y2, 2, regular_password())
            local second = node("lock", right - 20, bottom - 40, 1)
            local bridge = node("isolation-bridge", x2, bottom - 40, 2)
            auth_gate(auth, first)
            isolation_bridge(bridge, first, second)
            link(input, first, {0x1.99999ap-3, 1.0, 0.5, 0.0})
            link(input, auth, {0.5, 1.0, 0.5, 0.0})
            link(first, bridge, {0.5, 1.0, 0.0, 0.5})
            link(input, second, {1.0, 0.5, 0.5, 0.0})
            link(second, bridge, {0.0, 0.5, 1.0, 0.5})
            return input, second
        elseif choice == 3 then
            local input = node("hub", x1, top, 1)
            local terminal = node("terminal", left, top, 1, easy_password())
            local auth = node("authentication", left, y2, 2, regular_password())
            local lock = node("lock", x1 + 20, y2, 2)
            local transmitter = node("radio-transmitter", x1, y3, 2)
            local receiver = node("radio-receiver", x3, y1, 3)
            set_receiver_frequency(receiver)
            nodes[terminal + 1].terminal_radios = {receiver}
            auth_gate(auth, lock)
            link(input, terminal, {0.0, 0.5, 1.0, 0.5})
            link(input, auth, {0x1.333334p-2, 1.0, 0.5, 0.0})
            link(input, lock, {0x1.666666p-1, 1.0, 0.5, 0.0})
            link(lock, transmitter, {0.5, 1.0, 0.5, 0.0})
            return input, receiver
        elseif choice == 4 then
            local input = node("hub", left, top, 1)
            local transmitter = node("radio-transmitter", x3, top, 1)
            local auth = node("authentication", left, y2 + 40, 2, regular_password())
            local lock = node("lock", x2, y2 + 40, 2)
            local hub = node("hub", x2, y1, 3)
            local terminals = {}
            for _, ny in ipairs({y2 - 80, y2 - 40, y2}) do
                terminals[#terminals + 1] = node("terminal", x1, ny, 3, complex_password(words))
            end
            local receiver = node("radio-receiver", x2, bottom - 40, 3)
            set_receiver_frequency(receiver)
            local note = terminals[scaled_draw(#terminals) + 1]
            nodes[note + 1].terminal_radios = {receiver}
            auth_gate(auth, lock)
            link(input, auth, {0.5, 1.0, 0.5, 0.0})
            link(auth, lock, {1.0, 0.5, 0.0, 0.5})
            link(input, transmitter, {1.0, 0.5, 0.0, 0.5})
            link(transmitter, lock, {0.5, 1.0, 1.0, 0.5})
            link(lock, hub, {0.5, 0.0, 0.5, 1.0})
            for index, terminal in ipairs(terminals) do
                link(hub, terminal, {0.0, index * 0.25, 1.0, 0.5})
            end
            return input, receiver
        elseif choice == 5 then
            local input = node("hub", left, top, 1)
            local subnet = node("terminal", left, y3, 1, easy_password())
            local auth = node("authentication", x2, top, 2, regular_password())
            local lock = node("lock", x2, y2, 2)
            local terminal = node("terminal", x2, y3, 2, regular_password())
            local modem = dial_up_modem(x3, top, 3)
            nodes[terminal + 1].terminal_dial_up = modem
            auth_gate(auth, lock, {subnet})
            link(input, subnet, {0.25, 1.0, 0.5, 0.0})
            link(input, auth, {1.0, 0.5, 0.0, 0.5})
            link(input, lock, {0.5, 1.0, 0.5, 0.0})
            link(lock, terminal, {0.5, 1.0, 0.5, 0.0})
            return input, modem
        end

        local input = node("hub", left, y1, 1)
        local first_auth = node("authentication", x1, y1, 1, easy_password())
        local first_lock = node("lock", x2, y1, 1)
        local subnet = node("terminal", x3, y1, 1, easy_password())
        local terminal = node("terminal", x2, top, 1, easy_password())
        local second_auth = node("authentication", x2, y2, 2, regular_password())
        local second_lock = node("lock", x2, y3, 2)
        local exit_terminal = node("terminal", x1, y3, 2, regular_password())
        auth_gate(first_auth, first_lock)
        auth_gate(second_auth, second_lock, {subnet})
        link(input, first_auth, {1.0, 0.5, 0.0, 0.5})
        link(first_auth, first_lock, {1.0, 0.5, 0.0, 0.5})
        link(first_lock, subnet, {1.0, 0.5, 0.0, 0.5})
        link(first_lock, terminal, {0.5, 0.0, 0.5, 1.0})
        link(first_lock, second_auth, {0.5, 1.0, 0.5, 0.0})
        link(second_auth, second_lock, {0.5, 1.0, 0.5, 0.0})
        link(second_lock, exit_terminal, {0.0, 0.5, 1.0, 0.5})
        return input, second_lock
    end

    local function rotate_node(system, pivot_x, pivot_y, turns)
        for _ = 1, turns do
            system.x, system.y = pivot_x - (system.y - pivot_y), pivot_y + (system.x - pivot_x)
        end
    end

    local function rotate_anchors(first_link, turns)
        for index = first_link, #links do
            local anchors = links[index][3]
            if anchors then
                -- The native rotation stores each reflected coordinate before the next turn.
                for _ = 1, turns do
                    anchors[1], anchors[2] = host.ext_store_float(number(1.0 - anchors[2])), anchors[1]
                    anchors[3], anchors[4] = host.ext_store_float(number(1.0 - anchors[4])), anchors[3]
                end
            end
        end
    end

    local function rotate_section(first_node, first_link, pivot_x, pivot_y, turns)
        for index = first_node, #nodes do
            rotate_node(nodes[index], pivot_x, pivot_y, turns)
        end
        rotate_anchors(first_link, turns)
    end

    local function place_section(generate, choices, x, y, turns, span)
        local first_node, first_link = #nodes + 1, #links + 1
        local entrance, output = generate(scaled_draw(choices), span)
        for index = first_node, #nodes do
            local system = nodes[index]
            system.x, system.y = system.x + x - 10, system.y + y - 100
        end
        if turns then
            local half = span // 2
            rotate_section(first_node, first_link, x + half, y + half, turns)
        end
        return entrance, output
    end

    local function merge_links(first_link)
        -- The temporary section's links are created again at the merge.
        for _ = first_link, #links do discovery_threshold() end
    end

    local function merge_section(generate, choices, x, y, turns, span)
        local first_link = #links + 1
        local entrance, output = place_section(generate, choices, x, y, turns, span)
        merge_links(first_link)
        return entrance, output
    end

    local function level_two()
        if choice == 0 then
            local left, left_exit = place_section(level_zero, 7, 0, 50)
            local lock = node("lock", 100, 350, 3)
            local main = main_server(200, 350, 3)
            link(left_exit, lock, {0.5, 1.0, 0.5, 0.0})
            link(lock, main, {1.0, 0.5, 0.0, 0.5})
            local right, right_exit = place_section(level_one, 6, 250, 50)
            local control = node("authentication", 600, 200, 3, complex_password(words))
            auth_gate(control, lock)
            link(right_exit, control, {1.0, 0.5, 0.0, 0.5})
            local input = node("hub", 200, 0, 1)
            link(input, left, {0.0, 0.5, 0.5, 0.0})
            link(input, right, {1.0, 0.5, 0.5, 0.0})
            return input, nil, {300, 150}
        elseif choice == 1 then
            local input, first_exit = place_section(level_one, 6, 0, 0)
            local second, second_exit = merge_section(level_zero, 7, 325, 0, 3, 200)
            local main = main_server(600, 0, 3)
            link(first_exit, second, {1.0, 0.5, 0.0, 0.5})
            link(second_exit, main, {1.0, 0.5, 0.0, 0.5})
            return input, nil, {350, 150}
        end

        local entrances, guards = {}, {}
        for i = 1, 3 do
            local x = (i - 1) * 250
            local entrance, output = place_section(level_zero, 7, x, 150)
            local guard = node("lock", x + 150, 400, 3)
            link(output, guard, {0.5, 1.0, 0.5, 0.0})
            entrances[i], guards[i] = entrance, guard
        end
        local input = node("hub", 350, 0, 1)
        local main = main_server(450, 0, 1, guards)
        for i, x in ipairs({0x1.99999ap-4, 0x1.333334p-2, 0.5}) do
            link(input, entrances[i], {x, 1.0, 0.5, 0.0})
        end
        link(input, main, {1.0, 0.5, 0.0, 0.5})
        return input, nil, {350, 200}
    end

    local function level_high_radio()
        local branches = {
            {origin = {0, 100}, receiver = {100, 0}, control = {350, 400}, turns = 1},
            {origin = {900, 60}, receiver = {1000, 0}, control = {1250, 400}, turns = 3},
            {origin = {460, 500}, receiver = {575, 400}, control = {800, 900}, turns = 0},
        }
        local receivers, controls = {}, {}
        for i, branch in ipairs(branches) do
            local first_node, first_link = #nodes + 1, #links + 1
            local x, y = table.unpack(branch.origin)
            local receiver = node("radio-receiver", branch.receiver[1], branch.receiver[2], 1)
            local input, output = place_section(level_one, 6, x, y, nil, 300)
            local control = node("authentication", branch.control[1], branch.control[2], 1, easy_password())
            link(receiver, input, {0.5, 1.0, 0.5, 0.0})
            link(output, control, {1.0, 0.5, 0.0, 0.5})
            set_receiver_frequency(receiver)
            rotate_section(first_node, first_link, x + 150, y + 150, branch.turns)
            merge_links(first_link)
            receivers[i], controls[i] = receiver, control
        end

        local input = node("hub", 610, 0, 1)
        local clue = node("terminal", 460, 150, 1, easy_password())
        local other = node("terminal", 760, 150, 1, easy_password())
        local transmitter = node("radio-transmitter", 610, 300, 1)
        local left = node("lock", 515, 100, 1)
        local right = node("lock", 720, 100, 1)
        local lower = node("lock", 610, 240, 1)
        local guards = {left, right, lower}
        local main = main_server(610, 150, 1, guards)
        nodes[clue + 1].terminal_radios = receivers
        for i, control in ipairs(controls) do auth_gate(control, guards[i]) end

        link(input, clue, {0.0, 0x1.333334p-2, 0.5, 0.0})
        link(clue, transmitter, {0.5, 1.0, 0.0, 0.5})
        link(input, other, {1.0, 0x1.333334p-2, 0.5, 0.0})
        link(other, transmitter, {0.5, 1.0, 1.0, 0.5})
        link(input, left, {0.0, 0x1.666666p-1, 0.5, 0.0})
        link(input, right, {1.0, 0x1.666666p-1, 0.5, 0.0})
        link(input, main, {0.5, 1.0, 0.5, 0.0})
        link(left, main, {1.0, 0.5, 0.0, 0.5})
        link(right, main, {0.0, 0.5, 1.0, 0.5})
        link(transmitter, lower, {0.5, 0.0, 0.5, 1.0})
        link(lower, main, {0.5, 0.0, 0.5, 1.0})
        return input, nil, {610, 150}
    end

    local function level_high()
        if choice == 0 then
            local input, first_exit = place_section(level_one, 6, 0, 0)
            local second, second_exit = merge_section(level_zero, 7, 325, 0, 3, 200)
            local third, third_exit = place_section(level_zero, 7, 550, 200)
            local fourth, fourth_exit = merge_section(level_one, 6, 800, 350, 3, 275)
            local main = main_server(1100, 150, 3)
            link(first_exit, second, {1.0, 0.5, 0.0, 0.5})
            link(second_exit, third, {1.0, 0.5, 0.5, 0.0})
            link(third_exit, fourth, {0.5, 1.0, 0.0, 0.5})
            link(fourth_exit, main, {1.0, 0.5, 0.5, 1.0})
            return input, nil, {600, 300}
        elseif choice == 1 then
            local left, left_exit = place_section(level_one, 6, 0, 50)
            local terminal = node("terminal", 275, 400, 3, complex_password(words))
            link(left_exit, terminal, {0.5, 1.0, 0.5, 0.0})

            local middle, middle_exit = place_section(level_one, 6, 330, 300, nil, 300)
            local modem = dial_up_modem(480, 100, 3)
            local lock = node("lock", 480, 200, 3)
            link(modem, lock, {0.5, 1.0, 0.5, 0.0})
            link(lock, middle, {0.5, 1.0, 0.5, 0.0})
            local main = main_server(630, 650, 3)
            link(middle_exit, main, {0.5, 1.0, 0.5, 0.0})

            local right, right_exit = place_section(level_one, 6, 660, 50)
            local control = node("authentication", 960, 400, 3, complex_password(words))
            link(right_exit, control, {0.5, 1.0, 0.5, 0.0})
            local input = node("hub", 480, 0, 1)
            link(input, left, {0.0, 0.5, 0.5, 0.0})
            link(input, right, {1.0, 0.5, 0.5, 0.0})
            auth_gate(control, lock)
            nodes[terminal + 1].terminal_dial_up = modem
            return input, nil, {500, 350}
        elseif choice == 2 then
            return level_high_radio()
        else
            local input, first_exit = place_section(level_zero, 7, 0, 0)
            local second, second_exit = place_section(level_one, 6, 0, 275, nil, 300)
            local third, third_exit = merge_section(level_one, 6, 340, 275, 3, 300)
            local main = main_server(500, 150, 3)
            link(first_exit, second, {0.5, 1.0, 0.5, 0.0})
            link(second_exit, third, {1.0, 0.5, 0.0, 0.5})
            link(third_exit, main, {0.5, 0.0, 0.5, 1.0})
            return input, nil, {320, 270}
        end
    end

    local generate = ({level_zero, level_one, level_two, level_high, level_high})[level + 1]
    local input, output, rotation_center = generate(choice)
    local input_node = nodes[input + 1]
    local router = node("router", input_node.x - 70, input_node.y - 100, 1, nil, 2)
    link(router, input, {0.5, 1.0, 0.5, 0.0})
    if output then
        local output_node = nodes[output + 1]
        local main = main_server(output_node.x + 70, output_node.y + 120, 1)
        link(output, main, {0.5, 1.0, 0.5, 0.0})
    end
    local turns = scaled_draw(4)
    local pivot = rotation_center or ({{110, 200}, {147, 237}})[level + 1]
    local pivot_x, pivot_y = pivot[1], pivot[2]

    host.lan(address)
    for _, system in ipairs(nodes) do
        rotate_node(system, pivot_x, pivot_y, turns)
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
    rotate_anchors(1, turns)
    for _, edge in ipairs(links) do
        local threshold = discovery_threshold()
        local from, to, anchors = edge[1], edge[2], edge[3]
        if anchors then
            host.lan_anchored_link(address, from, to, 0, threshold, 1, table.unpack(anchors))
        else
            host.lan_link(address, from, to, 0, threshold, 1)
        end
    end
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
        if strength == 1 then return easy[scaled_draw(#easy) + 1] end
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
                dial = dial_up_number()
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
        host.lan_node(address, kind, value(id, "x"), value(id, "y"), visibility, discovery_threshold(), strength,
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
    for _ = 1, link_count do discovery_threshold() end
    for index = 0, link_count - 1 do host.authored_link(address, index, discovery_threshold()) end
    host.authored_annotations(address)
    background_files(address, company, 4.0)
    background_logs(address)
    host.account(address, "admin", complex_password(words), 1)
    return nil
end

return {lan_computer=lan_computer, central_mainframe=central_mainframe, initialize=initialize, file_server=file_server,
    internal_services=internal_services, public_bank=public_bank, authored_lan=authored_lan, plot_companies=plot_companies,
    create_company=create_company}
