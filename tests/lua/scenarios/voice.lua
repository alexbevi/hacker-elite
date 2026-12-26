-- SPDX-License-Identifier: GPL-3.0-or-later
local access = "voicescreen_access"
local granted = "Access granted"
local titles = {mainframe = "Fixture Company", ["lan-main-server"] = "Main Server"}

local function load_sample(bank)
    host.speed(1)
    local suffix = " " .. host.launch("Voice_Analyser", 10)
    host.click("hud_memory")
    host.frames(6)
    host.click("analyser_title" .. suffix)
    local slot = host.memory_slot("10.20.30.42" .. (bank and " ignored suffix" or " sample"))
    assert(slot >= 0 and slot < 48, "Voice sample not visible")
    host.click("memory_block " .. slot)
    for _ = 1, 500 do
        if host.ready() then break end
        host.frames(1)
    end
    assert(host.ready(), "Sample did not load")
    host.click("memory_title")
    host.frames(12)
    return suffix
end

local function reload(manifest)
    host.point_at(host.exists("voicescreen_maintitle") and "voicescreen_maintitle" or "recording")
    host.manifest(manifest)
    host.key("F5", false)
end

local function replace_playing()
    local old, world, deadline = host.control(access), host.record(), host.deadline()
    reload("broken")
    local broken = host.diagnostic()
    assert(host.modal() and host.contains(broken, "absent.tif"), broken)
    assert(host.control(access) == old and not host.exists("trial") and not host.exists("trial_match"))
    host.dismiss()
    reload("no-plot")
    local missing = host.diagnostic()
    assert(host.modal() and host.contains(missing, "Missing Voice Analysis sample plot"), missing)
    assert(host.control(access) == old and not host.exists("recording") and not host.exists("match"))
    assert(host.deadline() == deadline and host.record() == world)
    host.dismiss()
    reload("routing")
    assert(not host.modal() and not host.exists(access), host.diagnostic())
    assert(host.bounds("recording", "x") == 60 and host.bounds("recording", "w") == 240)
    assert(host.rgb(62, 202) == 0x201040 and host.rgb(60, 211) == 0xe39c42,
        "Replacement waveform lost its background or frame color")
    assert(host.caption("match") == "Access denied")
    assert(host.playing() and host.deadline() == deadline and host.record() == world)
    local wave = host.control("recording")
    host.click("recording")
    assert(host.control("recording") == wave and not host.authorized() and host.level() == 10)
end

local function return_from_replacement()
    assert(host.caption("match") == granted)
    reload("original")
    assert(not host.exists("match") and host.caption(access) == granted, host.diagnostic())
    local world = host.record()
    reload("routing")
    local match = host.control("match")
    host.click("match")
    assert(host.control("match") == match and not host.authorized() and host.level() == 10)
    reload("bad-source")
    assert(host.modal() and host.contains(host.diagnostic(), "Voice cannot request"))
    host.dismiss()
    assert(host.control("match") == match and host.caption("match") == granted and host.record() == world)
    host.click("recording")
end

local function run(site, custom, retained)
    local bank = site == "bank"
    local suffix = load_sample(bank)
    host.challenge()
    if titles[site] then assert(host.caption("voicescreen_maintitle") == titles[site]) end
    host.click("analyser_play" .. suffix)
    if bank and custom then replace_playing() end
    if retained then host.hop(19) end
    for _ = 1, 1000 do
        if not host.playing() then break end
        host.wait_frame()
    end
    assert(host.played() and not host.authorized(), "Playback did not finish on the current child")
    if bank and custom then
        return_from_replacement()
    else
        assert(host.caption(access) == granted)
        if retained then
            local before = host.control(access)
            host.hop(18)
            assert(host.control(access) == before and host.caption(access) == granted)
        end
        host.click(access)
    end
    if retained then
        host.click("analyser_close" .. suffix)
    elseif not bank then
        host.frames(10)
        host.speed(0)
    end
    local expected = custom and (bank and 7 or 2) or 1
    assert(host.exists("highsecurity_proceed") and host.level() == expected and not host.authorized())
    return nil
end

return {run = run}
