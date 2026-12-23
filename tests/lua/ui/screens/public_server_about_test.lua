-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("about", "hacker-elite:public-server-about", "")
    return nil
end

local function about()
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
        check("return", true, onboarding, "public-server.menu")
        check("return", false, onboarding)
        check("ok", false, onboarding, "public-server.menu")
        check("back", true, onboarding, onboarding and "login" or nil)
        check("escape", true, onboarding)
    end
    return nil
end

return { cases = cases, about = about }
