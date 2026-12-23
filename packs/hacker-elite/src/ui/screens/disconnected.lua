-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:desktop.gateway."
local notice = prefix .. "disconnected."
local duration = 2000

local function lost_logins(count)
    local systems
    for index = 1, count do
        host.string_arg("system", host.item(index))
        local line = host.format(notice .. "lost-system")
        systems = systems and host.append(systems, line) or line
    end
    if systems then
        host.text_arg("systems", systems)
    else
        host.string_arg("systems", "")
    end
    return host.format(notice .. "lost-logins")
end

local function compose(page, address, initial, count, selected, changed, remote, lost)
    host.text("disconnectedscreen_maintitle", prefix .. "blank", "title", 80, 60, 350, 25, "", "")
    host.text("disconnectedscreen_subtitle", prefix .. "blank", "subtitle", 80, 80, 350, 20, "", "")
    local body = notice .. (remote and "remote.body" or "body")
    assert(not host.empty(body), "Missing disconnection message")
    host.text("disconnectedscreen_message", body, "body", 50, 120, 400, 30, "", "")
    host.reveal(duration)
    host.text("disconnectedscreen_click 0 " .. address, prefix .. "ok", "clipped-button", 270, 380, 100, 20,
              "ok", notice .. "tooltip")
    if lost then
        host.text("disconnectedscreen_loginslost", lost_logins(count), "body", 50, 180, 400, 200, "", "")
        host.reveal(duration)
    end
    return "form"
end

local function handle(page, action, running)
    if action == "ok" or (action == "return" and running) then
        host.command("open", "gateway.links")
    end
    return page
end

return { open = function() return "disconnected" end, compose = compose, handle = handle }
