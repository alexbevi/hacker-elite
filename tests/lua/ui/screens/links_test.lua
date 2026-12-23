-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("remote", "hacker-elite:links", "")
    return nil
end

local function remote()
    local function check(role, stored, command)
        assert(host.handle("browse", role, stored) == "browse")
        assert(host.command() == command and host.argument() == "")
    end
    check("link", true, "dial")
    check("link", false, "dial")
    check("action", false, "store")
    check("action", true, "")
    check("filter", false, "filter")
    check("close", false, "close")
    check("display", false, "")
    return nil
end

return { cases = cases, remote = remote }
