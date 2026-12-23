-- SPDX-License-Identifier: GPL-3.0-or-later
local home, address = "127.0.0.1", "128.185.0.8"
local label, icon = "contact_question ", "contact_questionb "
local theme = "NAME: Contact test\nAUTHOR: Tests\nCOMMENT: Visible label borders\nTextBorder 1 1 1\n"

local function cases(synthetic)
    local function add(name, pack)
        local reload = synthetic and name == "refusal"
        host.scenario(name, "en", pack or "", "", reload and "negotiator" or "", 12345, false)
    end
    for _, name in ipairs({"default", "criminal", "notification-error", "removed", "refusal",
                            "disconnect", "transcript"}) do
        add(name)
    end
    for _, name in ipairs({"custom", "entry-error", "reply-error", "provider-error",
                            "insufficient-rating", "denied", "unsupported"}) do
        add(name, name)
    end
    return nil
end

local function click(id)
    host.mouse(id, false)
end

local function ask(index)
    click(label .. index)
end

local function fixture(name)
    host.theme(theme)
    host.set("rating", name == "criminal" and 1 or 10)
    if name == "criminal" then host.convictions("Conviction\n") end
    if name == "transcript" then host.populate_hosts("222.111.98.", 160, 64, 8, "Synthetic file ") end
    local ids = name == "removed" and {3, 2} or {2, 3}
    for i, id in ipairs(ids) do
        host.add_offer(1, id, 1, -1, "hacker-elite:missions.generate", "hacker-elite:missions.theft.description.rival")
        host.set_offer(i, "payment", 101)
        host.set_offer(i, "maximum", 111)
        if name == "transcript" then host.set_offer(i, "difficulty", 6) end
    end
    host.save()
    host.reopen()
end

local function boot()
    click("okbutton 0 0 " .. home)
    host.advance(1000)
end

local function select_offer(index)
    boot()
    click("linksscreen_link " .. host.link(address))
    for _ = 1, 15 do
        if not host.exists("dialler.number") then break end
        host.advance(110)
    end
    click("useridscreen_code 0")
    host.advance(5000)
    click("useridscreen_proceed")
    host.advance(1500)
    click("menuscreentext 1 4 " .. address)
    local row = "BBmessage " .. (index - 1)
    click(row)
    host.advance(2000)
    host.set("speed", 0)
    return row
end

local function open(name, row, before)
    local original, encodes = host.control(row), host.encodes()
    click("bbs_contact")
    assert(host.encodes() == encodes, "Opening Contact encoded the session")
    if name == "insufficient-rating" or name == "denied" or name == "unsupported" or name == "entry-error" then
        assert(host.control(row) == original and host.fact("contact") == 0 and host.record() == before)
        assert(not host.exists("contact_title"))
        if name == "entry-error" or name == "unsupported" then
            assert(host.modal(), "Missing error notice")
        else
            assert(not host.modal())
            host.advance(10000)
            local reason = name == "denied" and "specific instructions" or "sufficient Uplink Rating"
            assert(host.contains(host.caption("bbs_details"), reason))
        end
        return false
    end
    assert(not host.modal() and host.caption("contact_title") == "Secure Communication Channel open")
    assert(host.fact("contact") == 2 and not host.exists("bbs_details"))
    assert(host.caption("contact_text 13") == "", "Transcript bypassed its queue")
    host.advance(0)
    host.advance(5)
    assert(host.caption("contact_text 13") == "S", "Expected five milliseconds per byte")
    for _, key in ipairs({"Escape", "Return"}) do
        host.key(key, false)
        assert(host.fact("contact") == 2 and host.exists("contact_title"), "Key left the conversation")
    end
    return true
end

