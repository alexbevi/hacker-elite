-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:bank.loan-terms"

local function cases()
  host.test("tiers", target, "")
  host.test("replacement", target, "org.example.loan-terms")
  return nil
end

local function check_rate(loan, expected)
  local actual = host.annual_rate(loan)
  assert(actual == expected,
    string.format("loan %d expected %d%% APR, got %d%%", loan, expected, actual))
end

local function tiers()
  check_rate(-2147483648, 20)
  check_rate(-1, 20)
  check_rate(0, 20)
  check_rate(3000, 20)
  check_rate(3001, 40)
  check_rate(7000, 40)
  check_rate(7001, 70)
  check_rate(10000, 70)
  check_rate(10001, 100)
  check_rate(2147483647, 100)
  return nil
end

local function replacement()
  check_rate(3000, 17)
  check_rate(3001, 40)
  return nil
end

return {
  cases = cases,
  tiers = tiers,
  replacement = replacement
}
