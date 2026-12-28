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
    edit("public")
    click("linksscreen_filter")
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

local function run(mode, source, target)
    local company = mode == "host-pages" or mode == "host-pages-custom"
    local menu = (company and "menuscreentext 2 6 " or "menuscreentext 0 2 ") .. source
    local before, old = host.record(), host.control(menu)
    click(menu)
    assert(host.same_session() and host.record() == before)
    if mode == "directory-bad" then
        assert(host.modal() and host.control(menu) == old and not host.exists(close))
        return nil
    end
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
        assert(row(source) and not row("192.1.1.2") and not row("192.2.1.2"))
        if mode == "host-pages" then preview() end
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
    if mode ~= "host-pages-custom" then store(i, mode == "directory-persist") end
    click(close)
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
