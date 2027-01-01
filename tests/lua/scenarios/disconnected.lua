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

local function map_handoff(scenario)
    local manual_source = scenario:sub(1, #"manual-") == "manual-"
    local rejected = scenario:sub(-#"invalid") == "invalid"
    local keep = scenario == "npc-map-keep"
    assert(host.connected())
    click("worldmap_smallmap")
    local map = host.control("worldmap_largemap")
    local toggle = host.control("worldmap_connect")
    local remote = host.control("linksscreen_link 0")
    local world = host.record()
    if manual_source then click("worldmap_connect")
    else host.tick(1) end

    local diagnostic = host.diagnostic()
    if rejected then
        assert(host.contains(diagnostic, "Invalid disconnect map handoff") and host.modal(), diagnostic)
        assert(host.connected() and host.record() == world and not host.exists(ok),
               "Rejected map handoff published a disconnect")
        assert(host.control("worldmap_largemap") == map and host.control("worldmap_connect") == toggle
               and host.control("linksscreen_link 0") == remote and host.caption("worldmap_connect") == "Disconnect",
               "Rejected map handoff changed source controls")
        return nil
    end

    assert(diagnostic == "" and not host.connected() and host.exists(ok), diagnostic)
    if keep then
        assert(host.control("worldmap_largemap") == map and host.control("worldmap_connect") == toggle,
               "Disconnect replaced the retained map controls")
        assert(host.caption("worldmap_connect") == "Connect" and not host.exists("worldmap_smallmap"))
        click("worldmap_close")
    else
        assert(not host.exists("worldmap_largemap") and host.exists("worldmap_smallmap"))
        host.activate_retired(map)
        host.activate_retired(toggle)
        assert(not host.connected() and host.exists(ok))
    end
    click(ok)
    assert(host.exists("linksscreen_link 0") and host.exists("worldmap_smallmap") and not host.modal())
    return nil
end

local function acknowledgement_map(scenario)
    click("worldmap_smallmap")
    click("worldmap_zoomin")
    local map = host.control("worldmap_largemap")
    local toggle = host.control("worldmap_connect")
    click("worldmap_connect")
    assert(not host.connected() and host.exists(ok))
    local full_caption = "Connection terminated by Gateway"
    host.tick(1000)
    host.silent()
    local world, notice = host.record(), host.control(ok)
    local caption = host.caption(message)
    assert(caption ~= "" and caption ~= full_caption)
    if scenario == "ack-map-links-conflict" then host.add_control("linksscreen_subtitle") end
    host.key("Return", false)
    local diagnostic = host.diagnostic()
    assert(host.control("worldmap_largemap") == map and host.control("worldmap_connect") == toggle
           and not host.exists("worldmap_smallmap") and host.silent(), "Acknowledgement changed the expanded map")
    assert(host.record() == world)
    if scenario == "ack-map-keep" then
        assert(not host.exists(ok) and host.exists("linksscreen_link 0") and diagnostic == "" and not host.modal(),
               diagnostic)
        local link = host.control("linksscreen_link 0")
        host.activate_retired(notice)
        click("worldmap_close")
        assert(host.exists("worldmap_smallmap") and host.control("linksscreen_link 0") == link)
    else
        local expected = scenario == "ack-map-invalid" and "Invalid gateway notice map handoff"
                         or "List heading already registered"
        assert(host.contains(diagnostic, expected) and host.modal(), diagnostic)
        assert(host.control(ok) == notice and not host.exists("linksscreen_link 0"))
        assert(host.caption(message) == caption, "Rejected acknowledgement changed the current caption")
        host.tick(1000)
        assert(host.caption(message) == full_caption, "Rejected acknowledgement restarted the notice reveal")
    end
    return nil
end

local function layers(variant)
    host.select_manifest("map-handoff-disconnect-reload", variant)
    host.key("Shift+Alt+F5", false)
    local error = host.diagnostic()
    assert(error == "" and not host.modal(), error)
end

local function acknowledgement_reload()
    click("worldmap_smallmap")
    click("worldmap_connect")
    assert(not host.connected() and host.exists(ok))
    local disconnected = host.record()
    layers("acknowledgement")
    host.key("Return", false)
    assert(host.caption("messagescreen_subtitle") == "Reloaded Gateway dialog")
    assert(host.exists("worldmap_smallmap") and not host.exists("linksscreen_link 0"))

    click("worldmap_smallmap")
    local map = host.control("worldmap_largemap")
    host.key("Return", false)
    assert(host.control("worldmap_largemap") == map)
    assert(host.caption("linksscreen_subtitle") == "Reloaded saved Links")
    assert(host.record() == disconnected, "Gateway acknowledgement changed the live world")

    layers("original")
    click("worldmap_close")
    assert(host.exists("worldmap_smallmap") and host.caption("linksscreen_subtitle") == "Reloaded saved Links")
    click("linksscreen_link 0")
    assert(not host.modal() and host.exists("dialler.number"), host.diagnostic())
    return nil
end

local function policy_reload(variant)
    click("worldmap_smallmap")
    local map = host.control("worldmap_largemap")
    local remote = host.control("linksscreen_link 0")
    local connected = host.record()
    layers(variant)
    click("worldmap_connect")
    local error = host.diagnostic()
    if variant == "invalid" then
        assert(host.modal() and host.contains(error, "Invalid disconnect map handoff"), error)
        assert(host.connected() and host.record() == connected)
        assert(host.control("worldmap_largemap") == map and host.control("linksscreen_link 0") == remote)
        return nil
    end

    assert(error == "", error)
    assert(not host.connected(), "Reloaded map action did not disconnect")
    assert(host.exists("worldmap_smallmap") and not host.exists("worldmap_largemap"))
    assert(host.caption("dialogscreen_subtitle") == "Reloaded disconnect notice")

    local disconnected = host.record()
    layers("original")
    assert(host.caption("dialogscreen_subtitle") == "Reloaded disconnect notice")
    click("okbutton 0 0 127.0.0.1")
    assert(host.exists("linksscreen_link 0") and host.record() == disconnected)
    return nil
end

local function run(scenario)
    if scenario == "policy-reload-acknowledgement" then
        return acknowledgement_reload()
    elseif scenario:sub(1, #"policy-reload-") == "policy-reload-" then
        return policy_reload(scenario:sub(#"policy-reload-" + 1))
    elseif scenario:sub(1, #"ack-map-") == "ack-map-" then
        return acknowledgement_map(scenario)
    elseif host.contains(scenario, "-map-") then
        return map_handoff(scenario)
    elseif scenario == "routed" then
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
