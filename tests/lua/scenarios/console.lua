-- SPDX-License-Identifier: GPL-3.0-or-later
local field = "console_typehere"
local function cases()
    host.scenario("parser", false, "", "sparse")
    host.scenario("file-read-hole", false, "", "sparse")
    host.scenario("log-read-hole", false, "", "sparse")
    host.scenario("output-style", false, "", "")
    for _, name in ipairs({"timed", "rejected", "cancel", "stale"}) do
        host.scenario(name, false, "", "")
    end
    for _, name in ipairs({"queue-back", "queue-front", "queue-invalid"}) do
        host.scenario(name, false, "", "")
    end
    host.scenario("queue-unissued-id", false, "invalid-queue", "")
    host.scenario("state-rejected", false, "", "")
    host.scenario("proxy", false, "", "proxy")
    host.scenario("program", false, "selected", "programs")
    host.scenario("program-cancelled", false, "selected", "programs")
    host.scenario("program-changed", false, "selected", "programs")
    host.scenario("program-slot-mismatch", false, "selected", "programs")
    host.scenario("program-command-scope", false, "selected", "programs")
    host.scenario("program-feedback-failure", false, "selected", "programs")
    host.scenario("desktop", true, "", "")
    host.scenario("desktop-custom", true, "selected", "")
    host.scenario("desktop-bad", true, "bad-console", "")
    host.scenario("console-route-missing", true, "console-route-missing", "")
    host.scenario("console-route-invalid", true, "console-route-invalid", "")
    host.scenario("desktop-test", true, "", "test")
    host.scenario("desktop-update", true, "", "test")
    host.scenario("desktop-history", true, "", "test")
    host.scenario("desktop-wake", true, "", "")
    host.scenario("desktop-launch", true, "", "programs")
    host.scenario("desktop-launch-bad", true, "bad-disconnect", "programs")
    host.scenario("desktop-faith-reset", true, "", "programs")
    return nil
end

local function tick(ms)
    local error = host.tick(ms or 201)
    assert(error == "", error)
end

local function pending()
    return host.animating() or host.wake_delay() >= 0
end

local function drain()
    while pending() do
        tick(not host.animating() and host.wake_delay() or nil)
    end
end

local function command(value)
    host.post(value, false)
    drain()
end

local function wait_line(expected)
    while host.row(0) ~= expected do tick(1) end
end

local function listing(value, name)
    command(value)
    local i = 0
    while host.native(name, i) ~= "" do
        assert(host.row(i) == host.native(name, i), name .. " row " .. i)
        i = i + 1
    end
    assert(i > 0)
end