local function pixels()
    local function check(active, color)
        for i = 0, 7 do
            local image, text = icon .. i, label .. i
            assert(host.caption(image) == host.caption(text), "Icon lost its matching label")
            local x, y = host.bounds(image, "x"), host.bounds(image, "y")
            assert(host.rgb(x + 1, y + 1) == (image == active and color or 0x283c50), "Icon state")
            local border = host.color(text == active and "TextBorder" or "Background")
            x, y = host.bounds(text, "x") + 4, host.bounds(text, "y")
            assert(host.rgb(x, y) == border and host.rgb(x, y + host.bounds(text, "h") - 1) == border)
        end
    end
    host.interact("reset", "")
    check()
    for _, i in ipairs({0, 7}) do
        for _, id in ipairs({icon .. i, label .. i}) do
            host.interact("hover", id)
            check(id, 0x5078a0)
            host.interact("press", id)
            check(id, 0xa03c28)
            host.interact("reset", "")
        end
    end
end

local function flush(fine)
    local lines
    for _ = 1, fine and 1000 or 100 do
        host.advance(fine and 5 or 1000)
        lines = host.lines("contact_text ", 0, 14)
    end
    return lines
end

local function reject(before)
    ask(7)
    host.advance(2000)
    assert(host.fact("contact") == 0 and not host.exists("contact_text 13") and host.exists("bbs_date"))
    assert(host.record() == before, "Refusal failed to restore opening terms")
end

local function transcript(before)
    local encodes = host.encodes()
    for i = 0, 2 do ask(i) end
    local lines = flush()
    assert(host.encodes() == encodes, "Reading replies encoded the session")
    assert(not host.contains(lines, "Secure online communication") and not host.contains(lines, "User 'Agent'"))
    local target, security
    for i = 0, 13 do
        local text = host.caption("contact_text " .. i)
        if host.contains(text, "Who is the target?") then target = i end
        if host.contains(text, "How secure is the target?") then security = i end
    end
    assert(target and security and target < security and not host.exists("contact_text 14"))
    assert(host.contains(lines, "Anonymous : We expect security to be high."))
    assert(host.contains(lines, "You may encounter Proxy servers or Firewalls."))
    reject(before)
end

local function reload(disk)
    local function replace(manifest)
        host.manifest(manifest)
        host.key("F5", false)
    end
    local epoch, staged = host.fact("contactEpoch"), host.record()
    local original, lines = host.control(label .. 6), host.lines("contact_text ", 0, 14)
    host.reserve("sign")
    replace("replacement")
    assert(host.modal() and host.control(label .. 6) == original and host.lines("contact_text ", 0, 14) == lines)
    assert(host.fact("contactEpoch") == epoch and host.record() == staged, "Failed reload replaced the conversation")
    host.release("sign")
    click("msgbox_close")
    host.diagnostic()
    replace("replacement")
    assert(not host.exists(label .. 6) and host.fact("contactEpoch") == epoch)
    assert(host.fact("contact") == 2 and host.record() == staged)
    click("retry")
    assert(host.caption("terms") == "We've already agreed on the amount." and host.record() == staged)
    local sign = host.control("sign")
    epoch = host.fact("contactEpoch")
    click("sign")
    assert(host.contains(host.diagnostic(), "rejected agreement preview"))
    assert(host.modal() and host.control("sign") == sign and not host.exists("hud_mission 1"))
    assert(host.record() == staged and host.fact("contactEpoch") == epoch, "Rejected agreement advanced the chat")
    click("msgbox_close")
    replace("original")
    assert(not host.exists("sign") and host.fact("contact") == 2)
    assert(host.fact("contactEpoch") == epoch and host.disk() == disk)
end

local function expire(disk)
    local other, assignments, balance = host.mission("offer", 1), host.assignments(), host.fact("balance")
    local now = host.fact("date")
    host.set_offer(2, "date", now - 30 * 86400 - 1)
    host.reschedule("offer-expiry", now - 1)
    host.set("speed", 1)
    host.world_update()
    host.set("speed", 0)
    assert(host.fact("contact") == 2 and host.fact("offers") == 1 and host.mission("offer", 1) == other)
    assert(host.assignments() == assignments and host.fact("balance") == balance)
    local removed = host.record()
    ask(0)
    assert(host.contains(flush(), "not available anymore") and host.record() == removed)
    ask(6)
    flush()
    assert(host.fact("contact") == 2 and host.record() == removed, "Agreement admitted an expired offer")
    reject(removed)
    assert(host.disk() == disk)
