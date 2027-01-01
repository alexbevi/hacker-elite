-- SPDX-License-Identifier: GPL-3.0-or-later
local relay, phone = "10.20.30.40", "10.20.30.41"
local title, subtitle, transcript = "voicescreen_maintitle", "voicescreen_subtitle", "voicescreen_text"
local ring, pickup = "sounds/ringout.wav", "sounds/phonepickup.wav"

local function cases()
    host.scenario("default", "ringback", "original")
    for _, name in ipairs({"custom", "text", "bad-text", "error"}) do
        host.scenario(name, name, "")
    end
    host.scenario("routed", "ringback", "routing")
    host.scenario("timed-form", "ringback", "timed-form")
    host.scenario("invalid", "ringback", "bad-source")
    host.scenario("cross-site", "ringback", "cross-site")
    host.scenario("frontend-wake", "phone-wake", "original")
    host.scenario("caption-cues", "caption-cues", "")
    return nil
end

local function policy()
    for _, status in ipairs({-2147483648, -1, 0, 1, 2, 3, 4, 2147483647}) do
        assert(host.answer(status, "default") == (status == 0))
        assert(host.answer(status, "custom") == (status ~= 0))
    end
    assert(host.answer(3, "fresh") and host.answer(3, "fresh"))
    return nil
end

local function headings()
    assert(host.caption(title) == "Fixture Company" and host.caption(subtitle) == phone)
end

local function layout()
    headings()
    assert(host.count() == 3)
    assert(host.bounds(title, 80, 60, 350, 25) and host.bounds(subtitle, 80, 80, 350, 20))
    assert(host.bounds(transcript, 40, 140, 300, 250))
end

local function observe(now)
    host.time(now)
    host.update(0)
end

local function timeline(seed, answered, rings, speech)
    host.open(seed, answered and 0 or 3, 0.75)
    layout()
    assert(host.answered() == answered)
    host.update(0)
    assert(host.sounds() == "" and host.recording() == "absent")
    host.start()
    assert(host.wake_delay() == 1000 and not host.animating() and not host.redraw_requested())
    local now = 1000.0
    observe(now)
    assert(host.sounds() == "" and host.recording() == "other")
    assert(host.wake_delay() == 1 and not host.redraw_requested())
    local function cue(delta, sound, phase)
        now = now + delta
        observe(now)
        assert(host.sounds() == sound and host.phase() == phase, sound)
        assert(host.redraw_requested() and not host.redraw_requested())
        host.update(0)
        assert(host.sounds() == "")
    end
    local expected = " "
    for i = 1, rings do
        local last = answered and "connecting" or "hung-up"
        cue(i == 1 and 0.25 or 2501, ring, i == rings and last or "ringing")
        expected = expected .. "\nRinging..."
    end
    if answered then
        cue(2501, pickup, "speaking")
        assert(host.recording() == "speaking")
        for index, sample in ipairs(speech) do
            local phase = index == #speech and "hung-up" or "speaking"
            cue(index == 1 and 1501 or 2501, "sounds/analyser/hello2_" .. sample .. ".wav", phase)
            assert(host.recording() == phase)
        end
        expected = expected .. "\n\nConnected\nVoice channel open\n\n\nConnection lost\n(Receiver hung up)"
    else
        expected = expected .. "\n\nNo answer"
    end
    cue(2501, pickup, "complete")
    assert(host.recording() == "hung-up" and not host.animating() and host.caption(transcript) == expected)
    assert(host.wake_delay() == -1)
    observe(now + 100000)
    assert(host.sounds() == "")
    local image = answered and "answered" or "unanswered"
    host.capture(seed == 3 and image or "", transcript)
    assert(host.close(), "Call changed the world")
end

local function resume_call()
    host.open(1, 0, 0.0)
    host.start()
    host.time(100000.0)
    host.hidden_update()
    assert(host.sounds() == "" and not host.redraw_requested())
    host.update(0)
    assert(host.sounds() == ring and host.phase() == "ringing")
    local old = host.control(transcript)
    host.time(102000.0)
    assert(host.reload("text", 1))
    assert(host.control(transcript) ~= old and host.caption(transcript) == " \nCalling é..." and host.sounds() == "")
    host.capture("", transcript)
    observe(102500.0)
    assert(host.phase() == "ringing")
    observe(102500.5)
    assert(host.phase() == "connecting")
    observe(105001.5)
    assert(host.recording() == "speaking")
    local current = host.control(transcript)
    assert(not host.reload("bad-text", 2))
    assert(host.control(transcript) == current and host.recording() == "speaking")
    assert(host.caption(transcript) == " \nCalling é...\nCalling é...\n\nAnswered\nVoice channel open\n")
    assert(host.reload("", 3) and host.recording() == "speaking")
    assert(host.sounds() == ring .. " " .. pickup and host.sounds() == "")
    observe(106501.5)
    assert(host.sounds() == "sounds/analyser/hello2_0.wav")
    host.close()
