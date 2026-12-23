-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    for _, page in ipairs({"about", "menu", "membership"}) do
        host.test(page, "hacker-elite:public-server-" .. page, "")
    end
    return nil
end

local function check_actions(actions)
    local page = host.open()
    for _, onboarding in ipairs({true, false}) do
        local function check(action, running, destination, command)
            assert(host.flags(page, action, running, onboarding) == page)
            if destination then
                assert(host.command() == (command or "open") and host.argument() == destination)
            else
                assert(host.command() == "")
            end
        end
        actions(check)
        check("back", true, onboarding and "login" or nil)
        check("escape", true)
    end
    return nil
end

local function about()
    return check_actions(function(check)
        check("return", true, "public-server.menu")
        check("return", false)
        check("ok", false, "public-server.menu")
    end)
end

local function menu()
    return check_actions(function(check)
        check("return", true)
        check("about", false, "public-server.about")
        check("register", true, "public-server.membership")
    end)
end

local function membership()
    return check_actions(function(check)
        check("return", true, "publicserver_continue", "activate")
        check("return", false)
        check("cancel", false, "public-server.menu")
        check("continue", false, "public-server.registration")
    end)
end

return { cases = cases, about = about, menu = menu, membership = membership }
