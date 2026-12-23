-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("cities", "hacker-elite:gateway-selection", "")
    host.test("replacement", "hacker-elite:gateway-selection", "locator")
    return nil
end

local function cities()
    local page = host.open()
    local slots = {"london", "tokyo", "los-angeles", "new-york", "chicago", "moscow", "hong-kong", "sydney"}
    for index, city in ipairs(slots) do
        assert(host.flags(page, city, true, true) == page)
        assert(host.command() == "choose" and host.argument() == tostring(index - 1))
    end
    for _, action in ipairs({"return", "escape", "8", "missing"}) do
        assert(host.flags(page, action, true, true) == page and host.command() == "")
    end
    assert(host.flags(page, "back", true, true) == page)
    assert(host.command() == "open" and host.argument() == "login")
    return nil
end

local function replacement()
    local page = host.open()
    assert(host.flags(page, "london", true, true) == page and host.command() == "")
    assert(host.flags(page, "near", true, true) == page)
    assert(host.command() == "choose" and host.argument() == "3")
    return nil
end

return {cases = cases, cities = cities, replacement = replacement}
