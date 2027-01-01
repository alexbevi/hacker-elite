-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("prepare_settle_and_reschedule", "hacker-elite:events.loan-interest", "")
  host.test("applies_then_delivers", "hacker-elite:bank.loan-interest-settlement", "")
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

local function applies_then_delivers()
  host.expect_integer("apply_loan", 1)
  host.expect_integer("deliver_receipt", 1)
  host.expect_integer("apply_loan", 2)
  host.expect_integer("deliver_receipt", 2)
  host.run(2)
  return nil
end

return {
  cases = cases,
  prepare_settle_and_reschedule = prepare_settle_and_reschedule,
  applies_then_delivers = applies_then_delivers,
}
