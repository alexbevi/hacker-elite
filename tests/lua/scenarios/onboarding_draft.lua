-- SPDX-License-Identifier: GPL-3.0-or-later

local function rejects(name, password, confirmation, reason)
    assert(not host.submit(name, password, confirmation))
    assert(host.feedback(reason), reason)
    host.dismiss()
end

local function run()
    rejects("Fill this in", "", "", "username")
    local forbidden = [[:/\?.,"<>|*]]
    for index = 1, #forbidden do
        rejects("Name" .. forbidden:sub(index, index), "", "different", "characters")
    end
    for _, name in ipairs({"admin", "readwrite", "readonly"}) do
        rejects(name, "", "", "reserved")
    end
    rejects("Admin", "", "one", "password")
    rejects("Admin", "one", "two", "mismatch")
    assert(host.submit("Fixture Reserved", "pw", "pw"))

    host.select_replacement()
    rejects("Fixture Reserved", "pw", "pw", "reserved")
    rejects("COM1", "pw", "pw", "invalid-name")
    rejects("aGeNt", "pw", "pw", "duplicate")
    assert(host.submit("Fixture Allowed", "pw", "pw"))
    assert(not host.submit("Fixture Allowed", "", "") and host.failed())
    return nil
end

return {run = run}
