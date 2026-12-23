-- SPDX-License-Identifier: GPL-3.0-or-later
local title = "hacker-elite:remote.help.gateways.title"

local function open()
    assert(not host.text and not host.command and not host.allowed)
    return "guide"
end

local function handle(state, event)
    assert(not host.text and not host.allowed)
    if event == "forge" then
        host.command("document.mail", "connections.introduction")
        return state
    end
    if event == "abort" then
        host.command("document.mail", "getting-started.tools")
        error("rejected after staging")
    end
    if event == "escape" then
        host.command("close", "")
        return state
    end
    return event
end

local function compose(state)
    assert(not host.command)
    if state == "guide" then
        local actions = {"read", "broken", "forge", "abort"}
        for i, action in ipairs(actions) do
            host.text("guide." .. action, title, "button", 155, 100 + i * 35, 310, 25, action, "")
        end
        return "root"
    end
    if state == "broken" then
        host.region("partial", 100, 120, 40, 20, "", "")
        host.text("partial", title, "title", 100, 150, 350, 25, "", "")
    end
    assert(state == "read")
    host.text("guide.article", "hacker-elite:remote.help.gateways.purpose.body", "body",
        65, 145, 400, 245, "", "")
    host.reveal(40)
    return "document"
end

return { open = open, handle = handle, compose = compose }
