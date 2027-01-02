-- SPDX-License-Identifier: GPL-3.0-or-later
local link, add = "linksscreen_link ", "linksscreen_addlink "
local input, close = "linksscreen_filtertext", "linksscreen_close"

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function tick(ms)
    host.tick(ms or 1)
    local error = host.diagnostic()
    assert(error == "", error)
end

local function row(address)
    for i = 0, 32 do
        if host.caption(link .. i) == address then return i end
    end
end

local function reload(manifest)
    host.manifest(manifest)
    host.key("F5", false)
    local error = host.diagnostic()
    if manifest == "replacement" then
        assert(host.contains(error, "Invalid list geometry") and host.modal(), error)
        host.dismiss()
    elseif manifest == "bad-filter-key" then
        assert(host.contains(error, "Invalid or duplicate list filter key") and host.modal(), error)
        host.dismiss()
    else
        assert(error == "", error)
    end
end

local function preview()
    local original, first, world = host.control(add .. 0), host.caption(link .. 0), host.record()
    reload("replacement")
    assert(host.control(add .. 0) == original and host.record() == world)
    reload("routing")
    host.activate_retired(original)
    click(link .. 0)
    assert(host.exists(close) and host.same_session() and host.record() == world)
    reload("original")
    assert(host.caption(link .. 0) == first and host.record() == world)
end

local function edit(pattern)
    click(input)
    host.key("Escape", false)
    host.text_input(pattern)
end

local function search(previewing)
    assert(row("1.2.3.100") and row("1.2.3.101") and row("1.2.3.102"))
    assert(row("(01234)56789") and not row("(09876)54321"))
    assert(host.bounds(input, "w") == 460)
    for _ = 1, 24 do
        if row("1.2.3.139") then break end
        click("scrolldown linksscreen_scroll")
        tick()
    end
    assert(row("1.2.3.139"))
    if previewing then
        preview()
        edit("eLAY")
        host.key("Return", false)
        tick()
        assert(row("1.2.3.139") and not row("1.2.3.100"))
        edit("unsubmitted")
        local first = host.caption(link .. 0)
        reload("original")
        assert(host.caption(link .. 0) == first and host.caption(input) == "unsubmitted")
        host.text_input("!")
        assert(host.caption(input) == "unsubmitted!")
    end
    edit("fIXtuRE")
    click("linksscreen_filter")
    tick()
end

local function compact_company(target)
    reload("compact")
    assert(host.bounds(link .. 0, "x") == 35 and not host.exists(link .. 2))
    reload("filter-key")
    local row_control, world, first = host.control(link .. 0), host.record(), host.caption(link .. 0)
    assert(first ~= "")
    reload("bad-filter-key")
    assert(host.control(link .. 0) == row_control and host.record() == world)
    edit("public")
    host.key("Return", false)
    tick()
    assert(host.caption(link .. 0) == first)
    host.key("F4", false)
    tick()
    assert(host.caption(link .. 0) == "")
    edit("eXAMPLE {labs} p")
    click("linksscreen_filter")
    assert(host.caption(link .. 0) == target and host.caption(link .. 1) == "")
    host.manifest("original")
end

local function store(i, capture)
    local seed = host.seed()
    local function icon(suffix)
        host.capture("directory-" .. suffix .. "-add")
        return host.rgb(17, 147 + i * 15)
    end
    local before = capture and icon("before")
    click(add .. i)
    tick()
    assert(host.stored() and host.seed() == seed and host.same_session())
    if capture then assert(icon("after") ~= before) end
    local saved = host.links()
    click(add .. i)
    assert(host.links() == saved)
end

local function dial(i)
    local saved = host.links()
    click(link .. i)
    for _ = 1, 18 do
        if not host.exists("dialler.number") then break end
        tick(110)
    end
    tick(1000)
    assert(host.direct() and host.links() == saved)
end

local function store_existing(mode, target)
    edit("fIXtuRE")
    click("linksscreen_filter")
    tick()

    local before, links, seed = host.record(), host.links(), host.seed()
    assert(host.target_display() == 0)
    click(add .. assert(row(target)))
    assert(host.record() == before)

    reload("compact")
    click(add .. assert(row(target)))
    assert(host.diagnostic() == "" and not host.modal())
    assert(host.same_session() and host.links() == links and host.seed() == seed)
    if mode == "directory-store-custom" then
        assert(host.target_display() == 2)
    else
        assert(host.record() == before)
    end
    host.manifest("original")
end

local handoff = {
    ["directory-small"] = "collapse",
    ["directory-custom"] = "keep",
    ["directory-bad"] = "bad-links",
    ["directory-map-invalid"] = "invalid",
    ["host-pages"] = "collapse",
    ["host-pages-custom"] = "keep",
}

