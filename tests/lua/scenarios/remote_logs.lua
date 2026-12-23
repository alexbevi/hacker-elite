-- SPDX-License-Identifier: GPL-3.0-or-later
local first, thumb = "logscreen_log 0", "scrollbar logscreen_scroll"
local close, down = "logscreen_close", "scrolldown logscreen_scroll"

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function row(index)
    return host.caption("logscreen_log " .. index)
end

local function ends(value, suffix)
    return string.sub(value, -#suffix) == suffix
end

local function check_rows(malformed)
    assert(host.caption("logscreen_maintitle") == "Uplink Test Machine")
    assert(host.caption("logscreen_subtitle") == "Access Logs")
    assert(row(0) == "23:59, 30-12-2010    From 192.0.2.7 : Event 18 é")
    assert(row(8) == "" and ends(row(14), "[Log Deleted]"))
    if malformed then
        assert(ends(row(3), "000c transfered to IP bank, acc no. -1"))
        assert(ends(row(4), "Invalid log"))
        assert(ends(row(5), "Invalid TransferFROM log"))
        assert(ends(row(6), "Invalid TransferTO log"))
        assert(ends(row(7), "Invalid TransferFROM log"))
        assert(ends(row(9), "Invalid TransferTO log"))
        assert(ends(row(10), "Connection from 192.0.2.7 routed to next-host"))
        assert(ends(row(11), "Connection opened to next-host"))
        assert(ends(row(12), "Connection from 192.0.2.7 closed"))
        assert(ends(row(13), "Connection established from 192.0.2.7"))
    end
end

local function blue(x, y)
    return host.rgb(x, y) & 255
end

local function reload(name)
    host.manifest(name)
    host.key("F5", false)
end

local function replace(row_id, thumb_id)
    for _, variant in ipairs({"invalid", "reset"}) do
        reload(variant)
        local error = host.diagnostic()
        assert(error ~= "" and host.modal() and not host.exists("partial"))
        if variant == "reset" then assert(host.contains(error, "changed the visible position")) end
        assert(host.control(first) == row_id and host.control(thumb) == thumb_id)
        click("msgbox_close")
    end
    reload("replacement")
    assert(ends(host.caption("history 0"), "Event 16") and host.caption("history 6") == "")
    assert(not host.exists(first))
    reload("routing")
    host.key("F9", true)
    assert(ends(host.caption("history 0"), "Event 16"))
    host.key("F9", false)
    assert(ends(host.caption("history 0"), "Event 19"))
    for _ = 1, 3 do click("scrolldown rail") end
    assert(ends(host.caption("history 0"), "Event 16"))
    reload("original")
    assert(ends(row(0), "Event 16") and not host.exists("history 0"))
    return host.control(first), host.control(thumb)
end

local function scroll(before, reload_enabled)
    local row_id, thumb_id = host.control(first), host.control(thumb)
    click(down)
    assert(host.control(first) == row_id and ends(row(0), "Event 17"))
    assert(ends(row(14), "0c deposited from IP 7.8.9.0, acc no. 0"))
    click(down)
    assert(ends(row(0), "Event 16") and ends(row(14), "-700c transfered to IP 1.2.3.4, acc no. -50"))
    click(down)
    assert(ends(row(0), "Event 16") and host.record() == before and host.same_trace())

    host.append("Event 19")
    local appended = host.record()
    host.tick(1)
    assert(host.control(first) == row_id and host.control(thumb) == thumb_id and ends(row(0), "Event 16"))
    if reload_enabled then row_id, thumb_id = replace(row_id, thumb_id) end
    assert(host.record() == appended)
    click(down)
    assert(ends(row(0), "Event 16"))
    click("scrollup logscreen_scroll")
    assert(ends(row(0), "Event 17"))

    host.drag("down", 425, 250)
    host.drag("move", 425, 140)
    assert(ends(row(0), "Event 19"))
    host.drag("move", 425, 350)
    assert(ends(row(0), "Event 16") and host.control(thumb) == thumb_id)
    host.drag("up", 425, 250)
    assert(host.record() == appended)

    host.shrink(8)
    host.tick(1)
    assert(not host.exists(thumb) and host.control(first) == row_id)
    assert(ends(row(0), "Connection opened to next-host"))
    host.hide_rows()
    host.tick(1)
    for i = 0, 14 do assert(row(i) == "") end
end

local function reopen(menu, grant)
    local viewed = host.record()
    host.key("Escape", false)
    assert(host.exists(menu) and not host.exists(close) and host.principal() == grant)
    host.tick(1000)
    host.swap_bank()
    local unknown = host.record()
    click(menu)
    assert(host.exists(menu) and not host.exists(close) and host.modal() and host.record() == unknown)
    click("msgbox_close")
    host.swap_bank()
    click(menu)
    click(close)
    assert(host.exists(menu) and host.principal() == grant and host.record() == viewed)
    assert(host.diagnostic() == "")
    host.disconnect()
    local retired = host.record()
    host.activate(menu)
    assert(not host.can_read() and host.snapshot_intact() and host.record() == retired)
end

local function run(name, address, reload_enabled)
    local menu = "menuscreentext 1 3 " .. address
    local original, before, grant = host.control(menu), host.record(), host.principal()
    assert(grant ~= 0)
    if name == "logs-denied" then assert(not host.can_read()) end
    click(menu)
    if name == "logs-denied" or name == "logs-entry-failure" then
        assert(host.control(menu) == original and not host.exists(close))
        assert(host.modal() == (name == "logs-entry-failure"))
        assert(host.record() == before and host.principal() == grant)
        return nil
    end
    assert(host.diagnostic() == "" and not host.modal() and not host.exists(menu) and host.exists(close))
    check_rows(name == "logs")
    click(first)
    assert(host.same_task() and not host.modal() and host.record() == before)
    assert(blue(18, 142) > blue(412, 142) and blue(18, 157) < blue(412, 157))
    host.capture("access-logs")
    scroll(before, reload_enabled)
    reopen(menu, grant)
    return nil
end

return {run = run}
