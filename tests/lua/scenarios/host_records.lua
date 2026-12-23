-- SPDX-License-Identifier: GPL-3.0-or-later
local prev, next_record = "recordscreen_scrollleft", "recordscreen_scrollright"
local commit, subtitle = "recordscreen_commit", "recordscreen_subtitle"
local name, second = "recordscreen_value 0", "recordscreen_value 1"

local function tick(ms)
    host.tick(ms or 110)
    local error = host.diagnostic()
    assert(error == "", error)
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
    tick()
end

local function reload(manifest)
    host.manifest(manifest)
    host.key("F5", false)
    local error = host.diagnostic()
    if manifest == "invalid" then
        assert(error ~= "" and host.modal())
        host.dismiss()
    else
        assert(error == "", error)
    end
end

local function preview(first, second_name)
    local world, old = host.record(), host.control(commit)
    reload("invalid")
    assert(host.control(commit) == old and not host.exists("partial") and host.record() == world)
    reload("routing")
    host.activate_retired(old)
    assert(not host.exists(commit) and host.caption("owner") == first)
    assert(host.bounds("owner", "x") == 75)
    host.key("F9", false)
    assert(host.caption("owner") == second_name, host.diagnostic())
    reload("original")
    assert(host.caption(name) == second_name and host.record() == world and host.same_grant())
end

local function check_commit(custom, ordinal)
    local count, world = host.log_count(), host.record()
    click(commit)
    if custom then
        assert(host.modal() and host.record() == world)
        host.dismiss()
    else
        assert(not host.modal() and host.log_count() == count + 1)
        assert(host.paired("Changed Record #" .. ordinal))
    end
end

local function browser(menu, address, company, custom)
    local count = host.log_count()
    click(menu)
    assert(host.caption(subtitle) == (company and "Records" or "Bank accounts"))
    local labels = company and {"Name", "Password", "Security"} or {"Name", "Account Number", "Password", "Security"}
    for i, label in ipairs(labels) do assert(host.caption("recordscreen_title " .. (i - 1)) == label) end
    if company then
        assert(host.caption("recordscreen_maintitle") == "Example {Labs}" and host.caption(second) == "fixture-password")
    else
        assert(host.caption(second) == "3")
    end
    assert(host.same_records() and host.paired("Accessed logs") and host.log_count() == count + 1)
    local first, other = company and "admin" or "Other owner", company and "reader" or "Speaker"
    assert(host.caption(name) == first)
    click(prev)
    assert(host.caption(name) == first)
    click(next_record)
    assert(host.caption(name) == other and host.log_count() == count + 1)
    if not company then assert(host.caption(second) == "50") end
    local visible = host.control(name)
    click(name)
    host.text_input("Must not edit")
    host.key("Return", false)
    host.key("Escape", false)
    assert(host.control(name) == visible and host.caption(name) == other and host.same_records())
    if not company then host.capture(custom and "bank-records-custom" or "bank-records") end
    if not custom then
        if company then
            click(prev)
            preview(first, other)
        else
            preview(other, "Speaker")
            assert(host.caption(second) == "6")
            click(prev)
            assert(host.caption(second) == "50")
        end
    end
    if not company then host.prepare_commit() end
    check_commit(custom, 1)
    if company then
        assert(host.same_records())
    else
        if not custom then
            assert(host.account("Speaker") == "50")
            host.reject_stale()
            check_commit(false, 1)
        end
        click(next_record)
        assert(host.caption(second) == "6")
        check_commit(custom, 2)
        click(next_record)
        assert(host.caption(name) == "Detached record" and host.caption("recordscreen_title 1") == "Memo")
        assert(host.caption(second) == "First line\nSecond line" and host.bounds(second, "h") == 30)
        click(next_record)
        assert(host.caption(name) == "Detached record")
        host.checkpoint()
    end
    click((company and "recordscreen_click 1 " or "recordscreen_click 16 ") .. address)
    tick(1320)
    assert(host.exists(menu) and not host.exists(subtitle) and not host.exists(commit) and host.same_grant())
    local closed = host.record()
    host.activate_retired(visible)
    tick(0)
    assert(host.record() == closed and not host.exists(commit))
end

local function rejected(id)
    local before, control = host.record(), host.control(id)
    host.activate(id)
    host.tick(0)
    assert(host.diagnostic() ~= "" and host.modal() and host.control(id) == control)
    assert(host.same_grant() and host.record() == before)
end

local function failure(menu, mode)
    if mode == "records-denied" then
        assert(not host.permitted("records.read") and host.permitted("logs.read"))
        local before, control = host.record(), host.control(menu)
        host.activate(menu)
        tick(0)
        assert(host.control(menu) == control and host.record() == before and not host.exists(commit))
        return
    end
    if mode == "bad-records" or mode == "record-log-error" then
        rejected(menu)
        assert(not host.exists(commit))
        return
    end
    click(menu)
    if mode == "empty-records" then
        assert(not host.exists(name))
        click(prev)
        click(next_record)
    end
    if mode == "empty-records" or mode == "commit-log-error" then return rejected(commit) end
    local entered = host.record()
    click(commit)
    if mode == "proxy-records" then
        assert(host.modal() and host.record() == entered)
        for _ = 1, 100 do
            if host.message() == "Denied access by Proxy Server" then break end
            tick()
        end
        assert(host.message() == "Denied access by Proxy Server")
    else
        assert(mode == "allow-proxy" and not host.modal() and host.name(0) == "Other owner")
        assert(host.record() ~= entered and host.permitted("records.read"))
    end
end

local function run(mode, address)
    local company = mode == "host-pages" or mode == "host-pages-custom"
    local menu = (company and "menuscreentext 1 4 " or "menuscreentext 0 17 ") .. address
    if company or mode == "default" or mode == "custom" then
        browser(menu, address, company, mode == "custom" or mode == "host-pages-custom")
    else
        failure(menu, mode)
    end
    return nil
end

return {run = run}
