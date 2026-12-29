-- SPDX-License-Identifier: GPL-3.0-or-later
local bank, company = "10.20.30.41", "10.20.30.40"
local admin_phone, director_phone = "(09876)54321", "(01234)56789"
local admin, director = "companyscreen_adminadd", "companyscreen_mdadd"
local back, title = "companyscreen_back", "companyscreen_maintitle"
local menu, welcome = "menuscreen_maintitle", "messagescreen_click 1 " .. company

local function cases()
    for _, name in ipairs({"persist", "public-persist", "public-custom", "saved-links", "discovery-custom"}) do
        host.scenario(name, true)
    end
    for _, name in ipairs({"shared", "legacy", "custom", "bad", "public-preview",
                           "public-bad-welcome", "public-bad-contact", "directory-preview", "contact-routing"}) do
        host.scenario(name, false)
    end
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function key(name)
    host.key(name, false)
end

local function reload(manifest)
    host.manifest(manifest)
    key("F5")
end

local function advance(elapsed)
    host.advance(elapsed)
    local error = host.diagnostic()
    assert(error == "", error)
end

local function dial(address, expect_failure)
    local index = host.link(address)
    assert(index >= 0, address)
    click("linksscreen_link " .. index)
    for i = 1, 18 do
        if not host.exists("dialler.number") then break end
        if expect_failure then host.tick(110) else advance(110) end
    end
end

local function start()
    click("okbutton 0 0 127.0.0.1")
    advance(1100)
end

local function disconnect()
    click("worldmap_connect")
    click("disconnectedscreen_click 0 127.0.0.1")
    advance(1100)
end

local function call()
    dial(admin_phone)
    assert(host.caption("voicescreen_maintitle") == "Admin O'Neil" and not host.authorized())
end

local function capture(name)
    assert(host.pixels(80, 60, 350, 25, "MenuText") > 0)
    assert(host.pixels(80, 80, 350, 20, "DefaultText") > 0)
    for _, x in ipairs({50, 300}) do
        assert(host.pixels(x, 170, 150, 15, "DefaultText") > 0)
    end
    host.capture(name)
end

local function discovered(phone)
    assert(host.link(phone) == 0 and host.display(phone) == 1)
end

local function add_admin(phone)
    local seed = host.seed()
    click(admin)
    discovered(phone)
    assert(not host.exists(admin) and not host.authorized() and host.seed() == seed)
end

local function about()
    advance(1100)
    click("menuscreentext 0 1 " .. bank)
end

local function failed_reload(manifest, id, original, saved)
    reload(manifest)
    assert(host.diagnostic() ~= "" and host.modal() and not host.exists("partial"))
    assert(host.control(id) == original and host.record() == saved)
    click("msgbox_close")
end

local function shared_number()
    local original, saved = host.control(director), host.record()
    failed_reload("invalid", director, original, saved)
    failed_reload("bad-source", director, original, saved)
    reload("replacement")
    local remaining = host.control("save_director")
    assert(host.caption("save_director") == "M. Director")
    assert(not host.exists("save_admin") and host.record() == saved)
    host.activate_retired(original)
    advance(1)
    assert(host.control("save_director") == remaining)
    click("retry_admin")
    assert(host.contains(host.diagnostic(), "Unavailable contact"))
    assert(host.control("save_director") == remaining and host.record() == saved)

    reload("routing")
    local routed = host.control("save_director")
    assert(routed ~= remaining and not host.exists("save_admin"))
    click("save_director")
    host.key("Space", true)
    assert(host.control("save_director") == routed)
    key("Space")
    assert(not host.exists("save_director") and not host.exists("save_admin"))
    assert(host.record() == saved)
    key("Escape")
    click("return_to_bank")
    about()
    assert(host.exists("return_to_bank") and not host.exists("save_director") and not host.exists("save_admin"))
    reload("original")
    assert(host.exists(back) and not host.exists(director) and not host.exists(admin))
end

