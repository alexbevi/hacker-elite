-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("prepare_settle_and_reschedule", "hacker-elite:events.loan-interest", "")
  return nil
end

local function prepare_settle_and_reschedule()
  host.expect_string_count("select_loan_interest", "bank.loan-interest", 3192100)
  host.expect_call("settle_loan_interest")
  host.expect_integer("reschedule", 3192100)
  host.dispatch("", 100, 110)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

return { cases = cases, prepare_settle_and_reschedule = prepare_settle_and_reschedule }
