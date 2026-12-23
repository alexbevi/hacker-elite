-- SPDX-License-Identifier: GPL-3.0-or-later
local address = "128.185.0.8"
local home = "127.0.0.1"
local menu = "menuscreentext 1 4 " .. address
local ui = "hacker-elite:mission.board.ui."
local first, second = "BBmessage 0", "BBmessage 1"
local details = "bbs_details"
local example = "org.example.mission-board"

local function cases(synthetic)
    local function add(name, pack, overlay, locale)
        local reload = synthetic and (name == "locked" or name == "accept")
        host.scenario(name, locale or "en", pack or "", overlay or "", reload and "jobs" or "",
                      12345, name == "contribution")
    end
    add("default")
    add("custom", example)
    add("accept", example)
    add("accept-failure", example)
    add("access", example)
    add("fallback", example, "", "fr")
    add("translated", example, "translated")
    add("bad-entry", "", "bad-entry")
    for _, name in ipairs({"expiry", "expiry-error", "locked", "scroll", "bad-details", "rule-error", "contribution"}) do
        add(name, name)
    end
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function inspect(id)
    click(id)
    host.advance(2000)
end

local function connect()
    click("okbutton 0 0 " .. home)
    host.advance(1000)
    local index = host.link(address)
    assert(index >= 0, "Missing Internal Services")
    click("linksscreen_link " .. index)
    for _ = 1, 15 do
        if not host.exists("dialler.number") then break end
        host.advance(110)
    end
    click("useridscreen_code 0")
    host.advance(5000)
    click("useridscreen_proceed")
    host.advance(1500)
    assert(host.permitted("missions.list"), "Login did not grant board access")
end

local function enter(name, disk)
    connect()
    if name == "expiry" then host.set_offer(1, "date", host.offer_date(2)) end
    local previous, before = host.control(menu), host.record()
    click(menu)
    assert(host.record() == before and host.disk() == disk, "Entry changed the world or storage")
    if name == "bad-entry" or name == "rule-error" then
        assert(host.modal() and host.control(menu) == previous and not host.exists("bbs_date"))
        click("msgbox_close")
        if name == "rule-error" then
            click(menu)
            assert(host.modal() and host.control(menu) == previous, "Failed visibility rule fell back")
        end
        return false
    end
    assert(not host.exists(menu), "Board retained the menu")
    assert(host.bounds("bbs_date", "x") == 20 and host.bounds("bbs_subject", "w") == 532)
    assert(host.bounds("BBmessage 25", "y") == 550 and host.bounds(details, "w") == 565)
    assert(host.bounds("bbs_exit", "y") == 665)
    return true
end

local function deny()
    local speed = host.fact("speed")
    host.set("speed", 0)
    local before = host.record()
    click("bbs_accept")
    host.advance(6000)
    assert(not host.modal() and host.record() == before, "Denied admission changed the world")
    assert(host.caption(details) == host.catalog(ui .. "accept.insufficient-rating"))
    host.set("speed", speed)
end

local function contribution(disk)
    assert(host.mission_text("offer", 1, "definition") == "org.example.relay:relay")
    assert(host.contains(host.caption(first), "Recover the relay survey"))
    host.set("speed", 0)
    inspect(first)
    deny()
    host.set("rating", 2)
    host.advance(1)
    inspect(first)
    local offered, balance = host.mission("offer", 1), host.fact("balance")
    local index = host.fact("assignments") + 1
    click("bbs_accept")
    assert(host.fact("offers") == 0 and host.fact("assignments") == index)
    assert(host.mission("assigned", index) == offered and host.fact("balance") == balance)
    local accepted = host.record()
    click("bbs_accept")
    assert(host.record() == accepted, "Repeated release duplicated the assignment")
    click("bbs_exit")
    click("hud_mission 1")
    host.advance(4000)
    local destination = host.mission_text("assigned", index, "destination")
    assert(host.caption("mission_details box") ==
        "Send relay.dat to internal@Uplink.net.\n\nLinks included : \n- " .. destination .. "\n")
    assert(host.disk() == disk, "Admission saved the profile")
end

local function replace(manifest)
    host.manifest(manifest)
    host.key("F5", false)
end