end

local function agree(name, disk)
    ask(4)
    assert(host.offer_value(1, "paymentStatus") == 1)
    if name == "notification-error" then
        local old, staged, epoch = host.control(label .. 6), host.record(), host.fact("contactEpoch")
        for _, id in ipairs({"hud_mission 1", "bbs_date"}) do
            host.reserve(id)
            ask(6)
            assert(host.modal() and host.record() == staged and host.control(label .. 6) == old)
            assert(host.fact("contactEpoch") == epoch, "Failed handoff committed agreement")
            host.release(id)
            click("msgbox_close")
        end
    end
    ask(6)
    assert(host.fact("contact") == 0 and host.exists("bbs_date") and host.exists("hud_mission 1"))
    assert(host.fact("offers") == 1 and host.mission_id("assigned", host.fact("assignments")) == 2)
    assert(host.fact("balance") == (name == "custom" and 3017 or 3055))
    local agreed = host.record()
    click("bbs_accept")
    assert(host.record() == agreed and host.disk() == disk, "Stale selection or implicit save")
    if name == "default" or name == "custom" then
        host.connect(home, "")
        host.checkpoint()
    end
end

local function run(name, synthetic)
    fixture(name)
    local disk = host.disk()
    local index = name == "removed" and 2 or 1
    local row = select_offer(index)
    local before = host.record()
    if not open(name, row, before) then return nil end
    if name == "criminal" then
        assert(not host.exists(label .. 0) and host.caption(label .. 7) == "OK, Fine")
        assert(host.contains(flush(), "cleaner criminal history"))
        reject(before)
        return nil
    end
    assert(host.bounds(label .. 5, "x") == 245 and host.bounds(label .. 5, "y") == 300)
    if synthetic and name == "default" then pixels() end
    ask(3)
    if name == "provider-error" then
        assert(host.modal() and host.fact("contact") == 0 and host.exists("bbs_date") and host.record() == before)
        return nil
    elseif name == "reply-error" then
        assert(host.modal() and host.record() == before and host.fact("contact") == 2)
        host.set_offer(1, "maximum", 0)
        click("msgbox_close")
        ask(3)
        assert(host.contains(flush(), "can't offer you any more") and host.offer_value(1, "payment") == 101)
        return nil
    end
    assert(host.offer_value(index, "payment") == (name == "custom" and 108 or 111))
    if name == "transcript" then
        transcript(before)
    elseif name == "refusal" then
        ask(4)
        if host.development() then reload(disk) end
        reject(before)
    elseif name == "disconnect" then
        ask(4)
        click("worldmap_connect")
        host.advance(5000)
        assert(host.fact("contact") == 0 and host.fact("connected") == 0 and not host.exists("contact_title"))
        assert(host.offer_value(1, "payment") == 111 and host.offer_value(1, "paymentStatus") == 1)
    else
        local lines = flush(name == "custom")
        assert(host.contains(lines, "Agent : I want more money") and host.contains(lines, "User 'Agent' has entered"))
        assert(host.contains(lines, name == "custom" and "Renégocié" or "because of your reputation"))
        if name == "removed" then
            expire(disk)
        else
            if name == "default" or name == "custom" then host.capture(name) end
            agree(name, disk)
        end
    end
    return nil
end

local function resume(name)
    host.theme(theme)
    local disk, expected = host.disk(), host.expected()
    assert(host.record() == expected and host.fact("contact") == 0, "Saved world changed or resumed its chat")
    boot()
    local speed = host.fact("speed")
    host.set("speed", 1)
    click("hud_finance")
    host.advance(6000)
    local balance = name == "custom" and 3017 or 3055
    assert(host.caption("finance_balance") == "Balance : " .. balance .. " credits")
    click("hud_mission 1")
    host.advance(6000)
    assert(host.contains(host.caption("mission_payment"), name == "custom" and "108" or "111") and not host.modal())
    host.set("speed", speed)
    assert(host.record() == expected and host.disk() == disk, "Restored presentation changed world or disk")
    return nil
end

return {cases = cases, run = run, resume = resume}
