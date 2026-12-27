-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("charge_and_reschedule", "hacker-elite:events.loan-interest", "")
  return nil
end

local function charge_and_reschedule()
  host.expect_count("charge_loan_interest", 3192100)
  host.expect_integer("reschedule", 3192100)
  host.dispatch("", 100, 110)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

return { cases = cases, charge_and_reschedule = charge_and_reschedule }