local function open_links(menu, choice)
    if not choice then
        click(menu)
        return true
    end
    click("worldmap_smallmap")
    local map, exit, old = host.control("worldmap_largemap"), host.control("worldmap_close"), host.control(menu)
    host.activate(menu)
    host.point_at("worldmap_close")
    local diagnostic = host.diagnostic()
    if choice == "bad-links" or choice == "invalid" then
        if choice == "invalid" then
            assert(host.contains(diagnostic, "Invalid remote Links map handoff"), diagnostic)
        else
            assert(diagnostic ~= "", "Missing rejected Links layout diagnostic")
        end
        assert(host.modal() and host.control(menu) == old and host.control("worldmap_largemap") == map
               and host.control("worldmap_close") == exit and not host.exists(close))
        return false
    end
    assert(diagnostic == "" and not host.modal() and not host.exists(menu) and host.exists(close), diagnostic)
    local row = host.control(link .. 0)
    host.activate_retired(old)
    if choice == "keep" then
        assert(host.control("worldmap_largemap") == map and host.control("worldmap_close") == exit)
        click("worldmap_close")
    else
        host.activate_retired(exit)
    end
    assert(not host.exists("worldmap_largemap") and host.exists("worldmap_smallmap")
           and host.control(link .. 0) == row)
    return true
end

local return_handoff = {
    ["directory-small"] = "stay",
    ["directory-persist"] = "collapse",
    ["directory-custom"] = "keep",
    ["directory-return-invalid"] = "invalid",
    ["host-pages"] = "stay",
    ["host-pages-custom"] = "keep",
}

local function close_links(menu, mode)
    local choice = return_handoff[mode]
    if not choice then
        click(close)
        return
    end

    click("worldmap_smallmap")
    local map, exit = host.control("worldmap_largemap"), host.control("worldmap_close")
    local old, world = host.control(close), host.record()
    local function request_close()
        click(close)
        assert(host.same_session() and host.record() == world)
        return host.diagnostic()
    end
    local function assert_unchanged()
        assert(host.control(close) == old and host.control("worldmap_largemap") == map
               and host.control("worldmap_close") == exit)
    end

    if choice == "collapse" then
        host.reserve(menu)
        local reserved = host.control(menu)
        local diagnostic = request_close()
        assert(diagnostic ~= "" and host.modal(), diagnostic)
        assert_unchanged()
        assert(host.control(menu) == reserved)
        host.dismiss()
        host.release(menu)
    end

    local diagnostic = request_close()
    if choice == "stay" or choice == "invalid" then
        assert_unchanged()
        assert(not host.exists(menu))
        if choice == "invalid" then
            assert(host.contains(diagnostic, "Invalid remote Links return map handoff") and host.modal(), diagnostic)
            host.dismiss()
        else
            assert(diagnostic == "" and not host.modal(), diagnostic)
        end
        click("worldmap_close")
        click(close)
    else
        assert(diagnostic == "" and not host.modal(), diagnostic)
        assert(host.exists(menu) and not host.exists(close), "Links Close did not publish the parent menu")
        local parent = host.control(menu)
        host.activate_retired(old)
        if choice == "keep" then
            assert(host.control("worldmap_largemap") == map and host.control("worldmap_close") == exit)
            click("worldmap_close")
        else
            host.activate_retired(exit)
        end
        assert(host.control(menu) == parent)
    end
    assert(not host.exists("worldmap_largemap") and host.exists("worldmap_smallmap"))
    assert(host.same_session() and host.record() == world)
end

local function run(mode, source, target)
    local company = mode == "host-pages" or mode == "host-pages-custom"
    local menu = (company and "menuscreentext 2 6 " or "menuscreentext 0 2 ") .. source
    local before = host.record()
    local opened = open_links(menu, handoff[mode])
    assert(host.same_session() and host.record() == before)
    if not opened then return nil end
    assert(host.exists("linksscreen_iptitle") and not host.exists("linksscreen_deletelink 0"))
    assert(not host.exists("linksscreen_showlink 0") and host.exists(close))
    if mode == "directory-store-default" or mode == "directory-store-custom" then
        store_existing(mode, target)
        return nil
    end
    local title, subtitle = host.caption("linksscreen_maintitle"), host.caption("linksscreen_subtitle")
    if company then
        assert(title == "Example {Labs}" and subtitle == "Links")
        assert(host.caption("linksscreen_comptitle") == "Location name")
        if mode == "host-pages" then
            assert(row(source) and not row("192.1.1.2") and not row("192.2.1.2"))
            preview()
        else
            assert(row(target) and not row(source) and not row("192.1.1.1") and not row("192.2.1.2"))
        end
    else
        assert(title == "InterNIC" and subtitle == (mode == "directory-custom" and "Selected directory é" or "Search list"))
        assert(host.exists(input) == (mode ~= "directory-small"))
        if host.exists(input) then search(mode == "directory-persist") end
    end
    local i = assert(row(target))
    if mode == "directory-direct" then
        dial(i)
        assert(host.caption("messagescreen_maintitle") == "Fixture Company")
        return nil
    end
    store(i, mode == "directory-persist")
    close_links(menu, mode)
    assert(host.exists(menu) and host.same_session())
    if company then
        tick(1000)
        assert(host.caption("menuscreen_subtitle") == "Internal Services Main Menu")
        click(menu)
        if mode == "host-pages" then compact_company(target) end
        dial(assert(row(target)))
    end
    return nil
end

return { run = run }
