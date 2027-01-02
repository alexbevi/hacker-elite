-- SPDX-License-Identifier: GPL-3.0-or-later

local function expect(now, last_tick, name)
    host.advance(now)
    assert(host.tick() == last_tick, "Unexpected record scan time")
    assert(host.caption("academic_name") == name, "Unexpected record name")
end

local function run(show_unknown)
    assert(host.search("ZOë EXáMPLE"), "Search did not close the query form")
    assert(host.caption("academic_name") == "Name", "Search presented an eager result")
    expect(100, 0, "Name")
    expect(101, 101, "Ada Example")
    local college = host.caption("academic_collegequals")
    expect(201, 101, "Ada Example")
    expect(202, 202, show_unknown and "Agent" or "Ada Example")
    assert(host.caption("academic_collegequals") == college, "An unknown person refreshed the editors")
    expect(303, 303, "Zoë Exámple")
    expect(1000, 303, "Zoë Exámple")
    assert(not host.failed(), "Record scan signaled an error")
    return nil
end

return {run = run}