local function replacement_contact()
    reload("contact-routing")
    local saved, source = host.record(), host.control(admin)
    host.image("broken.tif", "add_h.tif")
    click(admin)
    assert(host.modal() and host.diagnostic() ~= "")
    assert(host.control(admin) == source and host.record() == saved)
    assert(host.link(director_phone) < 0 and host.link(admin_phone) < 0)
    host.image("valid.tif", "add_h.tif")
    click("msgbox_close")

    local seed = host.seed()
    click(admin)
    discovered(director_phone)
    assert(host.link(admin_phone) < 0 and host.exists(admin) and not host.exists(director))
    assert(host.seed() == seed and not host.authorized())
    saved, source = host.record(), host.control(admin)
    click(admin)
    local error = host.diagnostic()
    assert(host.contains(error, "Unavailable contact"), error)
    assert(not host.modal() and host.control(admin) == source and host.record() == saved)
    reload("original")
end

local function bank_contacts(name)
    dial(bank)
    about()
    if name == "bad" then
        assert(host.modal() and host.exists(menu) and not host.exists(title))
        return
    end
    assert(not host.authorized() and host.caption("companyscreen_admin") == "Admin O'Neil")
    assert(host.caption("companyscreen_subtitle") == (name == "custom" and "Directory é" or "Company data"))
    if name == "legacy" then
        assert(host.caption("companyscreen_md") == "Unlisted" and not host.exists(director))
        assert(host.caption("companyscreen_adminemail") == "Unlisted")
        assert(host.caption("companyscreen_admintel") == "Unlisted")
    else
        assert(host.caption("companyscreen_mdemail") == "M__Director@Fixture_Company.net")
        assert(host.caption("companyscreen_adminemail") == "Admin_O_Neil@Fixture_Company.net")
    end
    assert(host.bounds(admin, "x") == 285 and host.bounds(admin, "y") == 211)
    assert(host.bounds(admin, "w") == 13 and host.bounds(admin, "h") == 13)
    capture(name)
    local old = host.control(admin)
    if name == "persist" then
        local saved = host.record()
        host.image("broken.tif", "add_h.tif")
        click(admin)
        assert(host.modal() and host.diagnostic() ~= "")
        assert(host.control(admin) == old and host.record() == saved)
        host.image("valid.tif", "add_h.tif")
        click("msgbox_close")
    end
    if name == "contact-routing" then replacement_contact() end
    add_admin(name == "shared" and director_phone or admin_phone)
    if name == "shared" then shared_number() end
    if name == "custom" then click(back) else key("Escape") end
    assert(host.exists(menu))
    if name == "persist" then host.save() end
    host.disconnect()
    local saved = host.record()
    host.activate_retired(old)
    advance(1)
    assert(host.record() == saved)
end

local function public_contacts(saved)
    assert(host.caption("companyscreen_admin") == "Admin O'Neil" and not host.exists(back))
    assert(not host.authorized() and host.record() == saved)
end

local function preview_welcome()
    advance(800)
    local message = "messagescreen_message"
    local original, prefix = host.control(message), host.caption(message)
    assert(prefix ~= "" and prefix ~= "Fixture Public")
    host.speed(0)
    key("Return")
    assert(host.control(message) == original)
    host.speed(1)
    local saved = host.record()
    failed_reload("invalid", message, original, saved)
    assert(host.caption(message) == prefix)
    reload("replacement")
    assert(host.caption("intro") == prefix)
    reload("routing")
    local replacement = host.control("intro")
    assert(not host.exists(message) and host.caption("intro") == prefix)
    assert(host.bounds("visit", "x") == 80 and host.record() == saved)
    key("Keypad Enter")
    assert(host.control("intro") == replacement)
    click("invalid")
    assert(host.contains(host.diagnostic(), "Invalid public welcome destination"))
    assert(host.modal() and host.control("intro") == replacement and host.record() == saved)
    assert(host.connected() and not host.exists(title))
    click("msgbox_close")

    reload("invalid-welcome-navigation")
    local source = host.control("intro")
    assert(source ~= replacement and host.record() == saved)
    click("visit")
    key("Space")
    local diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, "Unavailable public menu navigation destination"), diagnostic)
    assert(host.modal() and host.control("intro") == source and host.record() == saved)
    assert(host.connected() and not host.exists(title))
    click("msgbox_close")
    reload("routing")
    replacement = host.control("intro")
    advance(1250)
    assert(host.caption("intro") == "Fixture Public")
    saved = host.record()
    click("visit")
    host.key("Space", true)
    assert(host.control("intro") == replacement)
    key("Space")
    public_contacts(saved)
    assert(not host.exists("intro"))
