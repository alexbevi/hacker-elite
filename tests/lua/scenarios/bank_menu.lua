-- SPDX-License-Identifier: GPL-3.0-or-later
local title, account, statement = "bank_maintitle", "bank_option0", "bank_option1"
local transfer, done = "bank_option2", "bank_option4"
local owner, close = "accountscreen_accountname", "accountscreen_close"
local user, code, proceed = "useridscreen_name", "useridscreen_code", "useridscreen_proceed"

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function key(name)
    host.key(name, false)
end

local function tick(elapsed)
    host.tick(elapsed)
    local error = host.diagnostic()
    assert(error == "", error)
end

local function wait(count)
    for i = 1, count or 12 do tick(110) end
end

local function enter(id, value)
    click(id)
    host.text_input(value)
end

local function manage(bank)
    click("menuscreentext 2 2 " .. bank)
    assert(host.caption("useridscreen_subtitle") == "Log in" and host.caption(user) == "")
end

local function legacy(unavailable, expected_owner)
    local menu = host.control(title)
    local local_pane = host.control("finance_title")
    for i = 1, 4 do
        local option = "bank_option" .. i
        assert(host.bounds(option, "x") == 140 and host.bounds(option, "y") == 125 + i * 30)
        click(i % 2 == 1 and "bank_icon" .. i or option)
        assert(host.modal() and host.control(title) == menu and host.connected())
        assert(host.caption("msgbox_title") == unavailable)
        host.dismiss()
    end
    click(account)
    assert(not host.exists(title) and host.exists(close), host.diagnostic())
    assert(host.connected() and host.control("finance_title") == local_pane)
    assert(host.caption(owner) == expected_owner and host.bounds(owner, "w") == 200)
    assert(host.bounds("accountscreen_accountnumber", "x") == 190)
    return nil
end

local function opened(bank, number, password, holder, custom, restore)
    if restore then
        manage(bank)
        enter(user, number)
        enter(code, password)
        click(proceed)
    else
        click("bank_registration_continue")
    end
    wait()
    local grant = host.principal()
    assert(grant ~= 0 and host.security() == 3 and host.owner() == holder)
    assert(host.balance() == (custom and 75 or 0) and host.loan() == (custom and 4 or 0))
    click(account)
    wait()
    assert(host.caption(owner) == holder)
    click(close)
    wait()
    assert(host.exists(account) and host.principal() == grant and host.owner() == holder)
    return nil
end

local balance, loan = "accountscreen_balance", "accountscreen_loan"
local source, amount = "s_accno_value -1 -1", "amount_value 0 0"
local back, scroll = "logscreen_close", "scrolldown logscreen_scroll"

local function connect(bank, link, company)
    click("linksscreen_link " .. link)
    for i = 1, 40 do
        if not host.exists("dialler.number") then break end
        tick(110)
    end
    wait()
    assert(host.connected() and host.destination() == bank and host.principal() == 0)
    assert(host.caption("menuscreen_maintitle") == company)
    manage(bank)
end

local function home()
    click("worldmap_connect")
    click("disconnectedscreen_click 0 127.0.0.1")
    wait()
    assert(not host.connected() and not host.has_account())
end

local function launch(menu)
    click("hud_software")
    wait(6)
    click("hud_swmenu " .. menu)
    wait(6)
    click("hud_software 0")
end

local function discover(password)
    launch(4)
    local task = host.task("Password_Breaker")
    assert(task ~= 0)
    click("useridscreen_image")
    assert(host.tracing())
    for i = 1, 5000 do
        if host.caption(code) == password then break end
        tick(100)
    end
    assert(host.caption(code) == password and host.principal() == 0)
    if host.breaking() then click("passwordbreaker_close " .. task) end
end

local function reload(pack, variant)
    host.select_manifest(pack, variant)
    key("F5")
end

local function reject_layout(pack, id)
    local original = host.control(id)
    reload(pack, "invalid")
    assert(host.diagnostic() ~= "" and host.modal())
    assert(host.control(id) == original and not host.exists("partial"))
    click("msgbox_close")
end

local function preview_menu(grant)
    tick(300)
    local before = host.record()
    local function unchanged()
        assert(host.principal() == grant and host.record() == before)
    end
    local x = host.bounds(done, "x")
    assert(x > -300 and x < 140)
    reject_layout("teller", done)
    unchanged()
    reload("teller", "replacement")
    local history = host.control("history")
    x = host.bounds("history", "x")
    assert(x >= 80 and x < 85 and not host.exists(done))
    unchanged()
    click("invalid")
    assert(host.contains(host.diagnostic(), "Invalid bank menu destination"))
    assert(host.modal() and not host.exists(close))
    unchanged()
    click("msgbox_close")
    click("history")
    click(back)
    assert(host.control("history") ~= history)
    unchanged()

    reload("teller", "routing")
    history = host.control("history")
    click("history")
    host.key("Space", true)
    assert(host.control("history") == history and not host.exists(back))
    key("Space")
    assert(host.exists(back) and not host.exists("history"))
    click(back)
    assert(host.control("history") ~= history)
    unchanged()
    reload("teller", "original")
    assert(host.exists(done))
    unchanged()