local function reload(locked, expected, disk)
    if not locked then
        host.set("rating", 3)
        host.set_offer(1, "paymentStatus", 1)
        host.advance(1)
    end
    local before = host.record()
    replace("replacement")
    assert(not host.exists("bbs_exit") and host.bounds("job_0", "x") == 40)
    click("job_0")
    local take = host.control("take")
    if locked then
        assert(host.caption("brief") == "" and not host.modal())
        assert(host.contains(host.caption("job_0"), "Encrypted"), "Replacement exposed restricted text")
    else
        assert(host.caption("brief") == expected)
        click("take")
        assert(host.contains(host.diagnostic(), "rejected admission preview"))
        assert(host.modal() and host.control("take") == take and not host.exists("hud_mission 1"))
        click("msgbox_close")
    end
    replace("original")
    assert(not host.exists("take") and host.record() == before and host.disk() == disk)
    inspect(first)
end

local function briefing(name, disk)
    local locked = name == "locked"
    assert(name == "fallback" or host.contains(host.caption(first), locked and "Encrypted" or "Copy"))
    assert(host.ink(20, 50, 620, 17, locked and 40 or 200) > 8)
    if locked then assert(host.ink(20, 50, 620, 17, 100) == 0) end
    click(first)
    if name == "bad-details" then
        assert(host.modal() and host.exists("bbs_exit") and host.caption(details) == "")
        click("msgbox_close")
        click("bbs_exit")
        assert(host.exists(menu), "Failed board could not return to the menu")
        return nil
    end
    assert(host.caption(details) == "")
    host.advance(1999)
    assert(host.caption(details) ~= host.briefing(1), "Briefing finished early")
    host.advance(1)
    local expected = locked and host.catalog(ui .. "denied") or host.briefing(1)
    assert(host.caption(details) == expected)
    if host.development() then reload(locked, expected, disk) end
    if name == "custom" then host.capture("mission-board") end
    click("BBmessage 25")
    if name ~= "scroll" then assert(host.caption(details) == expected, "Empty row cleared selection") end
    assert(host.pixels(20, 570, 565, 110, "DefaultText") > 8)
    assert(host.caption(details) ~= host.mission_text("assigned", 1, "details"), "Board exposed assigned instructions")
    return expected
end

local function reopen(expired, accepted)
    local assigned, offers, balance = host.assignments(), host.board(), host.fact("balance")
    host.save()
    local saved = host.disk()
    host.reopen()
    assert(host.assignments() == assigned and host.board() == offers and host.fact("balance") == balance)
    host.connect(home, address)
    assert(host.login() and host.permitted("missions.list"))
    for _, id in ipairs({expired, accepted}) do
        assert(host.admission(id) == "invalid", "Reopening restored an unavailable offer")
    end
    assert(host.disk() == saved, "Reopening rewrote storage")
end

local function expire(failing, expected, disk)
    local expired, next_id = host.mission_id("offer", 2), host.fact("nextMissionId")
    local balance, assigned = host.fact("balance"), host.assignments()
    local count = host.fact("assignments")
    inspect(second)
    local selected, row = host.caption(details), host.control(second)
    local date = host.deadline("offer-expiry")
    host.set("speed", 0)
    local paused = host.record()
    host.clock(10000)
    host.advance(0)
    assert(host.record() == paused, "Expiry ran while paused")
    host.set("speed", 4)
    host.clock(151)
    local before = host.record()
    host.advance(0)
    if failing then
        assert(host.record() == before and host.modal() and host.diagnostic() ~= "")
        assert(host.caption(details) == selected and host.control(second) == row)
        host.dismiss()
        host.advance(1)
        assert(host.record() == before and not host.modal(), "Failed expiry retried")
        assert(host.disk() == disk)
        return
    end
    assert(host.fact("offers") == 1 and host.fact("nextMissionId") == next_id)
    local survivor = host.mission_id("offer", 1)
    assert(survivor ~= expired and host.assignments() == assigned and host.fact("balance") == balance)
    assert(host.caption(details) == "" and host.caption(second) == "")
    assert(host.deadline("offer-expiry") == date + 6, "Expiry lost the schedule phase")
    local after = host.record()
    click(second)
    click("bbs_accept")
    host.advance(1)
    assert(host.record() == after and not host.modal())
    assert(host.admission(expired) == "invalid")
    host.set("rating", 3)
    host.advance(1)
    inspect(first)
    assert(host.caption(details) == expected, "Surviving offer lost its briefing")
    click("bbs_accept")
    assert(not host.modal() and host.fact("assignments") == count + 1)
    assert(host.mission_id("assigned", count + 1) == survivor and host.fact("offers") == 0)
    assert(host.disk() == disk)
    reopen(expired, survivor)
end

