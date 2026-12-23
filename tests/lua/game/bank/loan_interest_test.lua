-- SPDX-License-Identifier: GPL-3.0-or-later

local march_24_2010 = 1251331200
local april_24_2010 = 1253923200
local february_30_noon = 1249300800
local last_second_of_2010 = 1275263999
local january_24_2011 = 1277251200

local function cases()
  local target = "hacker-elite:bank.loan-interest"
  host.test("deadline", target, "")
  host.test("rollover", target, "")
  return nil
end

local function check_deadline(now, expected)
  local actual = host.initialize(now)
  assert(actual == expected,
    string.format("at %d expected deadline %d, got %d", now, expected, actual))
end

local function deadline()
  check_deadline(march_24_2010 - 1, march_24_2010)
  check_deadline(march_24_2010, march_24_2010)
  check_deadline(march_24_2010 + 1, april_24_2010)
  return nil
end

local function rollover()
  check_deadline(february_30_noon, march_24_2010)
  check_deadline(last_second_of_2010, january_24_2011)
  return nil
end

return {
  cases = cases,
  deadline = deadline,
  rollover = rollover
}
