-- SPDX-License-Identifier: GPL-3.0-or-later
local first, input = "linksscreen_link 0", "linksscreen_filtertext"
local remove, status = "linksscreen_deletelink 0", "linksscreen_showlink 0"
local expired, internic = "123.45.67.89", "458.615.48.651"

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function check()
    local error = host.diagnostic()
    assert(error == "", error)
end

local function start()
    click("okbutton 0 0 127.0.0.1")
    host.advance(1100)
    check()
end

local function edit(value)
    click(input)
    host.key("Escape", false)
    if value ~= "" then host.text_input(value) end
    assert(host.caption(input) == value)
end

local function filter(value)
    edit(value)
    host.key("Return", false)
    check()
end

local function reload(name)
    host.manifest(name)
    host.key("F5", false)
    if name == "replacement" then
        assert(host.contains(host.diagnostic(), "Invalid list geometry") and host.modal())
        host.dismiss()
    else
        check()
    end
end

local function bookmarks()
    local world = host.record()
    assert(host.caption(first) == expired)
    click(first)
    click(status)
    assert(not host.exists("dialler.number") and not host.modal() and host.record() == world)
    filter("This link has expired")
    assert(host.caption(first) == "")
    filter("")
    click(remove)
    assert(host.link(expired) == -1 and host.caption(first) ~= expired)

    filter("iNtErNiC")
    assert(host.caption(first) == internic)
    world = host.record()
    click(remove)
    assert(host.record() == world and host.caption(first) == internic)
end

local function preview()
    filter("relay")
    for _ = 1, 7 do click("scrolldown linksscreen_scroll") end
    assert(host.caption(first) == "1.2.3.107")
    local old, world = host.control(remove), host.record()
    reload("replacement")
    assert(host.control(remove) == old and host.record() == world)
    edit("draft")
    reload("routing")
    host.activate_retired(old)
    assert(host.caption(input) == "draft" and host.caption(first) == "1.2.3.107")
    host.text_input("!")
    assert(host.caption(input) == "draft!")
    click(first)
    assert(not host.exists("dialler.number") and host.record() == world)
    reload("original")
    assert(host.caption(input) == "draft!" and host.caption(first) == "1.2.3.107")
end

local function refresh()
    local address = "1.2.3.107"
    for _, mode in ipairs({1, 2, 0}) do
        click(status)
        assert(host.display(address) == mode)
    end
    edit("relay")
    click(remove)
    assert(host.link(address) == -1 and host.caption(first) == "1.2.3.108")
    reload("original")
    assert(host.caption(first) == "1.2.3.108")
    click("scrollup linksscreen_scroll")
    assert(host.caption(first) == "1.2.3.105")
    click(status)
    for _ = 1, 14 do click("linksscreen_deletelink 1") end
    assert(host.exists(input) and host.caption(first) == "1.2.3.105")
    reload("original")
    assert(host.caption(input) == "relay" and host.caption(first) == "1.2.3.105")
end

local function run()
    start()
    local seed = host.seed()
    bookmarks()
    preview()
    refresh()
    assert(host.seed() == seed)
    host.save()
    return nil
end

local function resume()
    start()
    assert(not host.exists(input) and host.link(expired) == -1 and host.link("1.2.3.107") == -1)
    assert(host.display("1.2.3.105") == 1)
    local index = host.link(internic)
    assert(index >= 0 and host.caption("linksscreen_link " .. index) == internic)
    click("linksscreen_link " .. index)
    for _ = 1, 18 do
        if not host.exists("dialler.number") then break end
        host.advance(110)
    end
    check()
    assert(host.connected() and not host.authorized() and host.caption("messagescreen_maintitle") == "InterNIC")
    return nil
end

return { run = run, resume = resume }
