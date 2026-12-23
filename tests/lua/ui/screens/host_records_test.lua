-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("browse", "hacker-elite:host-records", "")
    return nil
end

local function browse()
    local function check(action, ordinal, count, command, argument)
        local state = host.input("records", action, false, ordinal, count)
        assert(state == (command and "records" or ""))
        assert(host.command() == (command or "") and host.argument() == (argument or ""))
    end
    check("prev", 0, 3)
    check("next", 0, 0)
    check("next", 0, 3, "browse", "1")
    check("prev", 1, 3, "browse", "0")
    check("next", 2, 3)
    check("inspect", 2, 3)
    check("commit", 2, 3, "commit")
    check("close", 2, 3, "close")
    return nil
end

return {cases = cases, browse = browse}