end

local function retire_queued_cue()
    host.open(1, 0, 0.0)
    host.start()
    observe(1001.0)
    assert(host.caption(transcript) == " \nRinging..." and host.wake_delay() > 0)
    for index, connected in ipairs({true, false, true}) do
        host.connect(connected)
        assert(host.wake_delay() == -1 and not host.redraw_requested() and host.sounds() == "")
        observe(100000.0 * index)
        assert(host.sounds() == "" and not host.animating() and host.recording() == "absent")
    end
    host.close()
end

local function calls(name)
    if name == "bad-text" or name == "error" or name == "invalid" or name == "cross-site" or name == "timed-form" then
        return nil
    end
    host.connect(true)
    if name == "default" then
        local four, three = {0, 2, 1, 0}, {2, 1, 0}
        for _, case in ipairs({{1, 2, four}, {3, 4, three}, {5, 3, four}, {7, 2, three}, {9, 4, four}, {11, 3, three}}) do
            timeline(case[1], true, case[2], case[3])
            timeline(case[1], false, case[2] + 4)
        end
        resume_call()
        retire_queued_cue()
    elseif name == "routed" then
        host.open(1, 0, 0.0)
        host.start()
        assert(host.reload("", 1000) and host.bounds("marker", 10, 110, 80, 20))
        host.time(104.0)
        host.update(1199)
        assert(host.phase() == "ringing" and host.sounds() == "")
        host.time(105.0)
        host.update(1200)
        assert(host.bounds("marker", 60, 110, 80, 20))
        assert(host.caption("short_call") == "\nRinging..." and host.phase() == "connecting")
        assert(host.sounds() == ring)
        assert(host.recording() == "other")
        local deadline = host.wake_delay()
        local previous = host.control("short_call")
        assert(host.reload("phone-phase-edit", 1200))
        local accepted = host.control("short_call")
        assert(accepted ~= previous and host.phase() == "connecting" and host.recording() == "speaking")
        assert(not host.reload("phone-phase-invalid", 1200))
        assert(host.control("short_call") == accepted and host.recording() == "speaking")
        assert(host.wake_delay() == deadline and host.sounds() == "" and host.caption("short_call") == "\nRinging...")
        assert(host.reload("bad-timing", 1200))
        host.time(310.0)
        host.update(1500)
        assert(host.modal() and not host.animating() and host.sounds() == "")
        assert(host.wake_delay() == -1 and host.redraw_requested() and not host.redraw_requested())
        assert(host.caption("short_call") == "\nRinging..." and host.phase() == "connecting")
        assert(host.close())
    else
        host.open(1, 0, 0.0)
        host.start()
        assert(host.answered() == (name == "text"))
        observe(1001.0)
        assert(host.caption(transcript) == (name == "text" and " \nCalling é..." or " \nRinging..."))
        host.capture(name .. "-ringing", transcript)
        assert(host.close())
    end
    host.connect(false)
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
    host.sound_events("")
end

local function dial()
    for _ = 1, 18 do
        if not host.exists("dialler.number") then break end
        host.advance(110)
        host.sound_events("")
    end
end

local function capture(name)
    headings()
    assert(host.pixels(80, 60, 350, 25, "MenuText") > 0)
    assert(host.pixels(80, 80, 350, 20, "DefaultText") > 0)
    host.capture(name)
end

local function reload(manifest)
    host.manifest(manifest)
    host.key("F5", false)
end

local function replace()
    local call, world = host.control(transcript), host.record()
    for _, failure in ipairs({{"replacement", "Changed caption timing"}, {"routing", "Changed caption timing"},
                              {"bad-source", "Timed form requires the voice-phone snapshot"}}) do
        reload(failure[1])
        assert(host.modal() and host.contains(host.diagnostic(), failure[2]), failure[1])
        assert(host.control(transcript) == call and not host.exists("short_call"))
        host.dismiss()
    end
    reload("original")
    assert(not host.modal() and host.control(transcript) ~= call and host.caption(transcript) == " ")
    assert(host.record() == world)