local function parser()
    assert(host.row(1) == "Console session started" and host.row(0) == "User 'admin' logged on")
    listing("irrelevantHELPdir", "help")
    listing("worddir", "root")
    command("x cd usr")
    assert(host.caption(field) == "/:>" and host.row(0) == "Unrecognised directory")
    command("CD SYS")
    listing("dir", "sys")
    command("cd ..")
    host.post("cd usr", false)
    command("dir")
    assert(host.row(2) == "usr:>dir" and host.row(1) == "Directory listing for USR:")
    assert(host.row(0) == "Zoë's {file}%s    2Gq")
    command("literal without marker")
    host.post("literal without marker", true)
    drain()
    assert(host.row(1) == "literal without marker" and host.row(0) == "Unrecognised text")

    host.post("dir", false)
    local unicode = false
    while pending() do
        tick(1)
        assert(host.valid_rows())
        unicode = unicode or string.sub(host.row(0), 1, #"Zoë") == "Zoë"
    end
    assert(unicode and host.visible())
    command("delete")
    assert(host.formatted() and host.populated() == 0)
    for i = 0, 20 do assert(host.row(i) ~= "Deleting Zoë's {file}%s...") end

    command("cd log")
    command("dir")
    command("delete")
    assert(host.log_count() == host.original_count())
    for i = 0, host.log_count() - 1 do
        assert(host.original_intact(i))
        if host.was_visible(i) then assert(host.sentinel(i)) else assert(not host.occupied(i)) end
    end
    command("run missing")
    assert(host.row(0) == "Invalid directory")
    assert(host.compose("ime"))
    local prompt = host.caption(field)
    assert(host.enter() and not host.animating() and host.caption(field) == prompt)
    host.compose("")
    command("exit")
    assert(host.navigation() == "menu")
end

local function sparse_read(name)
    host.reload("sparse-read", 0)
    host.snapshot()
    local log = name == "log-read-hole"
    host.post(log and "log" or "file", true)
    local error = host.tick(1)
    local expected = log and "Expected a visible log slot" or "Expected an occupied file slot"
    assert(host.contains(error, expected), error)
    assert(host.same_world() and not host.animating())
end

local function output_style()
    command("cd sys")
    host.post("dir", false)
    tick(1)
    tick(100)
    local latest = "console_text 20"
    local partial = host.caption(latest)
    assert(partial ~= "" and partial ~= "sys:>dir")
    assert(host.output_pixels(22, 350, 90, 15) > 0)
    host.reload("centered", 0)
    assert(host.caption(latest) == partial)
    assert(host.output_pixels(22, 350, 90, 15) == 0)
    assert(host.output_pixels(175, 350, 90, 15) > 0)
    tick(100)
    assert(host.caption(latest) == "sys:>dir")
    host.reload("original", 0)
    drain()

    local line = string.rep("Zoë é ", 90)
    host.post(line, true)
    tick(1)
    tick(200)
    assert(host.caption(latest) == line and host.valid_rows())
    assert(host.output_pixels(22, 350, 390, 15) > 0)
    assert(host.output_pixels(412, 350, 10, 15) == 0)
    assert(host.output_pixels(22, 365, 390, 4) == 0)
    drain()
end

local function timed()
    command("cd sys")
    host.post("delete", false)
    wait_line("Deleting boot.sys...")
    host.reload("replacement", 0)
    assert(host.exists("line 0") and not host.exists("deleted line 0"))
    host.reload("original", 0)
    tick(1)
    assert(host.wake_delay() == 5001)
    host.reload("queue-only", 0)
    assert(host.wake_delay() == 5001)
    host.reload("hold-update", 0)
    assert(host.wake_delay() == -1 and host.animating())
    host.reload("original", 0)
    assert(host.wake_delay() == 5001)
    host.schedule_focused_caret()
    assert(not host.animating() and host.wake_delay() == 5001)
    tick(5000)
    assert(host.wake_delay() == 1 and host.row(0) == "Deleting boot.sys..." and not host.redraw_requested())
    tick(1)
    assert(host.redraw_requested() and not host.redraw_requested())
    tick(200)
    assert(host.row(0) == "Deleting kernel.sys...")
    drain()
    assert(not host.formatted())
    host.reload("replacement", 0)
    assert(host.exists("deleted line 0") and not host.exists("line 0"))
    host.reload("original", 0)
    command("dir")
    assert(host.row(0) == "No files found")
    host.post("shutdown", false)
    while host.running() do tick(1) end
    assert(host.row(0) ~= "Shutting down system...")
    drain()
    assert(host.navigation() == "disconnect")
end

local function queue_order(name)
    command("cd sys")
    host.post("delete", false)
    wait_line("Deleting boot.sys...")
    tick(1)
    if name == "queue-front" then host.reload("front-placement", 0) end
    host.post("cd usr", false)
    tick(4000)
    assert(host.row(0) == "Deleting boot.sys..." and host.caption(field) == "sys:>")
    drain()

    local rows = {}
    for i = 0, 20 do rows[host.row(i)] = i end
    local cd = assert(rows["sys:>cd usr"])
    local kernel = assert(rows["Deleting kernel.sys..."])
    local os = assert(rows["Deleting os.sys..."])
    assert(kernel > cd)
    if name == "queue-front" then
        assert(cd > os)
    else
        assert(os > cd)
    end
    assert(host.caption(field) == "usr:>")
end

local function invalid_placement()
    command("cd usr")
    host.reload("invalid-placement", 0)
    host.snapshot()
    host.post("delete", false)
    local error = ""
    while error == "" and pending() do error = host.tick(201) end
    assert(host.contains(error, "Invalid Console queue placement"), error)
    assert(host.same_world() and not host.animating())
end

local function unissued_queue_id()
    host.snapshot()
    host.post("shutdown", false)
    local error = host.tick(1)
    assert(host.contains(error, "Invalid Console queue insertion"), error)
    assert(host.same_world() and host.running() and not host.animating())
end

local function rejected_state()
    command("cd sys")
    host.reload("rejected-directory", 0)
    host.snapshot()
    host.post("cd usr", false)
    assert(host.caption(field) == "sys:>")
    local error = host.tick(1)
    assert(host.contains(error, "Rejected Console directory change"), error)
    assert(host.caption(field) == "sys:>" and host.same_world() and not host.animating())
end

local function rejected()
    command("cd sys")
    host.post("delete", false)
    wait_line("Deleting boot.sys...")
    host.reload("replacement", 0)
    drain()
    host.reload("original", 0)
    command("dir")
    assert(host.row(0) == "No files found")
    host.post("shutdown", false)
    tick()
    tick()
    host.snapshot()
    host.reload("replacement", 0)
    assert(host.contains(host.tick(1), "rejected shutdown"))
    assert(host.same_world() and not host.animating())
    host.close()
end

local function cancel(name)
    command("cd usr")
    host.post("delete", false)
    wait_line("Deleting all files in USR...")
    host.snapshot()
    if name == "cancel" then
        host.close()
        assert(not host.exists(field))
    else
        host.reauthenticate()
        host.tick(100000)
        assert(not host.animating())
    end
    assert(host.same_files())
end

local function proxy()
    command("cd sys")
    command("delete")
    local denial = "Denied access by Proxy Server"
    assert(host.row(0) == denial)
    host.post("shutdown", false)
    for _ = 1, 20 do
        if host.modal() then break end
        tick()
    end
    assert(host.modal() and host.message(5000) == denial and host.running())
end

local function launch_probe()
    host.post("RUN CALIBRATION PROBE", false)
    wait_line("Program started.")
    tick(1)
    assert(host.row(1) == "Launching Calibration Probe.")
end

local function save()
    host.save()
    assert(host.restored())
end

local function reject_program(command, diagnostic)
    host.snapshot()
    host.post(command, false)
    local error = ""
    while error == "" and pending() do error = host.tick(201) end
    assert(host.contains(error, diagnostic) and host.same_world(), error)
end

local function program()
    command("cd usr")
    command("run absent")
    assert(host.row(0) == "Program file not found.")
    command("run fixture data")
    assert(host.row(0) == "This file is not executable.")
    host.snapshot()
    local news, seed, sequence = host.expected_news(), host.next_seed(), host.next_sequence()
    launch_probe()
    host.draft("usr:>unfinished")
    host.reload("routing", 500)
    assert(host.retired() and host.caption("draft") == "usr:>unfinished" and host.same_world())
    tick(1000)
    assert(host.same_world())
    tick(1)
    assert(host.seed() == seed and host.news_count() == 1 and host.news_type() == news)
    assert(host.scene_count() == 1 and host.scene(10, sequence, 8, 1))
    host.reload("original", 0)
    host.draft("usr:>")
    drain()
    assert(host.seed() == seed and host.news_count() == 1 and host.scene_count() == 1)
    assert(host.row(0) == "Replacement view received program feedback.")

    reject_program("run broken sensor", "synthetic program failure")
    save()
end

local function failed_feedback()
    command("cd usr")
    reject_program("run silent probe", "synthetic feedback failure")
end

local function cancelled_program()
    command("cd usr")
    launch_probe()
    assert(host.remove_file("calibration probe"))
    host.snapshot()
    drain()
    assert(host.same_world())
    assert(host.restore_file())
    launch_probe()
    host.snapshot()
    host.close()
    assert(host.same_world() and host.news_count() == 0)
end

local function rejected_program_request(name)
    command("cd usr")
    launch_probe()
    host.snapshot()
    if name == "program-command-scope" then
        host.reload("wrong-command", 0)
        local error = ""
        while error == "" and pending() do error = host.tick(201) end
        assert(host.contains(error, "Unexpected Console command"), error)
    else
        host.reload("mismatched", 0)
        drain()
    end
    assert(host.same_world() and host.news_count() == 0)
end

local function changed_program()
    command("cd usr")
    launch_probe()
    assert(host.remove_file("calibration probe"))
    assert(host.insert_file("CALIBRATION PROBE", 1, 1.25))
    assert(host.insert_file("Calibration Probe", 2, 1.25))
    assert(host.remove_file("fixture data"))
    host.snapshot()
    drain()
    assert(host.same_world() and host.news_count() == 0)

    command("run calibration probe")
    assert(host.row(0) == "This file is not executable.")
    assert(host.remove_file("calibration probe"))
    launch_probe()
    assert(host.remove_file("calibration probe"))
    assert(host.insert_file("CaLiBrAtIoN PrObE", 2, 2.5))
    drain()
    assert(host.news_count() == 1 and host.scene_count() == 1)
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function frame(ms)
    host.tick(ms or 201)
    local error = host.diagnostic()
    assert(error == "", error)
end

local function frames(count)
    for _ = 1, count do frame() end
end

local function post(value, count)
    click(field)
    host.text_input(value)
    click("console_post")
    frames(count)
end

local function open_console(name)
    local test = name == "desktop-test" or name == "desktop-update" or name == "desktop-history"
    local address = host.address()
    click("okbutton 0 0 127.0.0.1")
    frames(10)
    host.speed(1)
    click("linksscreen_link " .. host.link())
    frames(70)
    if test then
        click("messagescreen_click 1 " .. address)
        frames(10)
    end
    assert(host.connected() and host.exists("useridscreen_name"))
    host.speed(0)
    host.fill_login()
    click("useridscreen_proceed")
    frames(10)
    if not test then
        click("menuscreentext 3 7 " .. address)
        frames(10)
    end

    local menu = "menuscreentext 2 " .. (test and "5 " or "8 ") .. address
    local before, old = host.record(), host.control(menu)
    click(menu)
    if name == "desktop-bad" or name == "console-route-missing" or name == "console-route-invalid" then
        local error = host.diagnostic()
        assert(host.modal() and host.control(menu) == old and not host.exists("console_title"), error)
        if name == "desktop-bad" then
            assert(error ~= "")
        elseif name == "console-route-invalid" then
            assert(host.contains(error, "Console cannot request a data source or parent"), error)
        end
        assert(host.record() == before)
        return
    end
    frames(10)
    assert(host.exists(field) and host.last_log() == "Accessed console")
    return menu
end

local function reload(manifest)
    host.manifest(manifest)
    host.key("F5", false)
    local error = host.diagnostic()
    if manifest == "invalid" then
        assert(error ~= "" and host.modal())
    else
        assert(error == "", error)
    end
end

local function desktop_wake()
    post("cd sys", 12)
    post("delete", 0)
    for _ = 1, 30 do
        if host.wake_delay() >= 0 then break end
        frame()
    end
    local previous = host.caption("console_text 20")
    assert(previous == "Deleting boot.sys..." and host.wake_delay() == 5001 and host.remote_on_demand())
    local deadline = host.milliseconds() + host.wake_delay() - 1
    host.focus_lost()
    reload("original")
    assert(host.wake_delay() == deadline - host.milliseconds() + 1)
    frame(deadline - host.milliseconds())
    assert(host.wake_delay() == 1 and host.caption("console_text 20") == previous and not host.redraw_requested())
    frame(1)
    assert(host.redraw_requested() and not host.redraw_requested() and host.wake_delay() == -1)
    for _ = 1, 20 do
        if host.wake_delay() >= 0 then break end
        frame()
    end
    assert(host.wake_delay() == 5001, "The following command did not get its own delay")
    click("worldmap_connect")
    assert(not host.exists(field) and host.wake_delay() == -1 and not host.redraw_requested())
    frame(6000)
    assert(not host.exists(field) and host.wake_delay() == -1)
end

local function preview(menu)
    post("cd sys", 10)
    post("dir", 1)
    frame(90)
    click(field)
    host.text_input("pending")
    local old = host.control(field)
    local partial = host.caption("console_text 20")
    assert(partial ~= "" and partial ~= "sys:>dir")
    local saved = host.record()
    host.preedit("ime", 2, 0)
    host.manifest("replacement")
    host.key("F5", false)
    local error = host.diagnostic()
    assert(host.modal() and host.contains(error, "unavailable during input composition"), error)
    assert(host.control(field) == old and host.caption(field) == "sys:>pending" and host.record() == saved)
    click("msgbox_close")
    click(field)
    host.preedit("", 0, 0)

    host.manifest("nonregion-editor")
    host.key("F5", false)
    error = host.diagnostic()
    assert(host.modal() and host.contains(error, "Editor requires a stationary region"), error)
    assert(host.control(field) == old and host.caption(field) == "sys:>pending" and host.record() == saved)
    click("msgbox_close")
    click(field)

    reload("invalid")
    assert(host.control(field) == old and not host.exists("partial"))
    click("msgbox_close")
    click(field)
    reload("replacement")
    host.activate_retired(old)
    assert(host.focused("draft") and host.caption("draft") == "sys:>pending")
    assert(host.caption("line 20") == partial)
    reload("routing")
    host.key("Return", false)
    click("submit")
    assert(host.focused("draft") and host.caption("draft") == "sys:>pending")
    reload("original")
    frame(110)
    assert(host.caption("console_text 20") == "sys:>dir" and host.caption(field) == "sys:>pending")
    frames(16)
    assert(host.caption("console_text 19") == "   boot.sys" and host.record() == saved)

    click("console_post")
    frames(10)
    assert(host.caption(field) == "sys:>")

    local before_input = host.control(field)
    host.manifest("missing-submit")
    host.key("F5", false)
    error = host.diagnostic()
    assert(host.modal() and host.contains(error, "Missing form submit control"), error)
    assert(host.control(field) == before_input and not host.exists("selected draft") and host.record() == saved)
    click("msgbox_close")
    click(field)
    reload("declared-input")
    local declared = "selected draft"
    assert(not host.exists(field) and host.focused(declared) and host.caption(declared) == "sys:>")
    host.text_input("return route")
    host.key("Return", false)
    assert(host.caption(declared) == "sys:>" and host.diagnostic() == "")
    click(declared)
    host.text_input("post route")
    click("selected submit")
    assert(host.caption(declared) == "sys:>" and host.diagnostic() == "" and host.record() == saved)
    reload("original")

    post("delete", 1)
    local latest = "console_text 20"
    for _ = 1, 20 do
        if host.caption(latest) == "Deleting boot.sys..." then break end
        frame()
    end
    assert(host.caption(latest) == "Deleting boot.sys...")
    local pending_field, before_erase = host.control(field), host.record()
    host.manifest("invalid-state")
    host.key("F5", false)
    local state_error = host.diagnostic()
    assert(host.modal() and host.contains(state_error, "Console state did not preserve its snapshot"), state_error)
    assert(host.control(field) == pending_field and host.caption(field) == "sys:>")
    assert(host.caption(latest) == "Deleting boot.sys..." and host.record() == before_erase)
    click("msgbox_close")
    frames(100)
    local accepted, after_erase = host.control(field), host.record()
    reload("invalid")
    assert(host.control(field) == accepted and host.record() == after_erase)
    click("msgbox_close")
    reload("replacement")
    assert(host.exists("deleted line 0") and host.record() == after_erase)
    reload("routing")
    click("draft")
    frames(10)
    assert(host.exists(menu))
    click(menu)
    frames(10)
    reload("original")
    post("disconnect", 20)
    assert(not host.connected() and not host.exists(field))
end

local function update_preview(menu)
    post("cd sys", 10)
    post("dir", 1)
    frame(90)
    click(field)
    host.text_input("pending")
    local partial = host.caption("console_text 20")
    assert(partial ~= "" and partial ~= "sys:>dir")
    local before = host.record()

    reload("hold-update")
    frames(16)
    assert(host.caption("console_text 20") == partial and host.caption(field) == "sys:>pending")
    local held = host.control(field)
    host.manifest("invalid-update")
    host.key("F5", false)
    local error = host.diagnostic()
    assert(host.modal() and host.contains(error, "Invalid Console update operation"), error)
    assert(host.control(field) == held and host.record() == before)
    click("msgbox_close")
    frames(8)
    assert(host.caption("console_text 20") == partial)

    reload("original")
    frames(24)
    assert(host.caption("console_text 19") == "   boot.sys" and host.caption(field) == "sys:>pending")
    assert(host.record() == before)
    click("console_post")
    frames(10)
    post("exit", 10)
    assert(host.exists(menu) and not host.exists(field))
end

local function history_preview(menu)
    post("cd sys", 10)
    post("dir", 1)
    frame(90)
    local latest, previous = "console_text 20", "console_text 19"
    local partial, older = host.caption(latest), host.caption(previous)
    assert(partial ~= "" and partial ~= "sys:>dir" and older ~= "")
    local control = host.control(field)
    host.manifest("invalid-history")
    host.key("F5", false)
    local error = host.diagnostic()
    assert(host.modal() and host.contains(error, "did not preserve its visible captions"), error)
    assert(host.control(field) == control and host.caption(latest) == partial and host.caption(previous) == older)
    click("msgbox_close")

    reload("clear-history")
    assert(host.caption(latest) == partial and host.caption(previous) == older)
    frame(110)
    assert(host.caption(latest) == "sys:>dir" and host.caption(previous) == older)
    frames(16)
    assert(host.caption(previous) == "")
    reload("original")
    post("exit", 10)
    assert(host.exists(menu) and not host.exists(field))
end

local function shutdown(menu, custom)
    post("cd usr", 10)
    post("delete", 30)
    assert(host.formatted() ~= custom)
    post("cd sys", 10)
    post("delete", 100)
    post("exit", 10)
    assert(host.exists(menu))
    click(menu)
    frames(10)
    post("shutdown", 130)
    assert(host.connected() and host.running())
    post("cd sys", 10)
    post("delete", 100)
    post("shutdown", 0)
    for _ = 1, 160 do
        assert(host.connected())
        host.redraw_requested()
        local wake = host.wake_delay()
        frame(wake > 0 and wake or 201)
        if not host.connected() then
            assert(wake > 0 and host.redraw_requested() and not host.redraw_requested())
            break
        end
    end
    assert(not host.connected() and not host.exists(field))
    assert(not host.running() and host.news_count() == 0 and host.formatted() ~= custom)
    save()
    host.security_sweep()
    host.speed(1)
    frame()
    assert(host.news_count() > 0 and host.news_type() == (custom and 5 or 6))
    save()
end

local function faith()
    host.stage_faith()
    post("run faith", 0)
    local output = "console_text 20"
    for _ = 1, 10 do
        if host.caption(output) == "Program started." then break end
        frame()
    end
    assert(host.caption(output) == "Program started.")
    frame()
    local due = host.date()
    host.schedule_reset()
    host.speed(1)
    frame(1000)
    assert(not host.running() and host.version_is(50) and not host.victory() and host.reset_due() == due)
    local infected = host.infection_date()
    local seed = host.cross_deadline()
    frame(1)
    assert(host.running() and host.version_is(0) and host.infection_date() == infected)
    assert(host.infections_empty() and host.news_count() == 0 and host.seed() == seed)
    assert(host.connected() and host.authenticated() and host.victory() and host.reports(5, 3, 10800) == 1)
    frames(6)
    assert(host.caption("console_text 18") == "Cleanup succeeded.")
    assert(host.caption("console_text 19") == "This computer is clear of Revelation.")
    save()
end

local function launch(name)
    host.reset_attempts()
    post("cd usr", 10)
    if name == "desktop-faith-reset" then return faith() end
    host.snapshot()
    post("run revelation", 0)
    if name == "desktop-launch-bad" then
        local error = ""
        for _ = 1, 40 do
            host.tick(201)
            error = host.diagnostic()
            if error ~= "" then break end
        end
        assert(error ~= "" and host.same_world() and host.exists(field))
        return
    end
    frames(40)
    assert(not host.connected() and not host.exists(field) and not host.running())
    assert(host.version_is(50) and host.infection_date() == host.date() and host.formatted())
    assert(host.infected_here() and host.attempts() == 1 and host.news_count() == 1 and host.sole_log_type() == 3)
    save()
    host.reset_security()
    assert(host.running() and host.version_is(0) and host.infection_date() == host.date())
    assert(not host.formatted() and host.infections_empty() and host.news_count() == 1)
end

local pages = {
    ["file-read-hole"] = sparse_read, ["log-read-hole"] = sparse_read,
    parser = parser, ["output-style"] = output_style, timed = timed, rejected = rejected, cancel = cancel, stale = cancel, proxy = proxy,
    ["queue-back"] = queue_order, ["queue-front"] = queue_order, ["queue-invalid"] = invalid_placement,
    ["queue-unissued-id"] = unissued_queue_id, ["state-rejected"] = rejected_state,
    program = program, ["program-cancelled"] = cancelled_program, ["program-changed"] = changed_program,
    ["program-slot-mismatch"] = rejected_program_request, ["program-command-scope"] = rejected_program_request,
    ["program-feedback-failure"] = failed_feedback,
}

local function run(name)
    if pages[name] then
        pages[name](name)
    else
        local menu = open_console(name)
        if name == "desktop-test" then preview(menu)
        elseif name == "desktop-update" then update_preview(menu)
        elseif name == "desktop-history" then history_preview(menu)
        elseif name == "desktop-wake" then desktop_wake()
        elseif name == "desktop" or name == "desktop-custom" then shutdown(menu, name == "desktop-custom")
        elseif menu then launch(name) end
    end
    return nil
end

return {cases = cases, run = run}