end

local function preview_menu()
    local address = "458.615.48.651"
    local row = "menuscreentext 0 2 " .. address
    dial(address)
    local ok = "messagescreen_click 1 " .. address
    failed_reload("routing", ok, host.control(ok), host.record())
    key("Return")
    advance(300)
    local x, saved = host.bounds(row, "x"), host.record()
    assert(x > -300 and x < 140)
    failed_reload("invalid", row, host.control(row), saved)
    reload("replacement")
    x = host.bounds("search", "x")
    assert(x >= 80 and x < 85 and not host.exists(row))
    local search = host.control("search")
    click("invalid")
    assert(host.contains(host.diagnostic(), "Invalid public menu destination"))
    assert(host.modal() and host.control("search") == search and host.record() == saved)
    click("msgbox_close")
    reload("routing")
    local routed = host.control("search")
    assert(routed ~= search and host.record() == saved)
    key("Space")
    click("linksscreen_close")
    assert(host.control("search") ~= routed and not host.exists(row))
    click("search")
    assert(host.exists("linksscreen_close"))
end

local function public_company(name)
    if name == "public-bad-welcome" then
        local before = host.record()
        dial(company, true)
        assert(host.modal() and host.diagnostic() ~= "" and not host.connected())
        assert(host.record() == before and host.exists("linksscreen_link 0"))
        assert(not host.exists("messagescreen_maintitle"))
        return
    end
    dial(company)
    if name == "public-preview" then return preview_welcome() end
    advance(2100)
    local custom = name == "public-custom"
    local prefix = custom and "Selected " or ""
    assert(host.caption("messagescreen_maintitle") == prefix .. "Fixture Company")
    assert(host.caption("messagescreen_subtitle") == "Public Access Server")
    assert(host.caption("messagescreen_message") == prefix .. "Fixture Public")
    assert(host.bounds(welcome, "w") == 40 and not host.authorized())
    local saved, source = host.record(), host.control(welcome)
    if custom then key("Keypad Enter") else click(welcome) end
    if name == "public-bad-contact" then
        assert(host.modal() and host.control(welcome) == source and host.record() == saved)
        assert(not host.exists(title))
        return
    end
    public_contacts(saved)
    capture(name)
    local contact = host.control(title)
    key("Escape")
    assert(host.control(title) == contact and host.record() == saved)
    add_admin(admin_phone)
    disconnect()
    host.save()
    call()
end

local function custom_discovery()
    dial(bank)
    about()
    local before, control = host.record(), host.control(director)
    click(director)
    assert(host.modal() and host.contains(host.diagnostic(), "Invalid link discovery display"))
    assert(host.control(director) == control and host.record() == before)
    assert(host.link(director_phone) < 0 and host.display(director_phone) == 2)
    click("msgbox_close")

    local seed = host.seed()
    click(admin)
    assert(not host.modal() and not host.exists(admin) and host.exists(director))
    assert(host.link(admin_phone) == 0 and host.display(admin_phone) == 2)
    assert(host.seed() == seed)
    disconnect()
    host.save()
end

local function run(name)
    start()
    assert(host.service(company) == "company" and host.service(bank) == "bank")
    if name == "directory-preview" then
        preview_menu()
    elseif name == "discovery-custom" then
        custom_discovery()
    elseif host.contains(name, "public-") then
        public_company(name)
    else
        bank_contacts(name)
    end
    return nil
end

local function resume(name)
    local seed = host.seed()
    assert(not host.connected())
    if name == "discovery-custom" then
        assert(host.link(admin_phone) == 0 and host.display(admin_phone) == 2)
        assert(host.link(director_phone) < 0 and host.display(director_phone) == 2)
        return nil
    end
    discovered(admin_phone)
    start()
    if name ~= "persist" then
        dial(company)
        local saved = host.record()
        key("Return")
        public_contacts(saved)
        assert(not host.exists(admin))
        disconnect()
    end
    call()
    if name == "persist" then assert(host.seed() == seed) end
    return nil
end

return { cases = cases, run = run, resume = resume }
