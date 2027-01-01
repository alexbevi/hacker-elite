-- SPDX-License-Identifier: GPL-3.0-or-later
local title, account, statement = "bank_maintitle", "bank_option0", "bank_option1"
local transfer, done = "bank_option2", "bank_option4"
local owner, close = "accountscreen_accountname", "accountscreen_close"
local balance, loan = "accountscreen_balance", "accountscreen_loan"
local source, amount = "s_accno_value -1 -1", "amount_value 0 0"
local back, scroll = "logscreen_close", "scrolldown logscreen_scroll"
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

local function deadline(seconds)
    return (host.time() // 1000 + seconds) * 1000
end

local function open_current_menu()
    click("okbutton 0 0 127.0.0.1")
    tick(1000)
    click("hud_finance")
    click("finance_account 0")
    for i = 1, 64 do
        if not host.exists("dialler.number") then break end
        tick(110)
    end
    tick(1000)
    assert(host.exists(title) and host.connected())
end

local function rejected_overview(conflict)
    open_current_menu()
    local menu = host.control(title)
    local subtitle = "accountscreen_subtitle"
    if conflict then host.reserve(subtitle) end
    local foreign = conflict and host.control(subtitle)
    click(account)
    assert(host.control(title) == menu and host.connected() and not host.exists(close))
    assert(host.modal() and host.diagnostic() ~= "")
    if conflict then assert(host.control(subtitle) == foreign) end
    return nil
end

local function replacement_poll()
    open_current_menu()
    click(account)
    local control, original, grant = host.control(balance), host.caption(balance), host.principal()
    local previous_loan = host.player_loan()
    host.interest_due()
    tick(1)
    local charged_loan = host.player_loan()
    assert(charged_loan > previous_loan and host.caption(loan) == tostring(previous_loan))
    host.pause(true)
    host.set_balance(777)
    local record, due = host.record(), deadline(2)
    tick(due - host.time() - 1)
    assert(host.caption(balance) == original)
    tick(1)
    assert(host.caption(balance) == "777" and host.control(balance) == control)
    assert(host.caption(loan) == tostring(charged_loan))
    assert(host.principal() == grant and host.record() == record)

    host.set_balance(888)
    record = host.record()
    host.tick(4000)
    local diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "View poll policy must return a boolean"), diagnostic)
    assert(host.caption(balance) == "777" and host.control(balance) == control)
    assert(host.principal() == grant and host.record() == record)
    return nil
end

local function navigation_notice(custom)
    local menu, before, grant = host.control(title), host.record(), host.principal()
    click(statement)
    assert(host.modal() and host.control(title) == menu and host.connected())
    assert(host.record() == before and host.principal() == grant)
    local diagnostic = host.diagnostic()
    if custom then
        assert(host.caption("msgbox_title") == "Account menu stays open" and diagnostic == "")
    else
        assert(host.caption("msgbox_title") == "Action failed")
        assert(host.contains(diagnostic, "desktop-navigation-notice: Navigation notice could not be shown"))
    end
    host.dismiss()
    click(account)
    assert(host.exists(close) and not host.modal() and host.record() == before)
    click(close)
    assert(host.exists(title) and host.connected() and host.principal() == grant)
    return nil
end

local function check_heading()
    local background = host.rgb(20, 60)
    assert(host.different_pixels(80, 60, 350, 25, background) > 0)
end

local function finance_polls(initial)
    local function check_rate(expected)
        assert(host.caption("accountscreen_loanrate") == host.amount("apr", "rate", expected))
    end
    local original = host.amount("balance", "balance", initial)
    assert(host.caption(balance) == original)
    check_rate(20)

    local due = deadline(6)
    local changed = -2147483647
    host.set_money(changed, 3001)
    tick(due - host.time() - 1)
    assert(host.caption(balance) == original)
    host.pause(true)
    tick(1)
    key("Escape")
    assert(host.caption(balance) == original and host.exists(close))
    host.pause(false)
    tick(0)
    assert(host.caption(balance) == host.amount("balance", "balance", changed))
    check_rate(40)

    for _, sample in ipairs({{0, 20}, {7001, 70}, {2147483647, 100}}) do
        host.set_money(changed, sample[1])
        tick(6000)
        assert(host.caption(loan) == host.amount("loan", "loan", sample[1]))
        check_rate(sample[2])
    end
end

