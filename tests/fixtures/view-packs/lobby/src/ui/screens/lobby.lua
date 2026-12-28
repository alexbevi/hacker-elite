-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
    host.message("prompt", "hacker-elite:login.new-user.label")
    host.reveal("prompt", 5, 1)
    return "ready"
end

local function compose(reference)
    local exit = reference and "exitgame" or "dismiss"
    for i, id in ipairs({"newgame", "archive", "options", exit}) do
        local y = i * 50
        host.area(id, "button", "", 60, y, 32, 32)
        host.area(id .. "_text", "button", "", 98, y, 100, 20)
    end
    host.image("newgame", "mainmenu/options.tif", "", "")
    for i, id in ipairs({"userid_name", "userid_code", "userid_proceed"}) do
        host.area(id, "button", "", 220, 30 + 40 * i, 180, 22)
        host.fill(id, "PasswordBoxBackground", "DefaultText", 0, false)
    end
    host.bind_profile("archive", "archive", 5)
    host.bind_profile("archive_text", "blocked", 5)
    host.area("unsafe", "button", "", 60, 450, 100, 20)
    host.bind_profile("unsafe", "unsafe", 255)
    host.area("rollback", "button", "", 60, 500, 100, 20)
    host.bind_profile("rollback", "rollback", 255)
    host.area("short", "button", "", 60, 550, 100, 20)
    host.bind_profile("short", "short", 5)
    host.bind("newgame", "preferences")
    host.bind("newgame_text", "preferences")
    host.bind("userid_proceed", "signup")
    host.bind("options", "invalid")
    host.bind("options_text", "invalid")
    host.area("extra", "button", "", 60, 300, 100, 20)
    host.bind("extra", "ignore")
    host.area("broken", "button", "", 60, 350, 100, 20)
    host.bind("broken", "twice")
    host.bind(exit, "blocked")
    host.bind(exit .. "_text", "preferences")
    host.area("leave", "button", "", 60, 400, 100, 20)
    host.bind("leave", "quit")
    host.area("briefing", "button", "", 260, 350, 120, 20)
    host.bind("briefing", "briefing")
    host.area("blocked_briefing", "button", "", 260, 400, 120, 20)
    host.bind("blocked_briefing", "blocked_briefing")
    host.area("prompt", "passive", "", 220, 10, 200, 30)
    host.text("prompt", "prompt", "small", "start", "DefaultText", 0, 10, 15)
    host.roster("hacker-elite:login.roster.agent-tooltip", 600, 250, 210, 20, 35, "choose", 100)
    return ""
end

local function handle(state, action, row, available, extra)
    assert(state == "ready" and extra == nil)
    if available ~= nil then
        assert(type(available) == "boolean" and type(row) == "boolean")
        if action == "check" then
            if row then host.dialog("reject", "hacker-elite:login.new-user.label", "hacker-elite:login.retire.impossible") end
        else
            assert(action == "unsafe" or action == "rollback" or action == "short")
            host.dialog("confirm", "hacker-elite:login.retire.title", "hacker-elite:login.retire.confirm")
            if action == "rollback" then return "changed" end
        end
    elseif row then
        assert(action == "profile" and type(row) == "number")
        if row == 1 then host.command("fill", "MASK") end
        if row == 3 then host.command("restore", "") end
    elseif action == "settings" then
        host.command("options", "")
    elseif action == "signup" then
        host.command("new-user", "")
    elseif action == "quit" then
        host.command("exit", "")
    elseif action == "briefing" then
        host.command("open", "briefing")
    elseif action == "blocked_briefing" then
        host.command("open", "blocked-briefing")
    elseif action == "invalid" then
        host.command("unknown", "clear-tooltip")
    elseif action == "twice" then
        host.command("options", "clear-tooltip")
        host.command("restore", "")
    else
        assert(action == "ignore")
    end
    return state
end

return {open = open, compose = compose, handle = handle}
