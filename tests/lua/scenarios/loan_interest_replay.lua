-- SPDX-License-Identifier: GPL-3.0-or-later
local month = 30 * 86400
-- Fast steps stop at security sweeps, daily fine checks and weekly expiry.
local frames_per_month = month // 28800 + month // 86400 + month // 604800 + 8
local default_loans = {3050, 3151, 3256, 3364, 3476, 3591}
local capped_loans = {3005, 3010, 3015, 3020, 3025, 3030}
local provider = "hacker-elite:bank.loan-interest"
local continuous, restarted = false, true

local function check_charge(branch, custom, count, first)
    local expected = custom and capped_loans or default_loans
    assert(host.loan(branch) == expected[count] and host.balance(branch) == 3000,
           "Recurring interest changed its charge or cash balance")
    -- Each fast crossing advances the actual head by one second.
    assert(host.deadline(branch) == first + count * (month + 1), "Recurring deadline changed")
    assert(host.same_rng(branch) and host.log_count(branch) == 0 and host.mission_count(branch) == 1,
           "Interest changed RNG, logs or missions")
    assert(host.notice_count(branch) == count + 1 and host.next_notice_id(branch) == count + 2
           and host.pending_count(branch) == 0 and host.schema_count(branch) == 0,
           "Interest changed inbox, queue or provider state")
    for i = 1, count do
        local row = i + 1
        assert(host.message_id(branch, row) == row and host.recipient(branch, row) == "PLAYER"
               and host.sender(branch, row) == "Uplink International Bank"
               and host.subject_provider(branch, row) == provider and host.body_provider(branch, row) == provider
               and host.loan_argument(branch, row) == expected[i], "Interest notice changed at row " .. row)
        assert(i == 1 or host.message_date(branch, row) > host.message_date(branch, row - 1),
               "Interest notices are out of order")
    end
end

local function same_world()
    assert(host.same_record(), "Uninterrupted and restarted worlds differ in canonical state, RNG, schedule or order")
end

local function due(branch)
    return host.date(branch) > host.deadline(branch)
end

local function compare(custom)
    local first = host.deadline(continuous)
    local charges = 0
    same_world()
    for _ = 1, 4 * frames_per_month do
        host.step_clock(continuous)
        host.step_clock(restarted)
        same_world()
        local old = host.notice_count(continuous)
        if due(continuous) then
            host.save(continuous)
            host.save(restarted)
            host.restore(false)
            same_world()
        end
        host.capture_files(restarted)
        host.dispatch(continuous)
        host.dispatch(restarted)
        assert(host.files_match(restarted), "World evaluation wrote a profile")
        same_world()
        if host.notice_count(continuous) ~= old then
            charges = charges + 1
            check_charge(continuous, custom, charges, first)
            check_charge(restarted, custom, charges, first)
            host.save(continuous)
            host.save(restarted)
            host.restore(charges == 2)
            assert(host.same_gameplay(), "Catalog-only change altered gameplay identity")
            same_world()
            host.dispatch(continuous)
            host.dispatch(restarted)
            check_charge(restarted, custom, charges, first)
            same_world()
            if charges == 4 then return nil end
        end
    end
    error("Controlled native clock did not cross four interest boundaries")
end

local function next_boundary(custom, count)
    assert(host.notice_count(continuous) == count, "Process checkpoint has the wrong number of notices")
    local first = host.deadline(continuous) - (count - 1) * (month + 1)
    for _ = 1, frames_per_month do
        host.step_clock(continuous)
        if due(continuous) then host.save(continuous) end
        host.dispatch(continuous)
        if host.notice_count(continuous) ~= count then
            check_charge(continuous, custom, count, first)
            host.save(continuous)
            return nil
        end
    end
    error("Controlled clock did not reach the next process boundary")
end

return {compare = compare, next_boundary = next_boundary}
