-- SPDX-License-Identifier: GPL-3.0-or-later
local login = "okbutton 0 0 127.0.0.1"
local started = "okbutton 7 0 127.0.0.1"
local yes = "runtutorial 43 0 127.0.0.1"
local no = "dontruntutorial 0 0 127.0.0.1"
local title, subtitle = "dialogscreen_maintitle", "dialogscreen_subtitle"
local text, body = "text2 0 0", "caption 0 0"
local links = "linksscreen_link 0"

local function cases()
    for _, name in ipairs({"login", "tutorial", "skip", "conflict"}) do
        host.scenario(name, "en", "", "", "", 12345, false)
    end
    for _, name in ipairs({"custom", "bad-setup", "bad-tip"}) do
        host.scenario(name, "en", "desktop-" .. name, "", "", 12345, false)
    end
    host.scenario("preview", "en", "", "", "prompt", 12345, false)
    for _, name in ipairs({"dialog-redirect", "dialog-missing", "dialog-unavailable"}) do
        host.scenario(name, "en", name, "", "", 12345, false)
    end
    host.scenario("policy-retry", "en", "gateway-policy-retry", "", "", 12345, false)
    host.scenario("policy-foreign", "en", "gateway-policy-foreign", "gateway-policy-unrelated", "", 12345, false)
    host.scenario("policy-forbidden-task", "en", "gateway-policy-forbidden-task", "", "", 12345, false)
    for _, name in ipairs({"open-redirect", "open-public-server", "open-unavailable", "open-unregistered"}) do
        host.scenario(name, "en", name, "", "", 12345, false)
    end
    for _, name in ipairs({"tutorial-skip", "tutorial-rejected", "tutorial-task-rejected"}) do
        host.scenario(name, "en", name, "", "", 12345, false)
    end
    for _, name in ipairs({
        "links-map-keep", "tutorial-map-keep", "tutorial-map-invalid",
        "links-selected-map-keep", "tutorial-selected-map-keep", "tutorial-selected-map-invalid",
    }) do
        host.scenario(name, "en", name, "", "", 12345, false)
    end
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function expand_map()
    click("worldmap_smallmap")
    assert(host.exists("worldmap_largemap") and not host.exists("worldmap_smallmap"))
    return host.control("worldmap_largemap")
end

local function failed_setup(name)
    local previous = host.control(started)
    local foreign
    if name == "conflict" then
        host.reserve(body)
        foreign = host.control(body)
    end
    click(started)
    assert(host.modal() and host.diagnostic() ~= "")
    assert(host.control(started) == previous and not host.exists(no))
    if foreign then assert(host.control(body) == foreign) end
    host.dismiss()
    if foreign then host.release(body) end
    click(started)
    if foreign then
        assert(not host.modal() and host.exists(yes) and not host.exists(started))
    else
        assert(host.modal() and host.diagnostic() ~= "")
        assert(host.control(started) == previous and not host.exists(yes))
    end
end

local function reload(name)
    host.manifest(name)
    host.key("F5", false)
    local error = host.diagnostic()
    if name == "invalid" then
        assert(host.contains(error, "Rejected layout") and host.modal(), error)
        assert(not host.exists("partial"))
        host.dismiss()
    else
        assert(error == "", error)
    end
end

local function preview()
    local old, world = host.control(yes), host.record()
    reload("invalid")
    assert(host.control(yes) == old)
    reload("replacement")
    assert(host.exists("more") and not host.exists(yes))
    host.activate_retired(old)
    host.tick(1)
    assert(host.fact("tasks") == 0 and host.record() == world)
    click("more")
    assert(host.exists("finish") and not host.exists("more"))
    local finish = host.control("finish")
    reload("original")
    assert(host.control("finish") ~= finish and host.record() == world)
    click("finish")
end