end

local function preview_transfer()
    local function edit(id, value)
        host.interact("hover", id)
        key("Escape")
        host.text_input(value)
    end
    edit(source, "006")
    edit("t_ip_value 0 0", "10.1.2.3")
    edit("t_accno_value 0 0", "+3")
    edit(amount, "17")
    reject_layout("remit", amount)
    assert(host.caption(amount) == "17")
    host.interact("hover", amount)
    reload("remit", "replacement")
    assert(not host.exists(amount) and host.highlighted("review-amount"))
    assert(host.caption("review-source") == "006" and host.caption("review-destination-account") == "+3")
    assert(host.caption("review-destination-bank") == "10.1.2.3")
    host.text_input("5")
    assert(host.caption("review-amount") == "175")
    key("Tab")
    assert(host.highlighted("review-source"))
    reload("remit", "original")
    assert(host.highlighted(source) and host.caption(amount) == "175")
end

local function check_transfer(bank, number, grant, restart)
    local before = host.record()
    click(transfer)
    assert(host.caption("dialogscreen_subtitle") == "Transfer money")
    assert(host.caption(source) == number and host.record() == before)
    if not restart then
        preview_transfer()
        assert(host.principal() == grant and host.record() == before)
    end
    click("cancel 3 -1 " .. bank)
    wait()
    assert(host.exists(transfer) and host.principal() == grant and host.record() == before)
end