local function admit(failing, disk)
    host.set("rating", 3)
    host.set_offer(1, "paymentStatus", 1)
    host.advance(1)
    local offered, before = host.mission("offer", 1), host.record()
    local balance, count = host.fact("balance"), host.fact("assignments")
    local icon = "hud_mission 1"
    if failing then host.reserve(icon) end
    click("bbs_accept")
    if failing then
        assert(host.record() == before and host.modal() and host.fact("offers") == 2 and host.exists(details),
               "Failed notification preflight committed admission or lost board")
        return
    end
    assert(not host.modal() and host.fact("assignments") == count + 1)
    assert(host.mission("assigned", count + 1) == offered and host.fact("offers") == 1)
    assert(host.fact("balance") == balance + 12 and host.caption(details) == "")
    local target = 994 - (host.fact("messages") + count) * 30
    assert(host.bounds(icon, "x") == 222)
    host.advance(1500)
    assert(host.bounds(icon, "x") == 222, "Preparation time consumed the first frame")
    host.advance(500)
    assert(host.bounds(icon, "x") == 222 + (target - 222) // 2)
    host.advance(500)
    assert(host.bounds(icon, "x") == target)
    local after = host.record()
    click("bbs_accept")
    assert(host.record() == after and host.roundtrip() == after, "Repeat or restore changed admission")
    host.capture("mission-board-accepted")
    assert(host.disk() == disk)
end

local function permissions()
    host.set("rating", 2)
    host.advance(1)
    assert(host.contains(host.caption(first), "Copy"))
    inspect(first)
    assert(host.caption(details) == host.briefing(1), "Inclusive rank boundary stayed locked")
    host.set("rating", 1)
    host.advance(1)
    assert(host.contains(host.caption(first), "Encrypted") and host.caption(details) == "",
           "Lost permission left briefing visible")
    host.advance(2000)
    assert(host.caption(details) == host.catalog(ui .. "denied"))
end

local function revoke()
    host.connect(home, "")
    local revoked = host.record()
    host.activate(first)
    host.activate("bbs_accept")
    assert(host.record() == revoked and not host.modal())
    assert(host.visibility(2) == "unavailable", "Stale principal retained board access")
end

local function remove_while_held()
    host.mouse(first, true)
    host.remove_offer(1)
    host.advance(1)
    host.mouse(first, false)
    host.advance(2000)
    assert(host.caption(details) == "", "Stale click selected a replacement")
    inspect(first)
    assert(host.caption(details) ~= "")
    host.remove_offer(1)
    host.advance(1)
    assert(host.caption(details) == "" and host.caption(first) == "")
end

local function leave()
    host.key("Escape", true)
    assert(host.exists("bbs_exit"), "Foreign Escape closed the board")
    host.set("speed", 0)
    host.key("Escape", false)
    assert(host.exists("bbs_exit"), "Paused Escape closed the board")
    host.set("speed", 1)
    click("bbs_exit")
    host.advance(1500)
    assert(host.exists(menu) and not host.exists(details))
    click(menu)
    host.key("Escape", false)
    assert(host.exists(menu) and not host.exists(details))
    assert(host.diagnostic() == "", "Unexpected board error")
end

local function run(name)
    local disk = host.disk()
    if name == "contribution" then host.set("rating", 1) end
    if not enter(name, disk) then return nil end
    local assigned = host.assignments()
    if name == "contribution" then
        contribution(disk)
        return nil
    end
    if name == "default" then
        assert(host.caption(first) == "" and host.pixels(20, 50, 620, 520, "Background") == 620 * 520)
        click(first)
        click("bbs_accept")
        assert(not host.modal())
    else
        local expected = briefing(name, disk)
        if not expected then return nil end
        if name == "expiry" or name == "expiry-error" then
            expire(name == "expiry-error", expected, disk)
            return nil
        elseif name == "access" then
            revoke()
            return nil
        elseif name == "accept" or name == "accept-failure" then
            admit(name == "accept-failure", disk)
            return nil
        elseif name == "locked" then
            permissions()
        elseif name == "scroll" then
            for _ = 1, 35 do click("scrolldown bbs_scroll") end
            assert(host.caption("BBmessage 11") ~= "" and host.caption("BBmessage 12") == "")
            inspect(first)
        elseif name == "translated" then
            assert(host.bounds("bbs_exit", "w") == 124 and string.sub(host.caption("bbs_exit"), 1, 6) == "Retour")
        end
        deny()
        if name == "custom" then remove_while_held() end
    end
    assert(host.assignments() == assigned and host.disk() == disk)
    leave()
    return nil
end

return {cases = cases, run = run}
