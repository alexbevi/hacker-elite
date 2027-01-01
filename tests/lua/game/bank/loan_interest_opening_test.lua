-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("selects_monthly_rule", "hacker-elite:bank.loan-interest-opening", "")
  host.test("admits_opening_accounts", "hacker-elite:bank.opening-interest-accounts", "")
  return nil
end

local function selects_monthly_rule()
  host.expect_string("bind", "bank.loan-interest")
  return host.select()
end

local function admits_opening_accounts()
  assert(not host.admit(false, false))
  assert(host.admit(false, true))
  assert(not host.admit(true, false))
  assert(not host.admit(true, true))
  return nil
end

return { cases = cases, selects_monthly_rule = selects_monthly_rule, admits_opening_accounts = admits_opening_accounts }
