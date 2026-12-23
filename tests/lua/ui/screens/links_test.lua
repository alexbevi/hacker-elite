-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("remote", "hacker-elite:links", "")
    host.test("gateway", "hacker-elite:links", "")
    return nil
end

local function check(source, role, stored, available, command, display, argument)
    assert(host.item_action("browse", role, stored, source, display or 0, available) == "browse")
    assert(host.command() == command and host.argument() == (argument or ""))
end

local function remote()
    for _, source in ipairs({"company", "directory"}) do
        check(source, "row", true, true, "dial")
        check(source, "row", false, true, "dial")
        check(source, "action", false, true, "store")
        check(source, "action", true, true, "")
        check(source, "filter", false, false, "filter")
        check(source, "close", false, false, "close")
        check(source, "status", false, true, "")
    end
    return nil
end

local function gateway()
    check("saved", "row", true, true, "dial")
    check("saved", "row", true, false, "")
    check("saved", "status", true, false, "")
    check("saved", "status", true, true, "display", 0, "1")
    check("saved", "status", true, true, "display", 1, "2")
    check("saved", "status", true, true, "display", 2, "0")
    check("saved", "action", true, true, "remove")
    check("saved", "action", true, false, "remove")
    check("saved", "filter", false, false, "filter")
    check("saved", "close", false, false, "")
    return nil
end

return { cases = cases, remote = remote, gateway = gateway }
