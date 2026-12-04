-- SPDX-License-Identifier: GPL-3.0-or-later
local passwords
local function words()
    if passwords then return passwords end
    local bytes, result, start = host.resource("data/wordlist.txt"), {}, nil
    for i = 1, #bytes + 1 do
        local b = string.byte(bytes, i)
        if b == 0 then error("NUL in password pool is unsupported") end
        if b == nil or b == 32 or (b >= 9 and b <= 13) then
            if start then result[#result + 1] = string.sub(bytes, start, i - 1); start = nil end
        elseif not start then start = i end
    end
    if #result == 0 then error("Empty security password pool") end
    passwords = result
    return result
end
local function password_word()
    local pool = words()
    local capacity = ((#pool + 99) // 100) * 100
    local slot
    repeat slot = host.random(1, capacity) until slot <= #pool
    return pool[slot]
end
local function password()
    if #password_word() > 8 then error("Discarded password exceeds native capacity") end
    local value, buffer = password_word(), {}
    for i = 1, 8 do buffer[i] = string.byte(value, i) or 0 end
    for _ = 1, host.random(0, 4) do
        local index = host.random(1, 8)
        buffer[index] = 97 + host.random(0, 25)
    end
    local result = {}
    for i = 1, 8 do
        if buffer[i] == 0 then break end
        result[#result + 1] = string.char(buffer[i])
    end
    return table.concat(result)
end
local function challenge(kind)
    if kind == "internic" then
        return password_word(), 70
    elseif kind == "bank" then
        return password(), 300
    end
    error("Unknown password challenge kind")
end
local months = {"January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"}
local function created()
    return string.format("%02d:%02d.%02d, %d %s %d", host.date_part("hour"), host.date_part("minute"),
        host.date_part("second"), host.date_part("day"), months[host.date_part("month")], host.date_part("year"))
end

local function scaled_draw(bound)
    return (host.random(0, 0x7fffffff) * bound) >> 31
end

local function fixed_position()
    local x, y
    for _ = 1, 33 do
        repeat
            x, y = scaled_draw(593), scaled_draw(314)
        until host.fixed_land(x, y)
        if not host.fixed_occupied(x, y) then break end
    end
    return x, y
end

local function fixed_location(address, name, owner, listed)
    local x, y = fixed_position()
    host.fixed_location(x, y, address, "org.hackerelite.base:world.population.identity", name, owner, listed)
end

local function service_location(address, name, owner)
    if not host.service_location then return end
    local x, y = fixed_position()
    host.service_location(x, y, address, "org.hackerelite.base:session.host." .. name,
        "org.hackerelite.base:session.owner." .. owner)
end

local function bank_location()
    local x, y = fixed_position()
    local d, c, b, a
    local address
    repeat
        d, c, b, a = scaled_draw(1000), scaled_draw(1000), scaled_draw(1000), scaled_draw(1000)
        address = string.format("%d.%d.%d.%d", a, b, c, d)
    until not host.host_exists(address)
    host.service_location(x, y, address, "org.hackerelite.base:session.host.bank", "org.hackerelite.base:session.owner.uplink")
    return address
end

local function fixed_computer(address, name, owner, speed, action, difficulty)
    host.computer(address, name, owner, 0, speed, action, difficulty, true, true, false)
    host.revelation_version(address, 0.0)
end

local market, market_name = "456.789.159.459", "International Stock Market System"
local studio_ip, studio = "128.128.128.128", "Introversion Software"
local game_ip, game_name, game_owner = "284.345.42.283", "Protovision Game Server", "Protovision"
local game_password, game_difficulty = "joshua", -1
local notices = {
    ["ocp-notice"] = {address = "265.125.767.1", name = "OCP remote monitoring system", owner = "OCP"},
    ["sjgames-notice"] = {address = "849.23.459.24", name = "Steve Jackson Games Server", owner = "Steve Jackson Games"},
    ["uplink-credits"] = {address = "128.185.0.2", name = "Uplink Credits Machine", owner = "Uplink"}
}

local function early_fixed_sites()
    fixed_location(market, market_name, "Government", true)
    fixed_computer(market, market_name, "Government", 20, 9, 120)
    for _, kind in ipairs({1, 4}) do host.system(market, kind, 1, true) end
    host.account(market, "admin", password_word(), 1)
    host.account(market, "guest", "guest", 10)
    host.role("stock-market", market)

    fixed_location(game_ip, game_name, game_owner, true)
    if host.create_site_company then host.create_site_company(game_owner, 2, 20, 10, 0) end
    fixed_computer(game_ip, game_name, game_owner, 30, 9, 0)
    host.password_challenge(game_ip, game_password, game_difficulty)
    host.role("protovision", game_ip)

    local function company_site(address, name, owner, listed, size, growth, alignment)
        fixed_location(address, name, owner, listed)
        host.company(owner, "internal@" .. owner .. ".net", "", 2, size, growth, alignment, false)
        host.initialize_stock(owner)
        fixed_computer(address, name, owner, 0, 0, 0)
    end
    local ocp = notices["ocp-notice"]
    company_site(ocp.address, ocp.name, ocp.owner, true, 20, 10, -30)
    host.role("ocp-notice", ocp.address)
    local sjgames = notices["sjgames-notice"]
    company_site(sjgames.address, sjgames.name, sjgames.owner, true, 3, 1, 0)
    host.role("sjgames-notice", sjgames.address)
    company_site(studio_ip, studio, studio, false, 10, 50, 0)
    host.password_challenge(studio_ip, password(), 30)
    host.role("introversion", studio_ip)
end

local function initialize(new_world)
    if not host.has_world() then error("Initialized computers require company preparation") end
    local phase = host.opening_phase and host.opening_phase()
    local internic = "458.615.48.651"
    local public, internal, test = "234.773.0.666", "128.185.0.8", "128.185.0.4"
    local function company(name, mailbox, public_host)
        if not host.has_company(name) then host.company(name, mailbox, public_host, 0, 0, 0, 0, false) end
    end
    local function computer(role, address, name, owner, kind, speed, action, difficulty)
        if not host.host_exists(address) then return false end
        host.role(role, address)
        if host.has_computer(address) then return false end
        host.computer(address, name, owner, kind, speed, action, difficulty, true, true, false)
        host.revelation_version(address, 0.0)
        return true
    end
    if phase ~= "services" then
        company("Player", "", "")
        computer("gateway", "127.0.0.1", "Gateway", "Player", 0, 0, 0, 0)
        if phase == "gateway" then return nil end
    end
    company("Government", "", "")
    service_location(internic, "internic", "government")
    if computer("internic", internic, "InterNIC", "Government", 0, 15, 3, 0) and host.password_challenge then
        host.password_challenge(internic, challenge("internic"))
    end
    if host.fixed_location then early_fixed_sites() end
    company("Uplink", "internal@Uplink.net", (host.service_location or host.host_exists(public)) and public or "")
    service_location(public, "public", "uplink")
    computer("uplink-public", public, "Uplink Public Access Server", "Uplink", 0, -1, 0, 0)
    service_location(internal, "internal", "uplink")
    if computer("uplink-internal", internal, "Uplink Internal Services System", "Uplink", 0, 5, 9, 300) then
        for _, kind in ipairs({1, 2, 4}) do host.system(internal, kind, 5, true) end
        host.account(internal, "admin", password(), 1)
        if not host.seed_player_bank then
            local name = host.agent_name()
            host.account(internal, name, host.agent_code(), 5)
            host.account_field(internal, name, "Account Number", tostring(host.account_number()))
            if new_world then host.account_field(internal, name, "Created", created()) end
        end
    end
    service_location(test, "test", "uplink")
    if computer("uplink-test", test, "Uplink Test Machine", "Uplink", 0, 30, 1, 30) then
        host.system(test, 4, 1, true)
        host.account(test, "admin", "rosebud", 1)
    end
    if host.fixed_location then
        local credits = notices["uplink-credits"]
        fixed_location(credits.address, credits.name, credits.owner, true)
        fixed_computer(credits.address, credits.name, credits.owner, 0, 0, 0)
        host.role("uplink-credits", credits.address)
    end
    local bank = host.player_bank and bank_location() or host.bank_address()
    if computer("player-bank", bank, "Uplink International Bank", "Uplink", 8, 5, 9, 100) then
        for _, kind in ipairs({1, 4}) do host.system(bank, kind, 5, true) end
        if host.player_bank then host.player_bank(bank) end
        if host.seed_player_bank then host.seed_player_bank(host.random(0, 999998)) end
        if host.password_challenge then host.password_challenge(bank, challenge("bank")) end
        if not host.seed_player_bank then
            local number = tostring(host.account_number())
            host.account(bank, number, host.agent_code(), 3)
            host.account_field(bank, number, "Account Number", number)
        end
    end
    if host.service_link then
        host.service_link(internic)
        host.service_link(public)
    end
    return nil
end
local function password_challenges(count)
    for i = 0, count - 1 do
        host.password(i, challenge(host.password_kind(i)))
    end
    return nil
end

local function register()
    local number = host.bank_cursor()
    repeat
        number = ((number + host.random(0, 999998) + 0x80000000) & 0xffffffff) - 0x80000000
    until not host.bank_has(number)
    host.open_account(number, 3000, 3000, 3)
    host.register_services(5, created())
    for _, kind in ipairs({"social", "criminal", "academic"}) do
        host.register_record(kind)
    end
    return nil
end

local function recover_market()
    return host.existing_site(market, market_name, "Government") and market or ""
end
local function recover_notice(role)
    local site = notices[role]
    return site and host.existing_site(site.address, site.name, site.owner) and site.address or ""
end
local function recover_introversion()
    return host.existing_site(studio_ip, studio, studio) and studio_ip or ""
end
local function recover_protovision()
    host.recognize_site(game_ip, game_name, game_owner, game_password, game_difficulty)
    return nil
end

return {initialize=initialize, administration_cypher=function() return 300 end, recover_market=recover_market,
    recover_notice=recover_notice, recover_introversion=recover_introversion,
    recover_protovision=recover_protovision,
    password_challenges=password_challenges, register=register}
