-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("about", "hacker-elite:public-server-about", "")
    host.test("menu", "hacker-elite:public-server-menu", "")
    return nil
end

local function check_actions(name)
    local page = host.open()
    local function check(action, running, onboarding, destination)
        assert(host.flags(page, action, running, onboarding) == page)
        if destination then
            assert(host.command() == "open" and host.argument() == destination)
        else
            assert(host.command() == "")
        end
    end
    for _, onboarding in ipairs({true, false}) do
        if name == "about" then
            check("return", true, onboarding, "public-server.menu")
            check("return", false, onboarding)
            check("ok", false, onboarding, "public-server.menu")
        else
            check("return", true, onboarding)
            check("about", false, onboarding, "public-server.about")
            check("register", true, onboarding, "public-server.membership")
        end
        check("back", true, onboarding, onboarding and "login" or nil)
        check("escape", true, onboarding)
    end
    return nil
end

return {
    cases = cases,
    about = function() return check_actions("about") end,
    menu = function() return check_actions("menu") end,
}
