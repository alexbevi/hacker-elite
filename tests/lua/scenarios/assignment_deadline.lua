-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
    assert(host.postponed_deadline() == 12, "The replacement scheduler must control the saved deadline")
    assert(host.failed_scheduling_unchanged(), "A scheduling error published an assignment or deadline")

    assert(host.paid_count() == 1 and host.unpaid_deadlines_preserved(),
        "Completion must cancel only its own assignment deadline")
    assert(host.deadline_order_preserved(), "A tick at the exact deadline changed the assignments or their order")

    assert(host.reject_replay("deadline-error") == "instruction-limit")
    assert(host.live_unchanged() and host.save_unchanged(), "A late failure changed live or saved state")
    assert(host.reject_replay("deadline-unchecked") ~= "")
    assert(host.live_unchanged() and host.save_unchanged(), "Unchecked expiry changed live or saved state")

    assert(host.reject_replay("deadline-legacy-invalid") ~= "")
    assert(host.live_unchanged() and host.save_unchanged(), "An unavailable compatibility rule published an expiry")

    for provider, failure in pairs({
        ["deadline-legacy-incomplete-flow"] = "script-error",
        ["deadline-legacy-failed-flow"] = "instruction-limit",
    }) do
        assert(host.reject_replay(provider) == failure, provider)
        assert(host.live_unchanged() and host.save_unchanged(), provider)
    end

    host.replay("deadline-legacy-selected")
    assert(host.pending_deadlines() == 0 and host.assignment_count() == 2)
    assert(host.late_assignment_active(), "The compatibility selector should retain the late assignment")

    host.replay("deadline-keep")
    assert(host.pending_deadlines() == 0 and host.assignment_count() == 2)
    assert(host.late_assignment_active(), "The handler's own rule should retain the late assignment")

    assert(host.reject_registered("unregistered", "") == "script-error")
    assert(host.live_unchanged() and host.save_unchanged(), "An unregistered event received assignment operations")
    assert(host.reject_registered("registered", "01") == "host-error")
    assert(host.live_unchanged() and host.save_unchanged(), "An invalid assignment payload published an expiry")
    host.replay_registered()
    assert(host.pending_deadlines() == 0 and host.assignment_count() == 1)
    assert(not host.late_assignment_active() and host.matches_live(), "A registered event did not apply the same effect")

    for _, provider in ipairs({ "deadline-apply", "deadline-legacy-check", "" }) do
        host.replay(provider)
        assert(host.pending_deadlines() == 0 and host.assignment_count() == 1)
        assert(not host.late_assignment_active() and host.matches_live(), provider)
    end

    assert(host.save_and_reopen(), "Accepted expiry should survive the next load")
    return nil
end

return { run = run }
