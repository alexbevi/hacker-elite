-- SPDX-License-Identifier: GPL-3.0-or-later
local function screen(name, draw, destination, returnButton)
    local function compose(page, address, first, count, selected, changed, onboarding, ...)
        draw(address, onboarding, ...)
        if onboarding then
            host.text("onboarding_return", "hacker-elite:onboarding.return.label", "button",
                      864, 10, 150, 20, "back", "hacker-elite:onboarding.return.tooltip")
        end
        return "form"
    end

    local function handle(page, action, running, onboarding)
        if action == "return" and returnButton then
            if running then host.command("activate", returnButton) end
            return page
        end
        local target, command = destination(action, running, onboarding)
        if action == "back" and onboarding then target, command = "login", "open" end
        if target then host.command(command or "open", target) end
        return page
    end

    return {
        open = function() return name end,
        compose = compose,
        handle = handle,
    }
end

return { screen = screen }
