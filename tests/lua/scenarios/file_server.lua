-- SPDX-License-Identifier: GPL-3.0-or-later
local address = "128.185.0.4"
local menu = "menuscreentext 0 4 " .. address
local close = "fileserverscreen_click 2 " .. address
local first, last = "fileserverscreen_file 0", "fileserverscreen_file 14"
local down, thumb = "scrolldown fileserverscreen_scroll", "scrollbar fileserverscreen_scroll"

local function cases()
    local function add(name, options)
        host.scenario(name, options.locale or "en", options.pack or "", options.overlay or "",
                      options.fixture or "", options.development or false)
    end
    add("default", {fixture = "tools", development = true})
    add("observations", {fixture = "tools", pack = "observations", development = true})
    add("fallback", {locale = "fr"})
    for _, pack in ipairs({"translated", "bad-entry", "file-denied", "entry-log-error", "row-log-error"}) do
        add(pack, {pack = pack})
    end
    for _, pack in ipairs({"firewall", "override", "permission-error"}) do
        add(pack, {fixture = "firewall", pack = pack})
    end
    add("bad-denial", {fixture = "firewall", pack = "firewall", overlay = "bad-denial"})
    add("scroll", {fixture = "fragmented", development = true})
    add("target-policy", {fixture = "tools", pack = "target-policy"})
    add("target-policy-invalid", {pack = "target-policy-invalid"})
    add("missing-bank", {fixture = "missing"})
    add("access", {})
    return nil
end

local function advance(ms) host.advance(ms) end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function reload(variant)
    host.manifest(variant)
    host.key("F5", false)
end

