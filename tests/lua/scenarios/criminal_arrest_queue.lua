-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(replacement, start)
    local arrest, warning = false, true
    assert(host.name(arrest) == "Agent" and host.name(warning) == "Agent")
    assert(not host.has_address(arrest) and not host.has_address(warning))
    local deadline = host.deadline(arrest)
    assert(host.deadline(warning) + 120 == deadline)
    assert(host.wrapped_date(arrest) == 0 and host.wrapped_date(warning) == deadline)
    assert(host.same_reason())

    if replacement then
        assert(host.sequence(warning) + 1 == host.sequence(arrest))
        assert(host.reason_key() == "org.example.flow:arrest.review")
        assert(host.reason_text() == "Arrest review requested.")
        assert(start == 0 or deadline == start + 900)
    else
        assert(host.sequence(arrest) + 1 == host.sequence(warning))
        assert(host.reason_key() == "hacker-elite:remote.criminal.arrest.reason")
        assert(host.reason_text() == "Parole violation with two prior convictions.")
        assert(deadline == start + 180 * 60)
    end
    return nil
end

return {run = run}
