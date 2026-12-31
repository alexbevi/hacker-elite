-- SPDX-License-Identifier: GPL-3.0-or-later
local login = {}
local prefix = "hacker-elite:login."
local submit = "submit"
local sidebar = {
    {id = "newgame", action = "register", key = "new-user", art = "newgame", offset = 95, width = 100},
    {id = "retireagent", action = "retire", profile_bytes = 255, key = "retire", art = "loadgame", offset = 68, width = 50},
    {id = "options", action = "settings", key = "options", art = "options", offset = 81, width = 80},
    {id = "exitgame", action = "quit", key = "exit", art = "exitgame", offset = 45, width = 50},
}

function login.open()
    for _, item in ipairs(sidebar) do
        host.message(item.id .. "_text", prefix .. item.key .. ".label")
    end
    host.message("usernames_title", prefix .. "roster.title")
    host.message("texthelp", prefix .. "help.body")
    host.message("heading", prefix .. "panel.heading")
    host.message("name_label", prefix .. "username.label")
    host.message("code_label", prefix .. "password.label")
    host.message("userid_proceed", prefix .. "proceed.label")
    host.message("login_int_version", prefix .. "version")
    host.reveal("texthelp", 50, 3)
    return "ready"
end

local function image(id, name)
    host.image(id, name .. ".tif", name .. "_h.tif", name .. "_c.tif")
end

local function bind(id, item)
    if item.profile_bytes then
        host.bind_profile(id, item.action, item.profile_bytes)
    else
        host.bind(id, item.action)
    end
end

local function menu(reference)
    host.area("mainmenu_background", "passive", "", 342, 75, 425, 60)
    host.image("mainmenu_background", "mainmenu/uplinklogo.tif", "", "")
    for index, item in ipairs(sidebar) do
        local y = 432 + (index - 1) * 40
        local key = prefix .. item.key
        local retire = item.action == "retire"
        local icon = key .. (retire and ".icon-tooltip" or ".tooltip")
        local label = key .. (retire and ".label-tooltip" or ".tooltip")
        host.area(item.id, "button", icon, 960, y, 32, 32)
        image(item.id, "mainmenu/" .. item.art)
        local id = item.id .. "_text"
        if reference then
            host.area(id, "button", label, 960 - item.offset, y + 5, item.width, 20)
        else
            host.area(id, "button", label, 700, y, 248, 32)
        end
        bind(item.id, item)
        bind(id, item)
        host.text(id, id, "large", "right", "TitleText", 0, 15, 0)
    end
end

local function field(id, tip, x, y, width, height, reference)
    host.area(id, "button", prefix .. tip .. ".tooltip", x, y, width, height)
    host.fill(id, "PasswordBoxBackground", "DefaultText", reference and 1 or 0, reference)
end

local function credentials(reference)
    if reference then
        host.area("userid_image", "button", "", 402, 424, 220, 120)
        host.image("userid_image", "userid.tif", "", "")
        field("userid_name", "username", 461, 479, 147, 15, true)
        field("userid_code", "password", 461, 505, 147, 15, true)
    else
        host.area("userid_image", "button", "", 362, 424, 300, 180)
        host.fill("userid_image", "Background", "TitleText", 0, false)
        field("userid_name", "username", 374, 486, 276, 18, false)
        field("userid_code", "password", 374, 530, 276, 18, false)
    end
    host.area("userid_message", "passive", "", 402, 549, 120, 15)
    if reference then
        host.area("userid_proceed", "button", prefix .. "proceed.tooltip", 542, 549, 80, 15)
        image("userid_proceed", "proceed")
    else
        field("userid_proceed", "proceed", 512, 562, 138, 28, false)
    end
end

local function instructions(reference)
    if reference then
        host.area("texthelp", "passive", "", 402, 320, 240, 80)
        host.area("usernames_title", "passive", "", 56, 432, 272, 32)
    else
        host.area("texthelp", "passive", "", 300, 220, 424, 180)
        host.area("usernames_title", "passive", "", 56, 424, 280, 40)
    end
    host.text("usernames_title", "usernames_title", "large", "start", "TitleText", 0, 21, 0)
    host.text("texthelp", "texthelp", "small", "start", "DefaultText", 10, 10, 15)
    host.roster(prefix .. "roster.agent-tooltip", 56, 480, 272, 15, 18, "select_agent", 50)
    host.roster_style("small", 10, 10, 15, "DefaultText", "Background", "TextBorder")
end

local function panel_label(id, slot, role, align, x, y, w, h)
    host.area(id, "paint", "", x, y, w, h)
    host.text(id, slot, role, align, "TitleText", 0, 0, 0)
end

function login.compose(reference)
    menu(reference)
    credentials(reference)
    host.bind("userid_proceed", submit)
    host.bind_key("Return", submit)
    host.bind_key("Keypad Enter", submit)
    instructions(reference)
    if not reference then
        panel_label("heading", "heading", "medium", "center", 374, 434, 276, 28)
        panel_label("name_label", "name_label", "small", "start", 374, 470, 276, 14)
        panel_label("code_label", "code_label", "small", "start", 374, 514, 276, 14)
        panel_label("proceed_label", "userid_proceed", "medium", "center", 518, 568, 126, 16)
    end
    host.area("login_int_version", "passive", "", 984, 753, 40, 15)
    host.text("login_int_version", "login_int_version", "small", "start", "DefaultText", 10, 10, 15)
    return ""
end

local function retire(found, available)
    local title = prefix .. "retire.title"
    if not found then
        host.dialog("reject", title, prefix .. "retire.impossible")
    elseif not available then
        host.dialog("error", "hacker-elite:ui.retirement.unavailable.title", "hacker-elite:ui.retirement.unavailable.body")
    else
        host.dialog("confirm", title, prefix .. "retire.confirm")
    end
end

function login.handle(state, action, value, available)
    if available ~= nil then
        if action == "retire" then retire(value, available) end
    elseif value then
        if action == "select_agent" then host.command("fill", "PASSWORD") end
    elseif action == submit then
        host.command("restore", "")
    elseif action == "settings" then
        host.command("options", "")
    elseif action == "register" then
        host.command("new-user", "clear-tooltip")
    elseif action == "quit" then
        host.command("exit", "")
    end
    return state
end

return login
