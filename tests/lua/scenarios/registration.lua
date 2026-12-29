-- SPDX-License-Identifier: GPL-3.0-or-later
local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function key(name)
    host.key(name, false)
end

local function edit(id, value)
    click(id)
    key("Escape")
    if value ~= "" then host.text_input(value) end
end

local function wait()
    for i = 1, 12 do
        host.tick(110)
        local diagnostic = host.diagnostic()
        assert(diagnostic == "", diagnostic)
    end
end

local function reload(manifest)
    host.select_manifest("enroll", manifest)
    key("F5")
end

local function sign_in(name, password)
    edit("useridscreen_name", name)
    edit("useridscreen_code", password)
    click("useridscreen_proceed")
    wait()
end

local function check_code(name, password)
    assert(host.last_code("NAME:'" .. name .. "', CODE:'" .. password .. "'"))
end

local function registration(site, address)
    local stock = site == "stock"
    local prefix = site .. "_registration_"
    local create = (stock and "menuscreentext 1 2 " or "menuscreentext 1 4 ") .. address

    local function connect()
        host.connect()
        if stock then click("messagescreen_click 1 " .. address) end
        wait()
    end

    local function unchanged()
        local accounts, codes, seed = host.accounts(), host.codes(), host.seed()
        return function()
            assert(host.principal() == 0 and host.accounts() == accounts and host.codes() == codes)
            if not stock then assert(host.seed() == seed) end
        end
    end

    local function cancel()
        local check = unchanged()
        click(create)
        assert(host.caption(prefix .. "name") == (stock and "New market user" or ""))
        assert(host.caption(prefix .. "password") == "" and host.caption(prefix .. "confirm") == "")
        click(prefix .. "cancel")
        wait()
        assert(host.exists(create))
        if stock then assert(host.caption(create) == "Create an account") end
        check()
    end

    local function check_landing()
        reload("cross-site-registration-menu")
        wait()
        local before, button = host.record(), host.control(create)
        local check = unchanged()
        click(create)
        local error = host.diagnostic()
        assert(host.contains(error, "Invalid public menu destination"), error)
        assert(host.modal() and host.control(create) == button and not host.exists(prefix .. "name"))
        assert(host.record() == before)
        check()
        host.dismiss()

        reload("cross-site-public-navigation")
        wait()
        button = host.control(create)
        click(create)
        error = host.diagnostic()
        assert(host.contains(error, "Unavailable public menu navigation destination"), error)
        assert(host.modal() and host.control(create) == button and not host.exists(prefix .. "name"))
        assert(host.record() == before)
        check()
        host.dismiss()

        reload("redirect-public-navigation")
        wait()
        click(create)
        wait()
        local back = stock and "messagescreen_click 1 " .. address or "companyscreen_back"
        assert(host.exists(back) and not host.exists(create) and not host.exists(prefix .. "name"))
        assert(host.record() == before)
        check()
        click(back)
        wait()
        assert(host.exists(create))

        reload("legacy-registration-menu")
        wait()
        cancel()
        reload("original")
        wait()
        click(create)
        reload("stay-at-registration")
        local form_control = host.control(prefix .. "cancel")
        click(prefix .. "cancel")
        assert(host.control(prefix .. "cancel") == form_control and not host.modal())
        assert(host.record() == before)
        check()

        reload("cross-site-registration-exit")
        form_control = host.control(prefix .. "cancel")
        click(prefix .. "cancel")
        local diagnostic = host.diagnostic()
        assert(host.modal() and host.contains(diagnostic, "Unavailable registration destination"), diagnostic)
        assert(host.control(prefix .. "cancel") == form_control and host.record() == before)
        host.dismiss()
        reload("original")
        click(prefix .. "cancel")
        wait()
        assert(host.exists(create))
        check()
    end

    local function reject(name, password, confirmation)
        local check = unchanged()
        click(create)
        edit(prefix .. "name", name)
        edit(prefix .. "password", password)
        edit(prefix .. "confirm", confirmation)
        click(prefix .. "submit")
        assert(host.modal())
        check()
        host.dismiss()
    end

    local function disconnect()
        local check = unchanged()
        assert(host.prepare("Stale", "discarded", "discarded"))
        host.home()
        assert(not host.commit())
        check()
    end

    local function submit()
        local count = host.count()
        local button = host.control(prefix .. "submit")
        click(prefix .. "submit")
        assert(not host.exists(prefix .. "password") and host.count() == count + 1)
        local saved, grant = host.record(), host.principal()
        host.activate_retired(button)
        assert(grant ~= 0 and host.principal() == grant and host.record() == saved)
    end

    return {
        connect = connect, create = create, cancel = cancel, reject = reject, check_landing = check_landing,
        disconnect = disconnect, submit = submit,
    }
end

