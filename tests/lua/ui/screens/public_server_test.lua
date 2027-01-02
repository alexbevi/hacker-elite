-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    for _, page in ipairs({"about", "menu", "membership"}) do
        host.test(page, "hacker-elite:public-server-" .. page, "")
    end
    host.test("registration", "hacker-elite:agent-registration", "")
    host.test("explanation", "hacker-elite:gateway-explanation", "")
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
        actions(check, onboarding)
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
        check("continue", false, "public-server.registration", "register")
    end)
end

local function registration()
    return check_actions(function(check, onboarding)
        check("edit", true)
        check("return", true)
        for _, running in ipairs({true, false}) do
            if onboarding then
                check("submit", running, "", "submit")
            else
                check("submit", running, "registered", "feedback")
            end
        end
    end)
end

local function explanation()
    return check_actions(function(check)
        check("return", true, "gateway_done", "activate")
        check("done", true, "gateway.connect", "connect")
        check("unknown", true)
    end)
end

return {
    cases = cases, about = about, menu = menu, membership = membership,
    registration = registration, explanation = explanation,
}