local function check_dialog(name)
    local previous, expanded = host.control(started), expand_map()
    local world = host.record()

    host.activate(started)
    host.tick(1)
    assert(not host.exists(no) and not host.exists(links))
    if name == "dialog-redirect" then
        assert(host.exists(login) and not host.exists(started))
        assert(not host.exists("worldmap_largemap") and host.exists("worldmap_smallmap"))
        assert(not host.modal() and host.diagnostic() == "")
    else
        local expected = name == "dialog-missing" and "The requested view is no longer registered"
            or "cannot request a data source or parent"
        local diagnostic = host.diagnostic()
        assert(host.modal() and host.contains(diagnostic, expected), diagnostic)
        assert(host.control(started) == previous and not host.exists(login))
        assert(host.control("worldmap_largemap") == expanded and not host.exists("worldmap_smallmap"))
    end
    assert(host.record() == world and host.fact("tasks") == 0)
end

local function check_selector(name)
    local world, previous = host.record(), host.control(login)
    local retry = name == "policy-retry"
    if retry then host.reserve(body) end

    click(login)
    local diagnostic = host.diagnostic()
    assert(host.modal() and diagnostic ~= "", diagnostic)
    assert(host.control(login) == previous and not host.exists(links) and not host.exists(no))
    assert(host.record() == world and host.fact("tasks") == 0)
    if not retry then
        local expected = name == "policy-foreign" and "Gateway destination policy is unavailable"
            or "Invalid gateway destination"
        assert(host.contains(diagnostic, expected), diagnostic)
        return
    end

    host.dismiss()
    host.release(body)
    click(login)
    local retry_error = host.diagnostic()
    assert(host.exists(no) and not host.exists(login) and not host.exists(links) and retry_error == "",
        diagnostic .. " / retry: " .. retry_error)
    click(no)
    assert(host.exists(links) and not host.modal() and host.diagnostic() == "")
    assert(host.record() == world and host.fact("tasks") == 0)
end

local function check_open(name)
    if name == "open-public-server" then
        host.connect("127.0.0.1", "234.773.0.666")
    end
    local world, previous = host.record(), host.control(login)
    click(login)
    if name == "open-redirect" then
        assert(host.exists(no) and not host.exists(links) and not host.exists(login))
        click(no)
        assert(host.exists(links) and not host.modal() and host.diagnostic() == "")
    elseif name == "open-public-server" then
        assert(host.exists("publicserver_option0") and not host.exists(links) and not host.exists(login))
        assert(not host.modal() and host.diagnostic() == "")
    else
        local diagnostic = host.diagnostic()
        assert(host.modal() and diagnostic ~= "", diagnostic)
        assert(host.control(login) == previous and not host.exists(links) and not host.exists("publicserver_option0"))
    end
    assert(host.record() == world, "Gateway navigation changed the live session")
end

local function check_tutorial_policy(name)
    local previous, expanded = host.control(yes)
    if name == "tutorial-task-rejected" then
        expanded = expand_map()
    end
    local world = host.record()
    host.activate(yes)
    host.tick(1)
    assert(host.fact("tasks") == 0 and not host.exists("svb_priority 0"))
    if name == "tutorial-skip" then
        assert(host.exists(links) and not host.exists(yes))
        assert(not host.modal() and host.diagnostic() == "")
    else
        local expected = name == "tutorial-task-rejected" and "Unavailable task window presenter"
            or "The requested view is no longer registered"
        local diagnostic = host.diagnostic()
        assert(host.modal() and host.contains(diagnostic, expected), diagnostic)
        assert(host.control(yes) == previous and not host.exists(links))
        if expanded then
            assert(host.control("worldmap_largemap") == expanded and not host.exists("worldmap_smallmap"))
        end
    end
    assert(host.record() == world, "Tutorial routing changed the live session")
end

