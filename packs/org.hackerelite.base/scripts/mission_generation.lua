-- SPDX-License-Identifier: GPL-3.0-or-later
-- Supported subset and omitted startup work: docs/evidence/ordinary-missions.md.
local number, integer = host.ext_number, host.ext_integer
local add, sub, mul, div = host.ext_add, host.ext_sub, host.ext_mul, host.ext_div
local truncate, compare = host.ext_truncate, host.ext_compare
local function stored(value) return host.ext_store_float(value) end
local function normal(mean, variation)
    local sum, last = 0.0
    for _ = 1, 12 do
        last = add(mul(integer(host.random31()), number(0x1p-31)), number(sum))
        sum = stored(last)
    end
    mean, variation = number(mean + 0.0), number(variation + 0.0)
    local result = add(mul(div(variation, integer(3)), sub(last, integer(6))), mean)
    local low, high = sub(mean, variation), add(mean, variation)
    if compare(result, low) < 0 then result = low end
    if compare(result, high) > 0 then result = high end
    return result
end

-- Rows are native types 0..10; columns are Uplink ranks 0..16.
local weights = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {30,40,30,15,5,30,15,10,0,0,0,5,5,5,5,5,5},
    {30,40,30,15,40,10,15,5,0,0,0,5,5,5,5,5,5},
    {15,5,15,10,15,30,15,15,5,0,0,5,5,5,5,5,5},
    {25,15,25,60,40,30,20,15,15,5,0,5,5,5,5,5,5},
    {0,0,0,0,0,0,0,0,0,40,30,20,20,20,20,20,20},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,30,20,25,30,20,20,20,20,20,20},
    {0,0,0,0,0,0,35,25,20,5,10,20,20,20,20,20,20},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,40,25,30,20,20,20,20,20,20}
}
local ranks = {"unregistered", "registered", "beginner", "novice", "confident", "intermediate",
    "skilled", "experienced", "knowledgeable", "uber_skilled", "professional", "elite",
    "mage", "expert", "veteran", "techno_mage", "terminal"}
local excluded = {Player=true, Government=true, Uplink=true, ["Sample Company"]=true,
    ARC=true, Arunmor=true, ["Darwin Research Associates"]=true}

local function mission_type(rank)
    local draw = truncate(mul(mul(integer(host.random31()), number(0x1p-31)), integer(100)))
    local total = 0
    for kind, row in ipairs(weights) do
        total = total + row[rank + 1]
        if draw < total then return kind - 1 end
    end
    return 0
end

local function scaled_draw(bound)
    return (host.random(0, 0x7fffffff) * bound) >> 31
end

