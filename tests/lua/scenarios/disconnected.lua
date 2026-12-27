-- SPDX-License-Identifier: GPL-3.0-or-later
local message = "disconnectedscreen_message"
local lost = "disconnectedscreen_loginslost"
local ok = "disconnectedscreen_click 0 127.0.0.1"

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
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

local function preview(world, line)
    local old = host.control(ok)
    local progress = host.caption(lost)
    reload("invalid")
    assert(host.control(ok) == old and host.caption(lost) == progress and host.record() == world)

    reload("replacement")
    assert(not host.exists(ok) and host.caption("changed-list") == line)
    host.activate_retired(old)
    host.advance(1)
    click("hold")
    assert(host.exists("hold") and not host.exists("linksscreen_link 0") and host.record() == world)
    reload("original")
    assert(host.control(ok) ~= old and not host.exists("hold"))
end

local function manual(early)
    assert(not host.exists(lost))
    assert(host.tooltip(ok) == "Click to close this screen")
    if early then
        host.key("Return", true)
        assert(host.exists(ok))
        host.key("Return", false)
        return
    end
    local elapsed = 63
    if not host.running() then
        host.key("Return", false)
        assert(host.exists(ok))
        elapsed = elapsed + 1
    end
    host.tick(2000 - elapsed)
    assert(host.caption(message) == "Connection terminated by Gateway")
    host.tick(7000)
    if not host.running() then assert(not host.animating()) end
    if host.exists("worldmap_largemap") then click("worldmap_close") end
    click(ok)
end

local function revoked(scenario, world)
    local remote = scenario ~= "lost"
    local line = remote and "    - Trace target\n" or "    - Zulu café\n"
    if remote then
        assert(host.caption(lost) == "" and host.caption(message) == "")
        host.advance(900)
        assert(host.caption(lost) ~= "" and host.caption(message) ~= "")
    end
    if scenario ~= "remote" then preview(world, line) end
    if remote then
        assert(host.caption(lost) ~= "" and host.caption(message) ~= "")
        host.advance(1101)
    end
    local source = remote and "remote host" or "Gateway"
    assert(host.caption(message) == "Connection terminated by " .. source)
    assert(host.caption(lost) == "Your username and password was revoked on these systems:\n\n" .. line)

    host.key("Return", false)
    assert(host.exists(ok))
    local retired = host.control(ok)
    click(ok)
    local links = host.control("linksscreen_link 0")
    host.activate_retired(retired)
    host.advance(1)
    assert(host.control("linksscreen_link 0") == links and host.record() == world)
end

local function run(scenario)
    if scenario == "routed" then
        local world = host.record()
        assert(host.caption("dialogscreen_subtitle") == "Log on complete", host.diagnostic())
        click("okbutton 0 0 127.0.0.1")
        assert(host.record() == world)
    elseif scenario == "manual" or scenario == "early" then
        manual(scenario == "early")
    else
        revoked(scenario, host.record())
    end
    assert(not host.exists(lost) and not host.exists(message) and not host.exists(ok))
    assert(not host.exists("worldmap_largemap") and host.exists("linksscreen_link 0"))
    local error = host.diagnostic()
    assert(not host.modal() and error == "", error)
    return nil
end

return { run = run }