local function legacy(unavailable, expected_owner, initial, escape)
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
    assert(host.show_dialog())
    host.activate(account)
    tick(0)
    assert(host.control(title) == menu and not host.exists(close))
    host.dismiss()
    host.activate("bank_icon0")
    host.activate(statement)
    tick(0)
    assert(not host.exists(title) and host.exists(close), host.diagnostic())
    assert(host.connected() and host.control("finance_title") == local_pane)
    assert(host.caption(owner) == expected_owner and host.bounds(owner, "w") == 200)
    assert(host.bounds("accountscreen_accountnumber", "x") == 190)
    finance_polls(initial)
    local overview = host.control(close)
    assert(host.show_dialog())
    key("Escape")
    assert(host.control(close) == overview)
    host.dismiss()
    host.key("Escape", true)
    assert(host.control(close) == overview)
    check_heading()
    if escape then key("Escape") else click(close) end
    assert(not host.exists(close) and host.exists(title) and host.connected())
    assert(host.control("finance_title") == local_pane)
    tick(1000)
    check_heading()
    local returned = host.control(title)
    click("finance_title")
    assert(not host.exists("finance_title") and host.control(title) == returned)
    host.release(account)
    host.reserve(account)
    local foreign = host.control(account)
    host.tick(0)
    assert(host.contains(host.diagnostic(), "Bank registrations changed") and host.modal())
    host.dismiss()
    host.activate("bank_icon0")
    tick(0)
    assert(not host.exists(close) and host.control(account) == foreign)
    click("worldmap_smallmap")
    click("worldmap_connect")
    assert(not host.connected() and not host.exists(title) and host.control(account) == foreign)
    host.release(account)
    return nil
end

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
    for _, invalid in ipairs({"invalid", "wrong-page"}) do
        click(invalid)
        assert(host.contains(host.diagnostic(), "Invalid bank menu destination"))
        assert(host.modal() and not host.exists(close) and not host.exists(back))
        unchanged()
        click("msgbox_close")
    end
    click("history")
    click(back)
    assert(host.control("history") ~= history)
    unchanged()

    reload("teller", "routing")
    history = host.control("history")
    click("history")
    host.key("Space", true)
    assert(host.control("history") == history and not host.exists(back))
    host.select_manifest("teller", "routing-skip-keys")
    key("Shift+Alt+F5")
    local diagnostic = host.diagnostic()
    assert(diagnostic == "", diagnostic)
    key("Space")
    assert(host.control("history") == history and not host.exists(back), "The skipped key reached the bank menu")
    unchanged()
    host.select_manifest("teller", "aliases")
    key("Shift+Alt+F5")
    diagnostic = host.diagnostic()
    assert(diagnostic == "", diagnostic)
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
        reload("remit", "routing")
        assert(host.highlighted("review-source") and host.caption("review-amount") == "175")
        local editor = host.control("review-source")
        click("leave-review")
        host.key("F9", true)
        assert(host.control("review-source") == editor)
        key("F9")
        host.select_manifest("remit", "original")
    else
        click("cancel 3 -1 " .. bank)
    end
    wait()
    assert(host.exists(transfer) and host.principal() == grant and host.record() == before)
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
    reload("logbook", "routing")
    local replaced = host.control(first)
    assert(replaced ~= original and host.record() == before and host.principal() == grant)
    click(back)
    key("Escape")
    host.key("F9", true)
    assert(host.control(first) == replaced and not host.modal())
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
    reload("logbook", "routing")
    assert(host.control(first) ~= replaced and host.slot() == 3 and host.principal() == grant)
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
    if name == "target-policy" then
        launch(3)
        tick(110)
        local task = host.task("Log_Deleter")
        assert(task ~= 0 and host.selected() == task and host.slot() == -1)
        expected = host.record()
        local tracing = host.tracing()
        click("logscreen_log 0")
        assert(host.selected() == task and host.slot() == -1)
        assert(host.tracing() == tracing and host.record() == expected and not host.modal())
    elseif name == "current" then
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
    if name == "current" then
        key("F9")
        host.select_manifest("logbook", "original")
    elseif name == "statement-only" then
        local before, first = host.control("logscreen_log 0"), row(0)
        key("F5")
        assert(host.control("logscreen_log 0") ~= before and row(0) == first)
        assert(host.principal() == grant and host.record() == expected)
        key("Escape")
    else
        click(back)
    end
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