local function preview_bank()
    local before = host.record()
    local original = host.control("bank_registration_confirm")
    reload("unmasked")
    assert(host.contains(host.diagnostic(), "Incorrect masking") and host.modal())
    assert(host.control("bank_registration_confirm") == original and not host.exists("visible"))
    assert(host.record() == before)
    click("msgbox_close")
    click("bank_registration_confirm")
    reload("routing")
    assert(not host.exists("bank_registration_confirm") and host.highlighted("join-confirm"))
    assert(host.caption("join-name") == "Reserve Fund" and host.record() == before)
    key("F9")
    assert(host.diagnostic() == "" and not host.modal())
    key("Tab")
    assert(host.highlighted("join-name"))
    key("Return")
    assert(host.contains(host.diagnostic(), "Incomplete bank confirmation") and host.modal())
    assert(host.exists("join") and host.principal() == 0 and host.record() == before)
    click("msgbox_close")
    reload("original")
    assert(host.exists("bank_registration_submit") and not host.exists("join") and host.record() == before)
end

local function bank(address, custom, restore)
    local form = registration("bank", address)
    local holder = custom and "Alternate holding" or "Reserve Fund"
    local password = "reserve-bank-fixture-password"
    form.connect()
    if restore then
        assert(host.principal() == 0)
        click("menuscreentext 2 2 " .. address)
        assert(host.caption("useridscreen_subtitle") == "Log in" and host.caption("useridscreen_name") == "")
        sign_in(tostring(host.number()), password)
    else
        local seed = host.seed()
        if not custom then form.check_landing() else form.cancel() end
        form.disconnect()
        form.connect()
        form.reject("Reserve Fund", password, "different")
        edit("bank_registration_confirm", password)
        if not custom then preview_bank() end

        local number = 7
        if not custom then
            local increment = (host.draw(seed) * 999999) // 0x80000000
            number = (0x7fffffff + increment + 0x80000000) % 0x100000000 - 0x80000000
            seed = host.next_seed()
        end
        form.submit()
        assert(host.number() == number and host.cursor() == number and host.seed() == seed)
        assert(host.current_unchanged() and host.round_trip(holder))
        check_code(tostring(number), password)
        if not custom then
            local saved, grant = host.record(), host.principal()
            reload("original")
            assert(host.record() == saved and host.principal() == grant)
            key("Keypad Enter")
        else
            click("bank_registration_continue")
        end
        wait()
    end

    local grant = host.principal()
    assert(grant ~= 0 and host.security() == 3 and host.owner() == holder)
    assert(host.balance() == (custom and 75 or 0) and host.loan() == (custom and 4 or 0))
    click("bank_option0")
    wait()
    assert(host.caption("accountscreen_accountname") == holder)
    click("accountscreen_close")
    wait()
    assert(host.exists("bank_option0") and host.principal() == grant and host.owner() == holder)
    host.home()
    if restore then return nil end
    if not custom then
        form.connect()
        local seed = host.seed()
        assert(not host.prepare(holder, password, password))
        assert(host.seed() == seed and host.principal() == 0)
        host.home()
    end
    host.save()
    return nil
end

local function preview_market()
    local saved, grant = host.record(), host.principal()
    reload("replacement")
    assert(host.exists("finish") and not host.exists("join-password"))
    assert(host.record() == saved and host.principal() == grant)
    reload("original")
    assert(host.exists("stock_registration_continue") and host.record() == saved)
    reload("routing")
    local control = host.control("finish")
    click("finish")
    key("Return")
    host.key("F9", true)
    assert(host.control("finish") == control and host.record() == saved and host.principal() == grant)
    key("F9")
    host.select_manifest("enroll", "original")
end

local function market(address, custom, restore)
    local form = registration("stock", address)
    local name = custom and "Lua market user" or "guest"
    local password = custom and "selected-market-key" or ""
    local security = custom and 6 or 3
    local function reopen(login, code)
        assert(host.principal() == 0 and host.credential(login, code, security, false))
        form.connect()
        click("menuscreentext 0 4 " .. address)
        sign_in(login, code)
        assert(host.principal() ~= 0 and host.login() == login and host.security() == security)
        host.home()
    end

    if restore then
        reopen(name, password)
        if not custom then reopen("", "") end
        return nil
    end

    form.connect()
    if not custom then form.check_landing() else form.cancel() end
    local prefix = string.rep("p", 32)
    form.reject("guest", prefix .. "a", prefix .. "b")
    form.disconnect()
    form.connect()
    host.forget_link()
    click(form.create)
    edit("stock_registration_name", "guest")
    form.submit()
    assert(host.login() == name and host.security() == security and host.first_link() == address)
    assert(host.credential(name, password, security, true))
    check_code(name, password)
    if custom then click("stock_registration_continue") else preview_market() end
    wait()
    assert(host.caption("menuscreentext 0 7 " .. address) == "Browse quotes")
    host.home()

    if not custom then
        form.connect()
        click(form.create)
        assert(host.exists("join-password"))
        reload("original")
        edit("stock_registration_name", "")
        form.submit()
        assert(host.login() == "" and host.security() == 3 and host.credential("", "", 3, true))
        local saved, grant = host.record(), host.principal()
        reload("continue-to-public-menu")
        key("Return")
        wait()
        assert(host.exists(form.create) and not host.exists("stock_registration_continue"))
        assert(host.record() == saved and host.principal() == grant)
        host.home()
        host.select_manifest("enroll", "original")
    end
    host.save()
    return nil
end

return { bank = bank, market = market }