local function single_file(kind, date, employer, target, initial, connected, viewing_rank)
    local owner = host.computer_text(target, "company")
    if host.company_name(employer) == owner or not host.computer_flag(target, "bank") then return end
    local difficulty = math.max(2, truncate(normal(2.0, 2.0)))
    local mean = difficulty * (kind == 2 and 800 or 900)
    local variation = stored(mul(integer(mean), number(0.3)))
    local payment = truncate(number(stored(normal(mean, variation))))
    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100
    local acceptance = math.min(10, difficulty + scaled_draw(2))
    local size_value = normal(difficulty, stored(div(integer(difficulty), integer(3))))
    local size
    -- Theft rounds size through binary32; deletion truncates the extended result.
    if kind == 2 then
        size = truncate(size_value) + 1
    else
        size = truncate(add(number(stored(size_value)), integer(1)))
    end
    local title = string.sub(host.computer_text(target, "name"), 1, 3) .. "-data-" .. scaled_draw(99999)
    local encrypted = (kind == 2 or difficulty == 2) and 0 or
        math.min(7, truncate(normal(difficulty, difficulty // 2)))
    if not host.bank_fits(target, size) then
        host.bank_resize(target, host.bank_capacity(target) + size + 2)
    end
    local count = host.bank_count(target)
    local insertion = count == 0 and 0 or scaled_draw(count)
    local swaps = {}
    local shuffle = connected ~= host.computer_text(target, "address")
    if shuffle then
        local live = host.bank_live_count(target) + 1
        for _ = 1, live do
            swaps[#swaps + 1] = {scaled_draw(live), scaled_draw(live)}
        end
    end
    local prefix = "org.hackerelite.base:missions." .. (kind == 2 and "deletion." or "theft.")
    local descriptions = kind == 2 and {"mainframe", "sabotage", "key-files"} or {"rival", "remote", "research"}
    local description = descriptions[scaled_draw(3) + 1]
    local created = date - scaled_draw(96) * 3600 - scaled_draw(60) * 60
    if not initial then created = date end
    local details = prefix .. "details"
    if kind == 1 and encrypted > 0 then
        details = details .. (encrypted > 4 and ".heavy-encryption" or ".encrypted")
    end
    local id = host.file_offer(kind, employer, target, title, size, encrypted, insertion, difficulty, payment,
        viewing_rank or math.min(10, difficulty), acceptance, created,
        "org.hackerelite.base:world.company.name", prefix .. "description." .. description,
        prefix .. "public", details)
    if shuffle then host.bank_pack(target) end
    for _, swap in ipairs(swaps) do host.bank_swap(target, swap[1], swap[2]) end
    if shuffle then host.bank_pack(target) end
    host.offer_text(id, "employer", "company", host.company_name(employer))
    host.offer_integer(id, "public-details", "payment", payment)
    if kind == 1 then host.offer_integer(id, "public-details", "storage", size) end
    host.offer_integer(id, "public-details", "difficulty", difficulty)
    host.offer_reference(id, "public-details", "rank",
        "org.hackerelite.base:desktop.status.rating.uplink." .. ranks[acceptance + 1])
    host.offer_text(id, "details", "employer", host.company_name(employer))
    host.offer_text(id, "details", "location", host.computer_text(target, "name"))
    host.offer_text(id, "details", "address", host.computer_text(target, "address"))
    host.offer_integer(id, "details", "storage", size)
    for index = 1, host.offer_count() do
        if host.offer_date(index) < created then host.offer_move(id, index); break end
    end
end

local function academic(date, employer, initial)
    local difficulty = math.max(3, truncate(normal(3.0, 2.0)))
    local target = host.academic_computer()
    if target == 0 then return end
    local mean = difficulty * 1000
    local payment = truncate(number(stored(normal(mean, stored(mul(integer(mean), number(0.3)))))))
    local acceptance = math.min(10, difficulty + scaled_draw(2))
    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100
    local subtype = scaled_draw(4)
    local qualification
    if subtype == 3 then
        local qualifications = {"Diploma in Computing", "IEEE Accreditation", "Certified systems engineer",
            "Btec in IT", "Registered Uplink Agent"}
        qualification = qualifications[scaled_draw(#qualifications) + 1]
    end
    local field = subtype == 3 and "Other" or "University"
    local matches = {}
    for index = 1, host.record_count(target) do
        if host.record_has(target, index, field) then
            local value = host.record_value(target, index, field)
            if (subtype == 0 and value == "None") or
                (subtype == 1 and value ~= "None" and not host.contains(value, "1")) or
                (subtype == 2 and value ~= "None" and host.contains(value, "1")) or
                (subtype == 3 and not host.contains(value, qualification)) then
                matches[#matches + 1] = index
            end
        end
    end
    if #matches == 0 then return end
    local index = matches[scaled_draw(#matches) + 1]
    local person = host.record_value(target, index, "Name")
    if person == host.player_name() then return end
    if not host.person_known(person) then error("Academic mission person is unknown") end
    local first, second
    if subtype == 0 then
        local subjects = {"Computing", "Physics", "Electrical Engineering", "Mechanical Engineering",
            "Software Engineering", "Systems Engineering", "Management", "Artificial Intelligence",
            "Philosophy", "Media studies"}
        first, second = subjects[scaled_draw(#subjects) + 1], "1"
    elseif subtype == 1 then first, second = "1", "1"
    elseif subtype == 2 then first, second = "3", "3"
    else first, second = qualification, qualification end
    local variants = {"degree", "improve", "downgrade", "qualification"}
    local prefix = "org.hackerelite.base:missions.academic."
    local variant = variants[subtype + 1]
    local created = date - scaled_draw(96) * 3600 - scaled_draw(60) * 60
    if not initial then created = date end
    local id = host.record_offer(employer, target, person, field, first, second, difficulty, payment,
        math.min(10, difficulty), acceptance, created, "org.hackerelite.base:world.company.name",
        prefix .. "description." .. variant, prefix .. "public", prefix .. "details." .. variant)
    host.offer_contact(id, truncate(mul(integer(payment), number(1.1))),
        prefix .. "money." .. variant, prefix .. "target.friend", "")
    host.offer_text(id, "employer", "company", host.company_name(employer))
    host.offer_integer(id, "public-details", "payment", payment)
    host.offer_integer(id, "public-details", "difficulty", difficulty)
    host.offer_reference(id, "public-details", "rank",
        "org.hackerelite.base:desktop.status.rating.uplink." .. ranks[acceptance + 1])
    host.offer_text(id, "details", "location", host.computer_text(target, "name"))
    host.offer_text(id, "details", "address", host.computer_text(target, "address"))
    host.offer_text(id, "details", "person", person)
    if subtype == 0 then host.offer_text(id, "details", "subject", first) end
    if subtype == 3 then host.offer_text(id, "details", "qualification", qualification) end
    for position = 1, host.offer_count() do
        if host.offer_date(position) < created then host.offer_move(id, position); break end
    end
end

local function social_security(date, employer, initial)
    local difficulty = math.max(4, truncate(normal(4.0, 2.0)))
    local target = host.social_security_computer()
    if target == 0 then return end
    local mean = difficulty * 1200
    local payment = truncate(number(stored(normal(mean, stored(mul(integer(mean), number(0.3)))))))
    local acceptance = math.min(10, difficulty + scaled_draw(2))
    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100
    local subtype = scaled_draw(2)
    local matches = {}
    for index = 1, host.record_count(target) do
        if host.record_has(target, index, "Personal Status") then
            local value = host.record_value(target, index, "Personal Status")
            if (subtype == 0 and value ~= "Deceased") or (subtype == 1 and value == "Deceased") then
                matches[#matches + 1] = index
            end
        end
    end
    if #matches == 0 then return end
    local person = host.record_value(target, matches[scaled_draw(#matches) + 1], "Name")
    if person == host.player_name() then return end
    if not host.person_known(person) then error("Social-security mission person is unknown") end
    local status = subtype == 0 and "Deceased" or "Employed"
    local variant = subtype == 0 and "deceased" or "identity"
    local prefix = "org.hackerelite.base:missions.social-security."
    local created = date - scaled_draw(96) * 3600 - scaled_draw(60) * 60
    if not initial then created = date end
    local id = host.record_offer(employer, target, person, "Personal Status", status, status, difficulty, payment,
        math.min(10, difficulty), acceptance, created, "org.hackerelite.base:world.company.name",
        prefix .. "description." .. variant, prefix .. "public", prefix .. "details." .. variant)
    host.offer_contact(id, truncate(mul(integer(payment), number(1.1))),
        prefix .. "money", prefix .. "target", prefix .. "security")
    host.offer_text(id, "employer", "company", host.company_name(employer))
    host.offer_integer(id, "public-details", "payment", payment)
    host.offer_integer(id, "public-details", "difficulty", difficulty)
    host.offer_reference(id, "public-details", "rank",
        "org.hackerelite.base:desktop.status.rating.uplink." .. ranks[acceptance + 1])
    host.offer_text(id, "details", "location", host.computer_text(target, "name"))
    host.offer_text(id, "details", "address", host.computer_text(target, "address"))
    host.offer_text(id, "details", "person", person)
    for position = 1, host.offer_count() do
        if host.offer_date(position) < created then host.offer_move(id, position); break end
    end
end

local function criminal(date, employer, initial)
    local difficulty = math.max(5, truncate(normal(5.0, 2.0)))
    local target = host.criminal_computer()
    if target == 0 then return end
    local mean = difficulty * 1500
    local payment = truncate(number(stored(normal(mean, stored(mul(integer(mean), number(0.3)))))))
    local acceptance = math.min(10, difficulty + scaled_draw(2))
    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100
    local subtype = scaled_draw(3)
    local matches = {}
    for index = 1, host.record_count(target) do
        if host.record_has(target, index, "Convictions") then
            local value = host.record_value(target, index, "Convictions")
            if (subtype < 2 and value == "None") or (subtype == 2 and value ~= "None") then
                matches[#matches + 1] = index
            end
        end
    end
    if #matches == 0 then return end
    local person = host.record_value(target, matches[scaled_draw(#matches) + 1], "Name")
    if person == host.player_name() then return end
    if not host.person_known(person) then error("Criminal mission person is unknown") end
    local conviction = ({"Robbery", "High tech fraud", "None"})[subtype + 1]
    local variant = ({"rival", "hacker", "clear"})[subtype + 1]
    local prefix = "org.hackerelite.base:missions.criminal."
    local created = date - scaled_draw(96) * 3600 - scaled_draw(60) * 60
    if not initial then created = date end
    local id = host.record_offer(employer, target, person, "Convictions", conviction, conviction,
        difficulty, payment, math.min(10, difficulty), acceptance, created,
        "org.hackerelite.base:world.company.name", prefix .. "description." .. variant,
        prefix .. "public", prefix .. "details." .. variant)
    host.offer_contact(id, truncate(mul(integer(payment), number(1.1))),
        prefix .. "money." .. (subtype == 2 and "clear" or "discredit"), prefix .. "target." .. variant,
        prefix .. "security")
    host.offer_text(id, "employer", "company", host.company_name(employer))
    host.offer_integer(id, "public-details", "payment", payment)
    host.offer_integer(id, "public-details", "difficulty", difficulty)
    host.offer_reference(id, "public-details", "rank",
        "org.hackerelite.base:desktop.status.rating.uplink." .. ranks[acceptance + 1])
    host.offer_text(id, "details", "location", host.computer_text(target, "name"))
    host.offer_text(id, "details", "address", host.computer_text(target, "address"))
    host.offer_text(id, "details", "person", person)
    for position = 1, host.offer_count() do
        if host.offer_date(position) < created then host.offer_move(id, position); break end
    end
end

local function financial(date, employer, target, initial, draw_bank)
    if not host.financial_bank(target) then return end
    local difficulty = truncate(normal(5.0, 2.0))
    local payment
    if difficulty < 5 then
        payment = truncate(normal(6000.0, 1800.0))
        difficulty = 5
    else
        local mean = difficulty * 1200
        payment = truncate(normal(mean, stored(mul(integer(mean), number(0.3)))))
    end
    local acceptance = math.min(10, difficulty + scaled_draw(2))
    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100
    local count = host.financial_count(target)
    if count == 0 then return end
    local account = host.financial_number(target, scaled_draw(count) + 1)
    local person = host.financial_owner(target, account)
    if person == host.player_name() then return end
    local subtype = scaled_draw(3)
    local receiver
    if subtype == 2 then
        local destination = draw_bank()
        if not destination or not host.financial_bank(destination) then return end
        local destination_count = host.financial_count(destination)
        if destination_count == 0 then return end
        local destination_account = host.financial_number(destination, scaled_draw(destination_count) + 1)
        if destination == target and destination_account == account then return end
        if host.financial_player_account(destination, destination_account) or
            host.financial_player_account(target, account) then return end
        local amount = truncate(normal(1000000.0, 700000.0))
        amount = amount < 0 and -((-amount) // 100000) * 100000 or (amount // 100000) * 100000
        host.financial_credit(target, account, amount)
        local actor = host.financial_person(target, account)
        host.financial_transfer(target, account, destination, destination_account, amount, actor)
        receiver = host.financial_owner(destination, destination_account)
    end
    local mode = subtype == 0 and "Balance" or "Loan"
    local variant = subtype == 0 and "balance" or subtype == 1 and "loan" or "trace"
    local prefix = "org.hackerelite.base:missions.financial."
    local created = date - scaled_draw(96) * 3600 - scaled_draw(60) * 60
    if not initial then created = date end
    local create = subtype == 2 and host.financial_trace_offer or host.financial_offer
    local id = create(employer, target, account, receiver or mode, difficulty, payment,
        math.min(10, difficulty), acceptance, created, "org.hackerelite.base:world.company.name",
        prefix .. "description." .. variant, prefix .. "public", prefix .. "details." .. variant)
    host.offer_contact(id, truncate(mul(integer(payment), number(1.1))),
        prefix .. "money_reason", prefix .. "target", "")
    host.offer_text(id, "employer", "company", host.company_name(employer))
    host.offer_integer(id, "public-details", "payment", payment)
    host.offer_integer(id, "public-details", "difficulty", difficulty)
    host.offer_reference(id, "public-details", "rank",
        "org.hackerelite.base:desktop.status.rating.uplink." .. ranks[acceptance + 1])
    host.offer_text(id, "details", "location", host.computer_text(target, "name"))
    host.offer_text(id, "details", "address", host.computer_text(target, "address"))
    host.offer_text(id, "details", "person", person)
    host.offer_integer(id, "details", "account", account)
    for position = 1, host.offer_count() do
        if host.offer_date(position) < created then host.offer_move(id, position); break end
    end
end

local function account_change(date, employer, source, destination, initial)
    if not host.financial_bank(source) or not host.financial_bank(destination) then return end
    local difficulty = truncate(normal(7.0, 2.0))
    local mean, variation = 11900.0, 3570.0
    if difficulty < 7 then difficulty = 7
    else
        mean = stored(integer(difficulty * 1700))
        variation = stored(mul(integer(difficulty * 1700), number(0.3)))
    end
    local payment = stored(normal(mean, variation))
    local acceptance = math.min(10, difficulty + scaled_draw(3))
    local source_count, destination_count = host.financial_count(source), host.financial_count(destination)
    -- Both selectors run before the native null checks. Empty banks draw no index.
    local from = source_count > 0 and host.financial_number(source, scaled_draw(source_count) + 1)
    local to = destination_count > 0 and host.financial_number(destination, scaled_draw(destination_count) + 1)
    if not from or not to then return end
    local owner = host.financial_owner(source, from)
    if owner == host.player_name() or host.financial_owner(destination, to) == host.player_name() then return end
    local balance = host.financial_balance(source, from)
    local amount = truncate(normal(stored(mul(integer(balance), number(0.5))),
        stored(mul(integer(balance), number(0x1.99999ap-2)))))
    amount = amount < 0 and -((-amount) // 500) * 500 or (amount // 500) * 500
    if amount <= 0 then return end
    if amount > balance then amount = truncate(mul(integer(balance), number(0.9))) end
    payment = truncate(number(payment))
    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100
    local created = date - scaled_draw(96) * 3600 - scaled_draw(60) * 60
    if not initial then created = date end
    local prefix = "org.hackerelite.base:missions.account-change."
    local id = host.account_change_offer(employer, source, from, destination, to, amount,
        difficulty, payment, math.min(10, difficulty), acceptance, created,
        "org.hackerelite.base:world.company.name", prefix .. "description",
        prefix .. "public", prefix .. "details")
    host.offer_contact(id, truncate(mul(integer(payment), number(1.1))),
        prefix .. "money", prefix .. "target", prefix .. "security")
    host.offer_text(id, "employer", "company", host.company_name(employer))
    host.offer_integer(id, "public-details", "payment", payment)
    host.offer_integer(id, "public-details", "difficulty", difficulty)
    host.offer_reference(id, "public-details", "rank",
        "org.hackerelite.base:desktop.status.rating.uplink." .. ranks[acceptance + 1])
    host.offer_text(id, "details", "location", host.computer_text(source, "name"))
    host.offer_text(id, "details", "address", host.computer_text(source, "address"))
    host.offer_text(id, "details", "owner", owner)
    host.offer_integer(id, "details", "account", from)
    host.offer_integer(id, "details", "amount", amount)
    host.offer_text(id, "details", "destination", host.computer_text(destination, "name"))
    host.offer_text(id, "details", "destination_address", host.computer_text(destination, "address"))
    host.offer_integer(id, "details", "destination_account", to)
    host.offer_text(id, "contact-target", "location", host.computer_text(source, "name"))
    for position = 1, host.offer_count() do
        if host.offer_date(position) < created then host.offer_move(id, position); break end
    end
end

local function remove_computer(date, employer, target, initial)
    local difficulty = truncate(normal(6.0, 2.0))
    local mean, variation = 9600.0, 2880.0
    if difficulty < 6 then difficulty = 6
    else
        mean = stored(integer(difficulty * 1600))
        variation = stored(mul(integer(difficulty * 1600), number(0.3)))
    end
    local payment = stored(normal(mean, variation))
    local acceptance = math.min(10, difficulty + scaled_draw(3))
    payment = truncate(number(payment))
    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100
    local created = date - scaled_draw(96) * 3600 - scaled_draw(60) * 60
    if not initial then created = date end
    local prefix = "org.hackerelite.base:missions.remove-computer."
    local id = host.remove_computer_offer(employer, target, difficulty, payment,
        math.min(10, difficulty), acceptance, created, "org.hackerelite.base:world.company.name",
        prefix .. "description", prefix .. "public", prefix .. "details")
    host.offer_contact(id, truncate(mul(integer(payment), number(1.1))), prefix .. "money", prefix .. "target", "")
    host.offer_text(id, "employer", "company", host.company_name(employer))
    host.offer_integer(id, "public-details", "payment", payment)
    host.offer_integer(id, "public-details", "difficulty", difficulty)
    host.offer_reference(id, "public-details", "rank",
        "org.hackerelite.base:desktop.status.rating.uplink." .. ranks[acceptance + 1])
    host.offer_text(id, "details", "location", host.computer_text(target, "name"))
    host.offer_text(id, "details", "address", host.computer_text(target, "address"))
    host.offer_text(id, "contact-target", "company", host.computer_text(target, "company"))
    for position = 1, host.offer_count() do
        if host.offer_date(position) < created then host.offer_move(id, position); break end
    end
end

local function pick_person(count)
    local people = {}
    for i = 1, count do
        if host.person_targetable(i) and host.person_status(i) == 0 then people[#people + 1] = i end
    end
    if #people == 0 then return host.create_person() end
    return host.person_name(people[scaled_draw(#people) + 1])
end

local function remove_user(date, employer, initial, count)
    local difficulty = truncate(normal(8.0, 2.0))
    local mean, variation = 15200.0, 4560.0
    if difficulty < 8 then difficulty = 8
    else
        mean = stored(integer(difficulty * 1900))
        variation = stored(mul(integer(difficulty * 1900), number(0.3)))
    end
    local payment = stored(normal(mean, variation))
    local acceptance = math.min(10, difficulty + scaled_draw(3))
    local person = pick_person(count)
    if person == "PLAYER" then return end

    payment = truncate(number(payment))
    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100
    local created = date - scaled_draw(96) * 3600 - scaled_draw(60) * 60
    if not initial then created = date end
    local prefix = "org.hackerelite.base:missions.remove-user."
    local id = host.remove_user_offer(employer, person, difficulty, payment, math.min(10, difficulty),
        acceptance, created, "org.hackerelite.base:world.company.name", prefix .. "description",
        prefix .. "public", prefix .. "details")
    host.offer_contact(id, truncate(mul(integer(payment), number(1.1))), prefix .. "money", "", prefix .. "security")
    host.offer_text(id, "employer", "company", host.company_name(employer))
    host.offer_integer(id, "public-details", "payment", payment)
    host.offer_integer(id, "public-details", "difficulty", difficulty)
    host.offer_reference(id, "public-details", "rank",
        "org.hackerelite.base:desktop.status.rating.uplink." .. ranks[acceptance + 1])
    host.offer_text(id, "details", "person", person)
    for position = 1, host.offer_count() do
        if host.offer_date(position) < created then host.offer_move(id, position); break end
    end
end

local function computer_pool(mask, index)
    local candidates, first_named = {}, {}
    for position = 1, host.computer_count() do
        local i = index and index(position) or position
        local name = host.computer_text(i, "name")
        local target = first_named[name] or i
        first_named[name] = target
        -- The native pool looks up every name occurrence through the first match.
        if (host.computer_integer(target, "type") & mask) ~= 0 and host.computer_flag(target, "targetable") and
            host.computer_flag(target, "running") and host.computer_text(target, "company") ~= "Government" then
            candidates[#candidates + 1] = target
        end
    end
    return candidates
end

local function low_security(target)
    return not host.system_running(target, 1) and not host.system_running(target, 2)
        and host.computer_integer(target, "trace-action") <= 7
end

local function company_index_count()
    return host.company_index_count and host.company_index_count() or host.company_count()
end

local function company_pool(count)
    local companies = {}
    local employer_count, first_owner, multiple_owners = 0, nil, false
    local index = host.company_index
    for position = 1, count do
        local company = index and index(position) or position
        local name = host.company_name(company)
        companies[position] = not excluded[name] and host.company_type(company) ~= 0 and company
        if companies[position] then
            employer_count = employer_count + 1
            first_owner = first_owner or name
            multiple_owners = multiple_owners or name ~= first_owner
        end
    end
    return companies, employer_count, first_owner, multiple_owners
end

local function draw_company(companies)
    local company
    repeat company = companies[scaled_draw(#companies) + 1] until company
    return company
end

local function starter(date, deletion)
    local companies, employer_count, first_owner, multiple_owners = company_pool(company_index_count())
    if employer_count == 0 then return nil end
    local targets = computer_pool(2, host.computer_index)
    local function can_pair()
        for _, target in ipairs(targets) do
            if low_security(target) and (multiple_owners or host.computer_text(target, "company") ~= first_owner) then
                return true
            end
        end
        return false
    end
    local kind = deletion and 2 or 1
    if #targets == 0 then
        local employer = draw_company(companies)
        local target = host.internal_services(draw_company(companies))
        if host.company_name(employer) ~= host.computer_text(target, "company") and low_security(target) then
            single_file(kind, date, employer, target, false, "", 2)
            return nil
        end
        targets = computer_pool(2, host.computer_index)
    end
    if not can_pair() then return nil end
    local employer, target
    repeat
        employer = draw_company(companies)
        repeat target = targets[scaled_draw(#targets) + 1] until low_security(target)
    until host.company_name(employer) ~= host.computer_text(target, "company")
    single_file(kind, date, employer, target, false, "", 2)
    return nil
end

local function frame_user(date, employer, person, choose_site)
    local difficulty = math.max(9, math.min(10, truncate(normal(9.0, 2.0))))
    local mean = difficulty * 2200
    local deviation = difficulty == 9 and 5940.0 or stored(mul(integer(mean), number(0.3)))
    local payment = stored(normal(stored(integer(mean)), deviation))
    local acceptance = math.min(10, difficulty + scaled_draw(3))
    payment = truncate(number(payment))
    local quoted = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100
    local branch = scaled_draw(3)
    local crime = ({"HACKING", "FINANCIAL", "DESTROYALL"})[branch + 1]
    local variant = ({"hacking", "financial", "destruction"})[branch + 1]
    local site = branch == 0 and 0 or choose_site(branch == 1 and 8 or 2)
    payment = site == 0 and quoted or truncate(mul(integer(quoted), number(1.2)))
    -- The native factory discards the local backdate before publishing.
    scaled_draw(96)
    scaled_draw(60)
    local residence = host.person_local_host(person)
    if residence == "" then return end
    local prefix = "org.hackerelite.base:missions.frame-user."
    local id = host.frame_user_offer(employer, person, crime, site, difficulty, payment, difficulty, acceptance, date,
        "org.hackerelite.base:world.company.name", prefix .. variant .. ".description", prefix .. "public",
        prefix .. variant .. ".details")
    local security = branch < 2 and prefix .. variant .. ".security" or ""
    host.offer_contact(id, truncate(mul(integer(payment), number(1.1))), prefix .. "money", prefix .. "target", security)
    host.offer_text(id, "employer", "company", host.company_name(employer))
    host.offer_integer(id, "public-details", "payment", quoted)
    host.offer_integer(id, "public-details", "difficulty", difficulty)
    host.offer_reference(id, "public-details", "rank",
        "org.hackerelite.base:desktop.status.rating.uplink." .. ranks[acceptance + 1])
    host.offer_text(id, "details", "person", person)
    host.offer_text(id, "details", "residence", residence)
    if site ~= 0 then
        host.offer_text(id, "details", "site", host.computer_text(site, "name"))
        host.offer_text(id, "details", "address", host.computer_text(site, "address"))
    end
    for position = 1, host.offer_count() do
        if host.offer_date(position) < date then host.offer_move(id, position); break end
    end
end

local function attempts(date, rank, count, initial, connected)
    if rank < 0 or rank > 16 then error("Unsupported generation rank") end
    local companies, targets, eligible, banks = {}, {}, {}, {}
    local employer_count, any_target = 0, false
    local function refresh_companies()
        local count = company_index_count()
        if count ~= #companies then companies, employer_count = company_pool(count) end
    end
    local observed_computers
    local function refresh_targets()
        targets, eligible, any_target = computer_pool(2, host.computer_index), {}, false
        banks = computer_pool(8, host.computer_index)
        for _, target in ipairs(targets) do
            eligible[target] = low_security(target)
            any_target = any_target or eligible[target]
        end
        observed_computers = host.computer_count()
    end
    local function choose_framing_site(mask)
        if host.computer_count() == 0 then error("Framing requires a populated computer index") end
        local pool = computer_pool(mask, host.computer_index)
        if #pool > 0 then return pool[scaled_draw(#pool) + 1] end
        refresh_companies()
        local owner = draw_company(companies)
        if mask == 8 then return host.public_bank(owner) end
        return host.internal_services(owner)
    end
    local function draw_bank()
        if #banks > 0 then return banks[scaled_draw(#banks) + 1] end
        if observed_computers == 0 or not host.financial_world_known or not host.financial_world_known() then return end
        local bank = host.public_bank(draw_company(companies))
        refresh_targets()
        return bank
    end
    refresh_companies()
    if employer_count == 0 then return nil end
    refresh_targets()
    for _ = 1, count do
        refresh_companies()
        if observed_computers ~= host.computer_count() then refresh_targets() end
        local kind = mission_type(rank)
        local employer = draw_company(companies)
        if kind == 1 or kind == 2 then
            local family = scaled_draw(2)
            if family == 0 then
                local target
                if any_target then
                    repeat target = targets[scaled_draw(#targets) + 1] until eligible[target]
                elseif #targets == 0 and observed_computers > 0 and host.internal_services then
                    local created = host.internal_services(draw_company(companies))
                    if low_security(created) then target = created end
                end
                if target then single_file(kind, date, employer, target, initial, connected) end
            else
                local candidates = computer_pool(0x46, host.computer_index)
                local target
                if #candidates == 0 then
                    target = host.internal_services(draw_company(companies))
                else
                    target = candidates[scaled_draw(#candidates) + 1]
                end
                if host.computer_text(target, "company") ~= host.company_name(employer) then
                    if kind == 1 then host.all_theft(employer, target)
                    else host.all_deletion(employer, target) end
                end
            end
        elseif kind == 3 then
            local target = draw_bank()
            if target then financial(date, employer, target, initial, draw_bank) end
        elseif kind == 7 then
            local source = draw_bank()
            if source then
                local destination = draw_bank()
                if destination then account_change(date, employer, source, destination, initial) end
            end
        elseif kind == 8 then
            if host.computer_count() == 0 then error("Remove-computer generation requires a populated world index") end
            local candidates = computer_pool(4, host.computer_index)
            local target
            if #candidates == 0 then
                local owner = draw_company(companies)
                target = host.central_mainframe(owner)
            else target = candidates[scaled_draw(#candidates) + 1] end
            remove_computer(date, employer, target, initial)
        elseif kind == 10 and host.person_count then
            local count = host.person_count()
            if count > 0 then remove_user(date, employer, initial, count) end
        elseif kind == 5 and host.frame_user_offer then
            local count = host.person_count()
            if count > 0 then frame_user(date, employer, pick_person(count), choose_framing_site) end
        elseif kind == 4 then
            local family = scaled_draw(3)
            if family == 0 then academic(date, employer, initial)
            elseif family == 1 then social_security(date, employer, initial)
            elseif family == 2 then criminal(date, employer, initial) end
        end
    end
    return nil
end
local function temporary_password()
    local bytes, words, start = host.resource("data/wordlist.txt"), {}, nil
    for i = 1, #bytes + 1 do
        local b = string.byte(bytes, i)
        if b == 0 then error("NUL in trace password pool is unsupported") end
        if b == nil or b == 32 or (b >= 9 and b <= 13) then
            if start then words[#words + 1] = string.sub(bytes, start, i - 1); start = nil end
        elseif not start then start = i end
    end
    if #words == 0 then error("Empty trace password pool") end
    local capacity = 100 * ((#words + 99) // 100)
    local slot
    repeat slot = scaled_draw(capacity) + 1 until slot <= #words
    return words[slot]
end
local function trace_hacker(date, target, hacker)
    local difficulty = truncate(normal(7.0, 2.0))
    local payment
    if difficulty < 7 then
        payment = truncate(normal(12600.0, 3780.0)); difficulty = 7
    else
        local mean = difficulty * 1800
        payment = truncate(normal(mean, stored(mul(integer(mean), number(0.3)))))
    end
    local acceptance = math.min(10, difficulty + scaled_draw(3))
    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100
    local username, password, code
    if host.computer_integer(target, "type") == 2 then
        password = temporary_password()
        local a, b, c, d = scaled_draw(26), scaled_draw(26), scaled_draw(26), scaled_draw(26)
        username = "temp" .. string.char(97 + d, 97 + c, 97 + b, 97 + a)
        code = host.trace_account(target, username, password, 3)
    end
    local prefix = "org.hackerelite.base:missions.trace."
    local owner = host.computer_text(target, "company")
    local contact = "internal@" .. owner .. ".net"
    local details = prefix .. (code and "details.credentials" or "details")
    local id = host.trace_offer(target, hacker, difficulty, payment, math.min(difficulty, 10), acceptance, date,
        contact, "org.hackerelite.base:world.company.name", prefix .. "description", prefix .. "public", details)
    host.offer_priority(id, hacker == "PLAYER")
    if code then host.offer_code(id, host.computer_text(target, "address"), code) end
    host.offer_contact(id, truncate(mul(integer(payment), number(1.1))),
        prefix .. "money_reason", prefix .. "target", prefix .. "security")
    host.offer_text(id, "employer", "company", owner)
    host.offer_integer(id, "public-details", "payment", payment)
    host.offer_integer(id, "public-details", "difficulty", difficulty)
    host.offer_reference(id, "public-details", "rank",
        "org.hackerelite.base:desktop.status.rating.uplink." .. ranks[acceptance + 1])
    host.offer_text(id, "details", "location", host.computer_text(target, "name"))
    host.offer_text(id, "details", "address", host.computer_text(target, "address"))
    host.offer_date_reference(id, "details", "incident_date", "org.hackerelite.base:calendar.short", date)
    if code then
        host.offer_text(id, "details", "username", username)
        host.offer_text(id, "details", "password", password)
    end
    for position = 1, host.offer_count() do
        if host.offer_date(position) < date then host.offer_move(id, position); break end
    end
end
local function hacked_news(target)
    local name = host.computer_text(target, "name")
    local group = name == "International Social Security Database" and "social" or
        name == "International Academic Database" and "academic" or
        name == "Global Criminal Database" and "criminal" or
        host.computer_integer(target, "type") == 8 and "bank" or nil
    if not group then return end
    local recent = host.hack_recent()
    local count = recent >= 0 and recent <= 1 and 1 or recent == 2 and 2 or recent == 3 and 3 or "again"
    local choices = {}
    if count == "again" then
        for i = 1, 3 do choices[i] = tostring(scaled_draw(3)) end
    end
    local variant = count == "again" and count or ({"first", "second", "third"})[count]
    local prefix = "org.hackerelite.base:missions.hacked." .. group .. "." .. variant
    host.hack_news(target, prefix .. ".headline", prefix .. ".details")
    host.hack_news_argument("details", "occurred", host.hack_date())
    if group == "bank" then
        host.hack_news_argument("headline", "name", name)
        host.hack_news_argument("details", "name", name)
        if count ~= 2 then
            host.hack_news_argument("details", "company", host.computer_text(target, "company"))
        end
    end
    if count == "again" then
        host.hack_news_argument("headline", "choice1", choices[1])
        for i = 1, 3 do host.hack_news_argument("details", "choice" .. i, choices[i]) end
    end
end
local function computer_hacked(date, target, hacker)
    -- Older births could give space-owned background logs positive suspicion.
    if hacker == " " and not host.hack_actor_known() then return "declined" end
    host.hack_incident(target, 1)
    hacked_news(target)
    if host.computer_integer(target, "trace-action") < 8 then return "trace-action" end
    if not host.hack_actor_known() then error("Investigation actor is unavailable") end
    if hacker ~= "PLAYER" and scaled_draw(100) > 29 then return "chance" end
    local address = host.computer_text(target, "address")
    for i = 1, host.offer_count() do
        if host.offer_type(i) == 6 and host.offer_hacker(i) == hacker and host.offer_first_link(i) == address then
            return "duplicate"
        end
    end
    trace_hacker(date, target, hacker)
    return "created"
end
local function stolen_news()
    local target = host.theft_source()
    local recent = host.theft_recent()
    local occurrence = recent == 2 and "second" or recent == 3 and "third" or
        (recent >= 0 and recent <= 1) and "first" or "again"
    local total = host.theft_total()
    local rounded = total < 0 and -((-total) // 10) * 10 or (total // 10) * 10
    local category = host.theft_category()
    local prefix = "org.hackerelite.base:missions.theft.news."
    host.theft_news(prefix .. "headline", prefix .. "details")
    host.theft_news_argument("headline", "category", category)
    host.theft_news_argument("details", "occurrence", occurrence)
    host.theft_news_argument("details", "category", category)
    host.theft_news_argument("details", "company", host.computer_text(target, "company"))
    host.theft_news_argument("details", "size", tostring(rounded))
end
local function money_transferred(date, hacker, initial)
    if hacker ~= "PLAYER" and scaled_draw(100) > 29 then return "chance" end
    local target = host.transfer_source()
    local account, amount = host.transfer_account(), host.transfer_amount()
    local difficulty = math.max(8, truncate(normal(8.0, 2.0)))
    local mean = difficulty * 1800
    local payment = truncate(normal(mean, stored(mul(integer(mean), number(0.3)))))
    local acceptance = math.min(10, difficulty + scaled_draw(3))
    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100
    local password, code = host.transfer_password(), host.transfer_code()
    local backdate = date - scaled_draw(96) * 3600 - scaled_draw(60) * 60
    local prefix = "org.hackerelite.base:missions.trace.transfer."
    local owner = host.computer_text(target, "company")
    local contact = "internal@" .. owner .. ".net"
    local id = host.trace_offer(target, hacker, difficulty, payment, math.min(difficulty, 10), acceptance,
        initial and backdate or date, contact, "org.hackerelite.base:world.company.name", prefix .. "description",
        "org.hackerelite.base:missions.trace.public", prefix .. "details")
    host.offer_priority(id, hacker == "PLAYER")
    host.offer_code(id, host.computer_text(target, "address"), code)
    host.offer_contact(id, truncate(mul(integer(payment), number(1.1))),
        prefix .. "money_reason", prefix .. "target", prefix .. "security")
    host.offer_text(id, "employer", "company", owner)
    host.offer_integer(id, "public-details", "payment", payment)
    host.offer_integer(id, "public-details", "difficulty", difficulty)
    host.offer_reference(id, "public-details", "rank",
        "org.hackerelite.base:desktop.status.rating.uplink." .. ranks[acceptance + 1])
    host.offer_text(id, "details", "location", host.computer_text(target, "name"))
    host.offer_text(id, "details", "address", host.computer_text(target, "address"))
    host.offer_integer(id, "details", "account", account)
    host.offer_integer(id, "details", "amount", amount)
    host.offer_text(id, "details", "password", password)
    host.offer_date_reference(id, "details", "incident_date", "org.hackerelite.base:calendar.short", date)
    for position = 1, host.offer_count() do
        if host.offer_date(position) < (initial and backdate or date) then host.offer_move(id, position); break end
    end
    return "created"
end

local function all_theft(date, initial, connected)
    local difficulty = math.max(5, truncate(normal(5.0, 2.0)))
    local kind = host.source_kind()
    if kind == 4 then difficulty = difficulty + 1
    elseif kind == 64 then difficulty = difficulty + 2 end
    local mean = difficulty * 1500
    local payment = truncate(number(stored(normal(mean, stored(mul(integer(mean), number(0.3)))))))
    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100
    local acceptance = math.min(10, difficulty + scaled_draw(2))
    local delivery = host.file_server()
    local password = temporary_password()
    local d, c, b, a = scaled_draw(26), scaled_draw(26), scaled_draw(26), scaled_draw(26)
    local username = "temp" .. string.char(97 + a, 97 + b, 97 + c, 97 + d)
    local code = host.account(username, password, 3)
    local categories, suffixes = {"SCIENTIFIC", "CORPORATE", "CUSTOMER", "SOFTWARE"}, {"rsrch", "corp", "custmr", "softw"}
    local category = scaled_draw(4) + 1
    local count = truncate(normal(10.0, 5.0))
    local encrypted = math.min(7, truncate(normal(difficulty, difficulty)))
    local total = 0
    for index = 0, count - 1 do
        local title = string.sub(host.source_text("company"), 1, 4) .. "-" .. suffixes[category] .. " " .. index .. ".dat"
        local size = truncate(normal(10.0, 5.0))
        total = total + size
        while not host.file_fits(size) do host.file_resize(host.file_capacity() + size) end
        host.file_put(title, size, encrypted)
    end
    if connected ~= host.source_text("address") then
        host.file_pack()
        local live = host.file_count()
        for _ = 1, live do host.file_swap(scaled_draw(live), scaled_draw(live)) end
        host.file_pack()
    end
    if host.delivery_capacity() < total then host.delivery_resize(total) end
    local created = date - scaled_draw(96) * 3600 - scaled_draw(60) * 60
    if not initial then created = date end
    local prefix = "org.hackerelite.base:missions.theft.all."
    local variant = ({"scientific", "corporate", "customer", "software"})[category]
    host.offer(difficulty, payment, math.min(10, difficulty), acceptance, created, count, total, categories[category],
        prefix .. "description." .. variant, prefix .. "public" .. (kind == 64 and ".lan" or ""),
        prefix .. "details." .. variant, prefix .. "money", truncate(mul(integer(payment), number(1.1))), code)
    host.text_integer("public", "payment", payment)
    host.text_integer("public", "difficulty", difficulty)
    host.text_integer("public", "storage", (total // 10) * 10)
    host.text_reference("public", "rank", "org.hackerelite.base:desktop.status.rating.uplink." .. ranks[acceptance + 1])
    host.text("target", "company", host.source_text("company"))
    host.text("details", "location", host.source_text("name"))
    host.text("details", "address", host.source_text("address"))
    host.text("details", "delivery_name", host.delivery_name())
    host.text("details", "delivery_address", delivery)
    host.text("details", "username", username)
    host.text("details", "password", password)
    local position = host.offer_count()
    for index = 0, position - 1 do if host.offer_date(index) < created then position = index; break end end
    host.offer_position(position)
    return nil
end

local function all_deletion(date, initial, connected)
    local difficulty = math.max(5, truncate(normal(5.0, 2.0)))
    local kind = host.source_kind()
    if kind == 4 then difficulty = difficulty + 1
    elseif kind == 64 then difficulty = difficulty + 2 end
    local mean = difficulty * 1400
    local payment = truncate(number(stored(normal(mean, stored(mul(integer(mean), number(0.3)))))))
    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100
    local acceptance = math.min(10, difficulty + scaled_draw(2))
    local categories, suffixes = {"SCIENTIFIC", "CORPORATE", "CUSTOMER", "SOFTWARE"}, {"rsrch", "corp", "custmr", "softw"}
    local category = scaled_draw(4) + 1
    local count = truncate(normal(10.0, 5.0))
    local encrypted = truncate(normal(difficulty, difficulty))
    for index = 0, count - 1 do
        local title = string.sub(host.source_text("company"), 1, 4) .. "-" .. suffixes[category] .. " " .. index .. ".dat"
        local size = truncate(normal(10.0, 5.0))
        while not host.file_fits(size) do host.file_resize(host.file_capacity() + size) end
        host.file_put(title, size, encrypted)
    end
    if connected ~= host.source_text("address") then
        host.file_pack()
        local live = host.file_count()
        for _ = 1, live do host.file_swap(scaled_draw(live), scaled_draw(live)) end
        host.file_pack()
    end
    local created = date - scaled_draw(96) * 3600 - scaled_draw(60) * 60
    if not initial then created = date end
    local prefix = "org.hackerelite.base:missions.delete.all."
    local variant = ({"scientific", "corporate", "customer", "software"})[category]
    host.offer(difficulty, payment, math.min(10, difficulty), acceptance, created, categories[category],
        prefix .. "description." .. variant, prefix .. "public" .. (kind == 64 and ".lan" or ""),
        prefix .. "details." .. variant, prefix .. "money", truncate(mul(integer(payment), number(1.1))))
    host.text_integer("public", "payment", payment)
    host.text_integer("public", "difficulty", difficulty)
    host.text_reference("public", "rank", "org.hackerelite.base:desktop.status.rating.uplink." .. ranks[acceptance + 1])
    host.text("target", "company", host.source_text("company"))
    host.text("details", "location", host.source_text("name"))
    host.text("details", "address", host.source_text("address"))
    host.text("details", "contact", host.contact())
    local position = host.offer_count()
    for index = 0, position - 1 do if host.offer_date(index) < created then position = index; break end end
    host.offer_position(position)
    return nil
end

return {
    initialize=function(date, rank) return attempts(date, rank, 20, true, "") end,
    generate=function(date, rank, connected) return attempts(date, rank, 1, false, connected) end,
    starter=starter,
    next_deadline=function(date, initial) return initial and date or date + 720 * 60 end,
    computer_hacked=computer_hacked,
    lan_caught=function(date, target, hacker)
        trace_hacker(date, target, hacker)
        return "created"
    end,
    file_completed=function(date, hacker)
        if host.completed_kind() == 1 then stolen_news() end
        if hacker ~= "PLAYER" and scaled_draw(100) > 29 then return "chance" end
        trace_hacker(date, host.completed_target(), hacker)
        return "created"
    end,
    money_transferred=money_transferred,
    all_theft=all_theft,
    all_deletion=all_deletion
}
