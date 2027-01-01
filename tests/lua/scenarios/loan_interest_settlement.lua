-- SPDX-License-Identifier: GPL-3.0-or-later

local month = 30 * 86400
local min_int32 = -2147483648

local function seed(provider)
  host.reset(provider)
  host.set_fixture_loan(2, 7200)
end

local function prepare()
  local failure = host.prepare()
  assert(failure == "", failure)
  assert(host.source_unchanged() and host.only_interest_changed(), "Settlement changed the source or unrelated facts")
  assert(host.staged_deadline() == host.current_deadline() and host.successor() == host.current_deadline() + month,
         "Interest changed its pending deadline or scheduled per account")
end

local function check_notices(capped)
  local index = 0
  for account = 1, host.account_count() do
    if host.current_loan(account) > 0 then
      index = index + 1
      assert(host.notice_number(index, "account") == host.account_number(account)
         and host.notice_address(index) == host.account_bank(account)
         and host.notice_sender(index) == host.account_sender(account)
         and host.notice_date(index) == host.date(), "Receipt order, bank identity, or processing date changed")
      if capped then
        assert(host.notice_number(index, "interest") <= 5, "Replacement cap skipped an account")
      end
    end
  end
  assert(host.notice_count() == index, "Interest published an unexpected number of receipts")
end

local function settle_months(provider, wrapped, secondary, primary)
  seed(provider)
  for index, loan in ipairs(primary) do
    prepare()
    assert(host.staged_loan(1) == wrapped and host.staged_loan(2) == secondary[index]
       and host.staged_loan(3) == loan and host.staged_loan(4) == min_int32,
       "Multi-account interest, compounding, signed wrap or skipped loan changed in month " .. index)
    check_notices(provider == "capped")
    assert(host.replay(), "Save and reopen diverged from the prepared settlement")
    host.commit()
  end

  host.fill_inbox(255)
  assert(host.prepare() ~= "", "The complete batch fit in a nearly full inbox")
  assert(host.source_unchanged() and not host.active(), "Failed receipt left a partial charge or a live rule")
end

local function run()
  settle_months("default", -1968526679, {7619, 8063, 8533}, {3050, 3151, 3256})
  settle_months("capped", -2147483644, {7205, 7210, 7215}, {3005, 3010, 3015})

  seed("default")
  prepare()
  local deadline = host.successor()
  host.commit()
  host.reopen("capped")
  assert(host.current_deadline() == deadline)
  prepare()
  assert(host.staged_loan(1) == -1968526679 and host.staged_loan(2) == 7624 and host.staged_loan(3) == 3055,
         "The replacement lost saved balances or recalculated the previous event")
  check_notices(true)
  return nil
end

return {run = run}
