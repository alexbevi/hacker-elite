-- SPDX-License-Identifier: GPL-3.0-or-later
local welcome = (...).welcome
local server = "hacker-elite:public-server."
local about = server .. "about."

local function compose(page, address, first, count, selected, changed, onboarding)
    welcome.draw(address, {
        prefix = "publicserver_",
        title = server .. "title",
        subtitle = about .. "subtitle",
        body = about .. "body",
    }, {
        id = "publicserver_ok",
        label = about .. "ok",
        tooltip = about .. "ok-tooltip",
        width = 40,
        action = "ok",
    })
    if onboarding then
        host.text("onboarding_return", "hacker-elite:onboarding.return.label", "button",
                  864, 10, 150, 20, "back", "hacker-elite:onboarding.return.tooltip")
    end
    return "form"
end

local function handle(page, action, running, onboarding)
    if action == "ok" or (action == "return" and running) then
        host.command("open", "public-server.menu")
    elseif action == "back" and onboarding then
        host.command("open", "login")
    end
    return page
end

return {
    open = function() return "about" end,
    compose = compose,
    handle = handle,
}