local function loan_shortcuts(grant, repay, borrow)
    local before = host.record()
    local function check_offers()
        assert(host.exists("loan-repayment-open") == repay)
        assert(host.exists("loan-borrowing-open") == borrow)
        assert(host.principal() == grant and host.record() == before)
    end

    local function check_loan(shortcut, mode, offered)
        local overview = host.control("back")
        key(shortcut)
        if not offered then
            assert(host.control("back") == overview and not host.modal())
            return
        end
        assert(host.exists("loan-" .. mode .. "-amount"), host.diagnostic())
        click("loan-" .. mode .. "-cancel")
        wait()
        click(account)
        check_offers()
    end

    click(account)
    check_offers()
    if repay then
        click("loan-repayment-open")
        host.pause(true)
        click("loan-repayment-cancel")
        assert(host.exists("loan-repayment-amount"))
        host.pause(false)
        click("loan-repayment-cancel")
        wait()
        click(account)
        check_offers()
    end
    assert(host.exists(close))
    reload("balance", "routing")
    local routed = host.control("back")
    assert(not host.exists(close) and host.caption("amount") == "" .. host.balance())
    check_offers()
    click("back")
    key("Escape")
    host.key("R", true)
    assert(host.control("back") == routed)
    check_loan("R", "repayment", repay)
    check_loan("B", "borrowing", borrow)
    host.select_manifest("balance", "original")
    key("Space")
    wait()
    assert(host.exists(account) and host.principal() == grant and host.record() == before)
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

local function replacement_navigation(customer)
    local menu, before, grant = host.control(title), host.record(), host.principal()
    click(account)
    assert(host.connected() and host.principal() == grant and not host.exists(close))
    if customer then
        wait(2)
        assert(not host.modal() and host.exists(back) and not host.exists(title), host.diagnostic())
        assert(host.caption("logscreen_subtitle") == "Account Statement")
        click(back)
        assert(host.exists(title) and host.connected() and host.principal() == grant)
    else
        assert(host.modal() and host.control(title) == menu and not host.exists(back))
        local diagnostic = host.diagnostic()
        assert(host.contains(diagnostic, "Unavailable bank navigation destination"), diagnostic)
    end
    assert(host.record() == before)
    return nil
end

local function registered_aliases(bank, number, grant)
    local before = host.record()
    local function same_grant()
        assert(host.connected() and host.destination() == bank)
        assert(host.principal() == grant and host.record() == before)
    end
    reload("teller", "aliases")
    wait()
    same_grant()

    local menu = host.control(title)
    click("bank_option3")
    assert(host.contains(host.diagnostic(), "Invalid bank menu destination") and host.modal())
    assert(host.control(title) == menu)
    same_grant()
    click("msgbox_close")

    click(account)
    local original = host.control(owner)
    reload("teller", "wrong-adapter")
    assert(host.contains(host.diagnostic(), "Bank route adapter changed during reload") and host.modal())
    assert(host.control(owner) == original)
    same_grant()
    click("msgbox_close")
    reload("teller", "aliases")
    assert(host.control(owner) ~= original)
    key("F9")
    wait()
    assert(host.exists(title))
    same_grant()

    click(statement)
    assert(host.caption("logscreen_subtitle") == "Account Statement")
    key("F9")
    wait()
    assert(host.exists(title))
    same_grant()

    click(transfer)
    assert(host.caption(source) == number)
    key("F9")
    wait()
    assert(host.exists(title))
    same_grant()

    click(done)
    wait()
    assert(host.exists("menuscreen_maintitle") and not host.exists(title))
    same_grant()
    return nil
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
    if name == "redirect-account" then return replacement_navigation(true) end
    if name == "aliases" then return registered_aliases(bank, number, grant) end
    if name == "default" then check_transfer(bank, number, grant, restart) end
    if name == "current" or name == "repay-only" or name == "borrow-only" then
        if name == "current" then check_statement(name, bank, company, grant) end
        loan_shortcuts(grant, name ~= "borrow-only", name ~= "repay-only")
        home()
    elseif name == "target-policy" then
        check_statement(name, bank, company, grant)
        home()
    elseif name == "statement-only" then
        assert(host.exists(account) and not host.has_account())
        check_statement(name, bank, company, grant)
        home()
    else
        visit_account(name, restart, bank, number, company, grant, save)
    end
    return nil
end

return {
    legacy = legacy, rejected_overview = rejected_overview, navigation_notice = navigation_notice,
    replacement_poll = replacement_poll,
    customer = customer, replacement_navigation = replacement_navigation,
}