end

local function bounced()
    click("worldmap_smallmap")
    host.advance(1000)
    click("worldmap " .. relay)
    click("worldmap " .. phone)
    click("worldmap_connect")
    dial()
    assert(host.connected() and host.route() == "127.0.0.1 " .. relay .. " " .. phone)
    assert(host.last_log(relay, 5, "", phone) and host.last_log(phone, 2, relay, ""))
    capture("default-map-desktop")
end

local function idle_call()
    host.pause()
    host.tick(1000)
    assert(not host.redraw_on_timeout() and not host.redraw_requested())
    local delay = host.wake_delay()
    assert(delay >= 1 and delay <= 1000)
    assert(host.caption(transcript) == " ")
    host.wait(delay + 1)
    host.tick(1)
    assert(host.redraw_requested() and not host.redraw_requested())
    assert(host.caption(transcript) == " \nRinging..." and host.sound_events(ring) == "play")
    assert(host.sound_events(ring) == "")

    host.wait(host.wake_delay() + 1)
    host.tick(1)
    assert(host.caption(transcript) == " \nRinging...\nRinging...")
    host.mouse("worldmap_connect", true)
    host.mouse("worldmap_connect", false)
    assert(not host.connected() and not host.exists(transcript) and host.sound_events(ring) == "")
end

local function registered_status()
    click("linksscreen_link " .. host.link(relay))
    dial()
    local id = "fixture_status"
    assert(host.connected() and not host.authorized() and host.caption(id) == "Checking status")
    local before = host.record()
    local delay = host.wake_delay()
    assert(delay > 0 and delay <= 100)
    host.wait(delay + 1)
    host.tick(1)
    assert(host.caption(id) == "Status ready" and host.wake_delay() == -1 and host.redraw_requested())
    assert(host.record() == before)
    click("worldmap_connect")
    assert(not host.connected() and not host.exists(id))
end

local function desktop(name)
    click("okbutton 0 0 127.0.0.1")
    host.advance(1100)
    if name == "timed-form" then
        registered_status()
        return nil
    end
    local before = host.logs(phone)
    local link = "linksscreen_link " .. host.link(phone)
    local control, route = host.control(link), host.route()
    click(link)
    dial()
    if name == "bad-text" or name == "error" or name == "invalid" or name == "cross-site" then
        assert(host.modal() and not host.connected() and host.logs(phone) == before)
        assert(host.control(link) == control and host.route() == route)
        assert(not host.exists(title) and not host.exists("short_call"))
        if name == "invalid" then assert(host.contains(host.diagnostic(), "Timed form requires a registered view")) end
        if name == "cross-site" then
            assert(host.contains(host.diagnostic(), "Unsupported connection landing for phone"), host.diagnostic())
        end
        return nil
    end
    assert(host.connected() and not host.authorized() and host.log_count(phone) > 0)
    if name == "routed" then
        assert(host.exists("short_call") and not host.exists(title))
        local world = host.record()
        for _, manifest in ipairs({"replacement", "routing"}) do
            local old = host.control("short_call")
            reload(manifest)
            assert(not host.modal() and host.control("short_call") ~= old, host.diagnostic())
            assert(host.record() == world and not host.exists(title))
        end
    else
        assert(host.caption(transcript) == " ")
        capture(name .. "-desktop")
        if name == "default" then replace() end
    end
    click("worldmap_connect")
    assert(not host.connected() and not host.exists(title) and not host.exists("short_call"))
    if name == "default" then
        bounced()
        idle_call()
    end
    return nil
end

local function frontend_wake()
    click("okbutton 0 0 127.0.0.1")
    host.advance(1100)
    click("linksscreen_link " .. host.phone_link())
    dial()
    local delay = host.remote_delay()
    assert(delay > 16 and host.wait_timeout(2) == 3)
    host.wait(delay + 1)
    assert(host.caption(transcript) == " ")
    assert(host.remote_delay() == 1 and host.wait_timeout(3) == 1)
    host.update_frontend()
    assert(host.caption(transcript) == " \nRinging...")
    click("worldmap_connect")
    assert(host.remote_delay() == -1 and host.wait_timeout(2) == 7)
    assert(not host.exists(transcript) and not host.redraw_requested())
    return nil
end

return {cases = cases, policy = policy, calls = calls, desktop = desktop, frontend_wake = frontend_wake}
