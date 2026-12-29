-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("selects_monthly_rule", "hacker-elite:bank.loan-interest-opening", "")
  return nil
end

local function selects_monthly_rule()
  host.expect_string("bind", "bank.loan-interest")
  return host.select()
end

return { cases = cases, selects_monthly_rule = selects_monthly_rule }