local function deadline(seconds)
    return (host.time() // 1000 + seconds) * 1000
end

local function preview_account(number, grant)
    local before, old, due = host.record(), host.caption(balance), deadline(6)
    tick(2500)
    reject_layout("balance", balance)
    reload("balance", "replacement")
    assert(not host.exists(balance) and host.caption("amount") == old)
    tick(due - host.time() - 1)
    assert(host.caption("amount") == old)
    tick(1)
    assert(host.caption("amount") == "-321")
    reload("balance", "original")
    assert(host.caption(balance) == "-321" and host.caption("accountscreen_accountnumber") == number)
    assert(host.principal() == grant and host.record() == before)
end

local function poll_account(name, number, grant)
    host.set_money(-321, 7001)
    if name == "default" then preview_account(number, grant) else tick(6100) end
    assert(host.caption(balance) == "-321" and host.caption(loan) == "7001")
    assert(host.caption("accountscreen_loanrate") == "(70% apr)")
    host.set_money(-321, -2147483648)
    if name == "default" then
        tick(deadline(2) - host.time() - 1)
        assert(host.caption(loan) == "7001")
        tick(1)
    else
        tick(6100)
    end
    assert(host.caption(loan) == "-2147483648" and host.finance_unchanged())
    assert(host.caption("accountscreen_loanrate") == "(20% apr)")
end

local function row(index)
    return host.caption("logscreen_log " .. index)
end

local function current_statement(bank, grant, before)
    local first = "logscreen_log 0"
    local original = host.control(first)
    key("F5")
    assert(host.control(first) ~= original and host.record() == before and host.principal() == grant)
    local purchase = "From unknown : Saved purchase é"
    assert(host.ends_with(row(0), purchase) and not host.exists(scroll))
    host.capture("current-statement")
    host.append_receipt()
    local expected = host.record()
    tick(110)
    assert(host.ends_with(row(0), "500c deposited from IP 77.8.9.12, acc no. 700"))
    assert(row(1) == "" and row(2) == "" and host.ends_with(row(3), purchase))
    assert(host.record() == expected)
    launch(3)
    tick(110)
    local task = host.task("Log_Deleter")
    assert(task ~= 0)
    click(first)
    assert(host.slot() == 3 and not host.modal())
    for i = 1, 500 do
        if host.slot() == -1 then break end
        tick(110)
    end
    assert(host.slot() == -1 and host.receipt_removed() and host.ends_with(row(0), purchase))
    assert(host.principal() == grant and host.destination() == bank)
    host.drop()
    click("logdeleter_close " .. task)
    assert(host.slot() == -2)
    host.clear_logs()
    expected = host.record()
    tick(110)
    assert(row(0) == "")
    return expected
end

local function check_statement(name, bank, company, grant)
    local option, expected = host.control(statement), host.record()
    click(statement)
    if name == "statement-denied" or name == "bad-statement" then
        assert(not host.exists(back) and host.control(statement) == option)
        assert(host.record() == expected and host.principal() == grant)
        if name == "bad-statement" then
            assert(host.modal() and host.diagnostic() ~= "")
            host.dismiss()
        else
            assert(not host.modal())
        end
        return
    end
    wait(2)
    assert(host.caption("logscreen_subtitle") == "Account Statement")
    assert(host.caption("logscreen_maintitle") == company and not host.exists(statement))
    assert(host.record() == expected)
    if name == "current" then
        expected = current_statement(bank, grant, expected)
    else
        local outgoing = "000500c transfered to IP 77.8.9.12, acc no. 700"
        local incoming = "000500c deposited from IP 77.8.9.12, acc no. 700"
        assert(host.ends_with(row(0), outgoing) and not host.contains(row(0), "Hidden"))
        assert(host.ends_with(row(1), incoming) and host.ends_with(row(2), "Invalid TransferTO log"))
        host.statement_pixels("          " .. outgoing)
        host.capture(name .. "-statement")
        click(scroll)
        assert(host.ends_with(row(0), incoming))
    end
    click(back)
    wait()
    assert(host.exists(statement) and host.principal() == grant and host.record() == expected)
    assert(host.connected() and host.destination() == bank)
end

local function leave(grant)
    click(done)
    wait()
    assert(host.principal() == grant and host.exists("menuscreen_maintitle"))
    home()
end

local function visit_account(name, restart, bank, number, company, grant, save)
    local option, before = host.control(account), host.record()
    click(account)
    if name == "deny" or name == "limited" then
        assert(not host.exists(owner) and host.record() == before)
        host.capture(name .. "-menu")
        if name == "deny" then
            click(done)
            wait()
            assert(host.exists("menuscreentext 2 2 " .. bank) and host.principal() == grant)
        end
        home()
        return
    end
    if name == "bad-account" then
        assert(host.modal() and host.diagnostic() ~= "" and host.control(account) == option)
        assert(host.has_account() and host.record() == before)
        host.dismiss()
        leave(grant)
        return
    end
    assert(host.caption(owner) == host.owner() and host.caption("accountscreen_accountnumber") == number)
    assert(host.caption(balance) == "" .. host.balance() and host.caption(loan) == "" .. host.loan())
    assert(host.finance_unchanged())
    host.capture(name .. "-account")
    if not restart then poll_account(name, number, grant) end
    local retired = host.control(close)
    click(close)
    wait()
    assert(host.exists(account) and not host.exists(close) and host.principal() == grant)
    check_statement(name, bank, company, grant)
    leave(grant)
    if restart then
        assert(host.access_appends() == 3, "Only connection, login and disconnect logs may change")
        for i, kind in ipairs({2, 1, 3}) do
            assert(host.matches_access(i - 1, kind, "127.0.0.1", "PLAYER", 0))
        end
        return
    end
    local after = host.record()
    host.activate_retired(retired)
    host.activate_retired(option)
    tick(110)
    assert(not host.connected() and not host.exists(owner) and host.record() == after)
    assert(host.finance_unchanged())
    if save then host.save() end
end

local function customer(name, restart, bank, number, link, company, login, password)
    click("okbutton 0 0 127.0.0.1")
    wait()
    connect(bank, link, company)
    if name == "default" and not restart then
        enter(user, "Not an account")
        enter(code, "wrong")
        click(proceed)
        wait()
        assert(host.principal() == 0 and host.caption("useridscreen_message") == "Invalid Name or Code")
        home()
        connect(bank, link, company)
    end
    local save = name == "default" or name == "custom" or name == "named"
    enter(user, login)
    if save and not restart then discover(password) else enter(code, password) end
    local form = host.control(user)
    click(proceed)
    local grant = host.principal()
    if name == "bad-menu" then
        assert(host.modal() and host.diagnostic() ~= "" and grant == 0)
        assert(host.control(user) == form and not host.exists(account))
        return nil
    end
    assert(grant ~= 0 and host.login() == login)
    if name == "deny" then preview_menu(grant) end
    wait()
    if name == "default" then check_transfer(bank, number, grant, restart) end
    if name == "statement-only" or name == "current" then
        assert(host.exists(account))
        if name == "statement-only" then assert(not host.has_account()) end
        check_statement(name, bank, company, grant)
        home()
    else
        visit_account(name, restart, bank, number, company, grant, save)
    end
    return nil
end

return { legacy = legacy, opened = opened, customer = customer }