local function check_links_map(name)
    local tutorial = name:sub(1, 9) == "tutorial-"
    local source = tutorial and yes or no
    local previous, expanded = host.control(source), expand_map()
    local world = host.record()
    host.activate(source)
    host.tick(1)

    assert(host.control("worldmap_largemap") == expanded and not host.exists("worldmap_smallmap"))
    assert(host.record() == world)
    local diagnostic = host.diagnostic()
    if name:sub(-7) == "invalid" then
        assert(host.modal() and host.contains(diagnostic, "Invalid Gateway Tutorial map handoff"), diagnostic)
        assert(host.control(source) == previous and not host.exists(links))
        assert(host.fact("tasks") == 0 and not host.exists("svb_priority 0"))
        return
    end

    assert(not host.modal() and diagnostic == "" and not host.exists(source) and host.exists(links), diagnostic)
    assert(host.fact("tasks") == (tutorial and 1 or 0))
    assert(host.exists("svb_priority 0") == tutorial and host.exists("tutorial_title 1") == tutorial)
    local link = host.control(links)
    click("worldmap_close")
    assert(host.exists("worldmap_smallmap") and host.control(links) == link)
end

local function run(name)
    local disk = host.disk()
    if name:sub(1, 7) == "policy-" then
        host.set("speed", 0)
        check_selector(name)
        assert(host.disk() == disk)
        return nil
    end
    if name:sub(1, 5) == "open-" then
        host.set("speed", 0)
        check_open(name)
        assert(host.disk() == disk)
        return nil
    end
    if name ~= "login" then host.boot_desktop() end
    host.set("speed", 0)
    if name:sub(1, 7) == "dialog-" then
        check_dialog(name)
        assert(host.disk() == disk)
        return nil
    end
    if name == "login" then
        assert(host.caption(title) == "Gateway" and host.caption(subtitle) == "Log on complete")
        assert(host.caption(text) == "Welcome back to your Gateway" and not host.exists(started))
        host.capture("login")
        host.key("Return", false)
        assert(host.exists(login) and host.tooltip(login) == "Click to continue")
        click(login)
    else
        assert(host.caption(title) == " " and host.caption(subtitle) == " ")
        if name == "custom" then
            assert(host.same_gameplay() and host.caption(text) == "Écran du Gateway e\u{301}")
            host.capture("custom")
        else
            assert(host.caption(text) == "UPLINK Operating System successfully started on Gateway")
            host.capture("started")
        end
        assert(host.tooltip(started) == "Click to continue")
        if name == "bad-setup" or name == "bad-tip" or name == "conflict" then
            failed_setup(name)
            assert(host.disk() == disk)
            return nil
        end
        click(started)
        assert(host.caption(title) == "Gateway" and host.caption(subtitle) == "Set up complete")
        assert(host.contains(host.caption(body), "WOULD YOU LIKE TO RUN THE TUTORIAL?"))
        assert(not host.exists(started) and not host.exists(text))
        assert(host.tooltip(yes) == "Run the tutorial")
        assert(host.tooltip(no) == "Skip the tutorial and return to the main screen")
        host.capture("setup")
        if host.contains(name, "-map-") then
            check_links_map(name)
            assert(host.disk() == disk)
            return nil
        elseif name:sub(1, 9) == "tutorial-" then
            check_tutorial_policy(name)
            assert(host.disk() == disk)
            return nil
        elseif name == "preview" then
            preview()
        elseif name == "tutorial" or name == "skip" then
            expand_map()
            host.activate(name == "tutorial" and yes or no)
            host.tick(1)
            assert(host.exists("worldmap_smallmap") and not host.exists("worldmap_largemap"))
        else
            click(no)
        end
    end
    assert(host.exists(links) and not host.exists(title) and not host.exists("dialogscreen"))
    local tutorial = name == "tutorial"
    assert(host.fact("tasks") == (tutorial and 1 or 0))
    assert(host.exists("svb_priority 0") == tutorial and host.exists("tutorial_title 1") == tutorial)
    assert(host.disk() == disk and host.diagnostic() == "")
    return nil
end

return { cases = cases, run = run }
