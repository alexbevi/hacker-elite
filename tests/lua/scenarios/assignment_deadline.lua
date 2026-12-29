-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
    host.replay("deadline-keep")
    assert(host.pending_deadlines() == 0 and host.assignment_count() == 2)
    assert(host.late_assignment_active(), "The handler's own rule should retain the late assignment")

    for _, provider in ipairs({ "deadline-apply", "deadline-legacy-check", "" }) do
        host.replay(provider)
        assert(host.pending_deadlines() == 0 and host.assignment_count() == 1)
        assert(not host.late_assignment_active() and host.matches_live(), provider)
    end

    assert(host.save_and_reopen(), "Accepted expiry should survive the next load")
    return nil
end

return { run = run }