local function starts(id, prefix)
    return string.sub(host.caption(id), 1, #prefix) == prefix
end

local function observed(observer, present, absent)
    if not observer then return end
    click("tutorial_next " .. observer)
    local facts = host.observations()
    assert(facts & present == present and facts & (absent or 0) == 0, "Unexpected tutorial observations")
end

local function login(name)
    click("okbutton 0 0 127.0.0.1")
    advance(1000)
    local observer
    if name == "observations" then
        observer = host.tutorial(true)
        observed(observer, 8192 | 1024, 1 | 2)
    end
    local link = host.link(address)
    assert(link >= 0)
    click("linksscreen_link " .. link)
    for _ = 1, 15 do
        if not host.exists("dialler.number") then break end
        advance(110)
    end
    advance(1000)
    observed(observer, 1 | 2 | 32768)
    click("messagescreen_click 1 " .. address)
    advance(1000)
    observed(observer, 1 | 2 | 65536)
    click("useridscreen_code 0")
    advance(5000)
    click("useridscreen_proceed")
    advance(1500)
    observed(observer, 1 | 2 | 131072)
    assert(host.authenticated())
    return observer
end

local function enter(name)
    local original = host.control(menu)
    if name == "file-denied" then
        local before = host.record()
        assert(not host.permitted())
        click(menu)
        host.reject_direct_entry()
        assert(host.control(menu) == original and not host.exists(first) and host.record() == before)
        return false
    end
    assert(host.permitted())
    host.speed(0)
    local before, expected = host.record(), host.with_log("Accessed fileserver")
    click(menu)
    if name == "bad-entry" or name == "missing-bank" or name == "entry-log-error" then
        assert(host.modal() and host.control(menu) == original and not host.exists(first))
        assert(host.record() == before)
        click("msgbox_close")
        assert(host.diagnostic() ~= "")
        return false
    end
    assert(not host.modal() and not host.exists(menu) and host.record() == expected, host.diagnostic())
    if name == "default" then
        click(close)
        advance(0)
        advance(1000)
        assert(host.bounds(menu, "x") >= 0 and host.record() == expected)
        local reopened = host.with_log("Accessed fileserver")
        click(menu)
        assert(host.record() == reopened)
    end
    return true
end

local function check_rows(name, capture)
    assert(host.bounds(first, "x") == 15 and host.bounds(first, "y") == 140)
    assert(host.bounds(first, "w") == 400 and host.bounds(first, "h") == 14)
    if name ~= "scroll" then
        local title = name == "translated" and "Données é" or "Uplink test data"
        assert(host.contains(host.caption(first), title) and host.contains(host.caption(first), "6 GigaQuads"))
        local second = host.caption("fileserverscreen_file 1")
        assert(host.contains(second, "Level 4") and host.contains(second, "Level 1"))
        assert(host.contains(host.caption("fileserverscreen_file 3"), "9 GigaQuads"))
    end
    if capture and (name == "default" or name == "fallback" or name == "scroll") then host.capture(name) end
end

local function source_log()
    return host.with_log("Accessed file " .. host.source_name())
end

local function no_tool()
    local expected = source_log()
    host.prepare_source()
    click(first)
    host.reject_stale()
    assert(host.record() == expected and host.selected() == 0)
    local fake = host.unsupported_task("Tutorial")
    host.select(fake)
    host.reject_source()
    assert(host.selected() == fake and host.remove(fake))
end

local function target(name, tutorial)
    local before, expected = host.record(), source_log()
    click(first)
    if name == "firewall" or name == "bad-denial" or name == "permission-error" or name == "row-log-error" then
        assert(host.modal() and host.selected() == tutorial and host.record() == before)
        if name == "firewall" then
            advance(2000)
            assert(host.contains(host.message(), "Denied access by Firewall"))
        else
            assert(host.diagnostic() ~= "")
        end
        click("msgbox_close")
        if name == "firewall" then
            click(last)
            assert(host.modal() and host.selected() == tutorial)
            click("msgbox_close")
        end
        return
    end
    assert(host.selected() == 0 and host.last_target(tutorial) and host.record() == expected)
    host.select(tutorial)
    click(last)
    if name ~= "scroll" then assert(host.selected() == tutorial) end
end

local function replace_list(tutorial, before)
    local row, bar = host.control(first), host.control(thumb)
    host.select(tutorial)
    for _, variant in ipairs({"invalid", "reset", "bad-source"}) do
        reload(variant)
        local error = host.diagnostic()
        if variant == "reset" then assert(host.contains(error, "changed the visible window")) end
        if variant == "bad-source" then assert(host.contains(error, "cannot request a data source")) end
        assert(error ~= "" and host.modal() and not host.exists("partial"))
        assert(host.control(first) == row and host.control(thumb) == bar)
        assert(host.record() == before and host.selected() == tutorial)
        click("msgbox_close")
    end
    reload("replacement")
    assert(host.caption("block 0") == "Free space" and host.caption("block 1") == "Repeated title")
    assert(not host.exists(first) and host.selected() == tutorial)
    reload("routing")
    host.activate_retired(row)
    click("scrolldown rail")
    assert(host.caption("block 0") == "Repeated title")
    click("scrollup rail")
    assert(host.caption("block 0") == "Free space")
    host.key("Escape", false)
    host.key("F9", true)
    assert(host.exists("block 0") and host.record() == before and host.selected() == tutorial)
    click("block 0")
    reload("original")
    assert(starts(first, "Free space") and not host.exists("block 0"))
end

local function scroll(tutorial, development)
    click(down)
    assert(starts(first, "Free space"))
    local expected = host.with_log("Accessed free space at row 1")
    if development then replace_list(tutorial, host.record()) else click(first) end
    assert(host.record() == expected)
    host.reset_bank(15, 15)
    advance(0)
    assert(host.exists(down) and starts(last, "Row"))
    host.reset_bank(2, 0)
    advance(0)
    assert(not host.exists(down) and starts(first, "Free space"))
    host.reset_bank(0, 0)
    advance(0)
    assert(host.caption(first) == "")
end

local function stale_access(tutorial)
    host.select(tutorial)
    host.prepare_source()
    host.disconnect()
    host.reject_stale()
    host.reconnect()
    local before = host.record()
    host.activate(first)
    assert(host.selected() == tutorial and host.record() == before)
end

local function free_space()
    for _, title in ipairs({"Password_Breaker", "Trace_Tracker"}) do
        local task = host.launch(title)
        host.select(task)
        local expected = host.with_log("Accessed free space at row 3")
        click("fileserverscreen_file 3")
        assert(host.selected() == 0 and host.last_target(task) and host.record() == expected)
        host.select(task)
        host.prepare_free(11)
        assert(host.remove(task))
        host.reject_stale()
    end
end

local source, downloading, destination, stored = 0, 1, 2, 3

local function download(observer, development, capture)
    click("hud_software")
    advance(600)
    observed(observer, 8)
    host.hover("hud_swmenu 1")
    advance(500)
    click("hud_software 0")
    local copier = host.task("File_Copier")
    local bar = "filecopier_progress " .. copier
    assert(copier ~= 0 and host.exists(bar), host.diagnostic())
    observed(observer, 1 | 2 | 4 | 512, 32 | 128 | 256)
    local expected = source_log()
    if development then
        local before = host.record()
        host.hover(first)
        reload("routing")
        assert(host.bounds("block 0", "x") == 34 and not host.exists(first))
        assert(host.selected() == copier and host.record() == before)
        observed(observer, 1 | 2 | 512, 4)
        click("block 0")
        reload("original")
        observed(observer, 1 | 2 | 4, 512)
    else
        click(first)
    end
    assert(host.copier("phase") == source and host.copier("required") == 270)
    assert(host.last_target(copier) and host.record() == expected)
    host.speed(1)
    advance(101)
    advance(1)
    assert(host.copier("phase") == downloading and host.caption(bar) == "Downloading...")
    if observer then
        host.speed(0)
        local second = host.launch("File_Copier")
        observed(observer, 1 | 2 | 4 | 128, 32 | 256 | 512 | 1024)
        assert(host.remove(second))
        observed(observer, 128 | 1024, 512)
        host.select(copier)
        host.speed(1)
    end
    assert(host.ink(host.bounds(bar, "x") + 5, host.bounds(bar, "y"), 110, 13, 200) >= 8)
    assert(host.ink(335, 23 + host.task_row(copier) * 15, 100, 10, 200) >= 8)
    if capture then host.capture("copier") end
    for _ = 1, 1000 do
        if host.copier("phase") == destination then break end
        advance(100)
    end
    assert(host.copier("phase") == destination and host.selected() == copier)
    observed(observer, 1 | 2 | 4 | 256 | 512, 32 | 128)
    return copier
end

local function place_copy(copier, observer, capture)
    host.speed(0)
    click("hud_memory")
    advance(1000)
    local data, bank = host.source_data(), host.remote_bank()
    local slot = host.placement()
    assert(slot >= 0 and slot < 48)
    if observer then
        host.prepare_destination(slot)
        observed(observer, 256 | 512, 32)
        host.discard()
    end
    click("memory_block " .. slot)
    assert(host.gateway_data(slot) == data and host.remote_bank() == bank and host.copier("phase") == stored)
    observed(observer, 32, 128 | 256)
    advance(1000)
    assert(host.copier("phase") == stored)
    host.speed(1)
    advance(1000)
    assert(host.copier("phase") == source and host.copier("required") == 0 and host.copier("completed") == 0)
    host.drop(240, 400)
    assert(host.selected() == 0 and host.ink(763, 237 + slot * 10, 210, 10, 200) >= 8)
    if capture then host.capture("stored") end
    click("filecopier_close " .. copier)
    assert(host.task("File_Copier") == 0)
    host.speed(0)
    return slot, data
end

local function changed_bank(tutorial)
    host.select(tutorial)
    host.prepare_source()
    host.replace_source()
    local replacement = host.record()
    host.reject_stale()
    assert(host.record() == replacement and host.selected() == tutorial)
    local previous = host.control(first)
    click(first)
    assert(host.selected() == tutorial and host.control(first) ~= previous)
    click(first)
    assert(host.selected() == 0)
    host.check_command_lifetime()
    host.select(tutorial)
    host.prepare_free(11)
    host.deselect()
    host.reject_stale()
end

local function attach_copy(slot, data)
    local contact = host.contact()
    click("hud_mission 0")
    advance(1000)
    click("mission_reply")
    advance(10000)
    assert(host.caption("sendmail_to") == contact and host.caption("sendmail_subject") == "Mission completed")
    click("sendmail_file")
    advance(1000)
    local row = host.find_control("sendmail_file ", host.source_name())
    assert(row ~= "" and host.caption(row) == host.source_name())
    local bank, account = host.gateway_bank(), host.account()
    click(row)
    host.store()
    assert(host.attachment() == data and host.gateway_bank() == bank and host.account() == account)
    assert(host.mission_count() == 1 and host.contact() == contact and host.claim_matches())
    assert(host.mission_complete())
    assert(host.erase(slot) and host.attachment() == data)
    click("sendmail_title")
end

local function deliver(observer)
    click("worldmap_connect")
    assert(not host.connected())
    click("disconnectedscreen_click 0 127.0.0.1")
    advance(1000)
    if observer then
        click("hud_sendmail")
        observed(observer, 16 | 2048, 32)
        host.swap_attachment()
        observed(observer, 2048, 16 | 32)
        host.swap_attachment()
        observed(observer, 16 | 2048, 32)
        click("sendmail_close")
    end
    local attachment = host.attachment()
    host.save()
    assert(attachment ~= 0 and host.draft_restored())
    local cursor, receipts, balance, disk = host.cursor(), host.receipts(), host.balance(), host.disk()
    click("hud_sendmail")
    click("sendmail_send")
    assert(not host.exists("sendmail_title") and host.draft_empty() and host.pending_count() == 1)
    assert(host.pending_attachment() == attachment and host.cursor() == cursor)
    host.speed(1)
    host.advance_to(cursor + 1)
    advance(0)
    local diagnostic = host.diagnostic()
    assert(diagnostic == "", diagnostic)
    assert(host.pending_count() == 0 and host.mission_count() == 0)
    assert(host.receipts() == receipts + 1 and host.messages() == 3 and host.balance() == balance)
    assert(host.rating() == 2 and host.disk() == disk and not host.modal())
    local account = host.account()
    host.save()
    host.reopen()
    assert(host.pending_count() == 0 and host.mission_count() == 0 and host.draft_empty() and host.account() == account)
end

local function target_policy(invalid)
    if invalid then
        local tutorial = host.tutorial(false)
        host.select(tutorial)
        local before = host.record()
        click(first)
        assert(host.modal() and host.contains(host.diagnostic(), "Invalid file target task response"))
        assert(host.selected() == tutorial and host.record() == before)
        return
    end

    local copier = host.launch("File_Copier")
    host.select(copier)
    local expected = source_log()
    click(first)
    assert(host.selected() == copier and host.copier("required") == 0)
    assert(host.record() == expected and not host.modal(), host.diagnostic())

    click("hud_memory")
    advance(1000)
    local slot = host.placement()
    assert(slot >= 0)
    local before = host.record()
    click("memory_block " .. slot)
    assert(host.selected() == 0 and host.last_target(copier) and host.copier("required") == 0)
    assert(host.record() == before and not host.modal(), host.diagnostic())
end

local function run(name, development, capture)
    local disk = host.disk()
    local observer = login(name)
    if not enter(name) then
        assert(host.disk() == disk)
        return nil
    end
    check_rows(name, capture)
    if name == "target-policy" or name == "target-policy-invalid" then
        target_policy(name == "target-policy-invalid")
        assert(host.disk() == disk)
        return nil
    end
    local full = name == "default" or name == "observations"
    if full then no_tool() end
    local tutorial = observer or host.tutorial(false)
    host.select(tutorial)
    advance(0)
    observed(observer, 1 | 2 | 4, 32)
    target(name, tutorial)
    if full then
        free_space()
        local copier = download(observer, development, capture)
        local slot, data = place_copy(copier, observer, capture)
        changed_bank(tutorial)
        attach_copy(slot, data)
    elseif name == "scroll" then
        scroll(tutorial, development)
    elseif name == "access" then
        stale_access(tutorial)
        assert(host.disk() == disk)
        return nil
    end
    if name == "scroll" and development then
        reload("routing")
        assert(host.exists("block 0") and not host.exists(first))
        host.key("F9", false)
        host.manifest("original")
    else
        host.key("Escape", false)
    end
    advance(1500)
    assert(host.exists(menu) and not host.exists(first) and not host.exists("block 0"))
    if name ~= "permission-error" and name ~= "bad-denial" then assert(host.diagnostic() == "") end
    assert(host.disk() == disk)
    if full then deliver(observer) end
    return nil
end

return {cases = cases, run = run}
