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
  host.test("saved_sender", target, "")
  host.test("initializer_sender", target, "")
  host.test("signed_wrap", target, "")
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

local function check_notice(loan, rate, interest, balance, has_computer)
  local source = has_computer and "saved" or "initializer"
  host.extended_arithmetic()
  host.stub_count("account_count", 1)
  host.stub_index_integer("loan", 0, loan)
  host.stub_index_integer("annual_rate", 0, rate)
  host.stub_index_flag("has_computer_name", 0, has_computer)
  host.stub_index_string("address", 0, "1.2.3.4")
  host.stub_index_integer("number", 0, 12345)
  host.expect_three_integers("set_loan_after_interest", 0, interest, balance)
  host.expect_three_strings("notice", "hacker-elite:loan-interest.subject", "hacker-elite:loan-interest.body", source)
  host.expect_strings("notice_text", "address", "1.2.3.4")
  host.expect_string("notice_bank", "bank")
  host.expect_string_integer("notice_integer", "account", 12345)
  host.expect_string_integer("notice_integer", "interest", interest)
  host.expect_string_integer("notice_integer", "loan", balance)
  host.expect_integer("schedule", april_24_2010)
  host.evaluate(march_24_2010)
  return nil
end

return {
  cases = cases,
  deadline = deadline,
  rollover = rollover,
  saved_sender = function() return check_notice(3000, 20, 50, 3050, true) end,
  initializer_sender = function() return check_notice(3000, 20, 50, 3050, false) end,
  signed_wrap = function() return check_notice(2147483647, 100, 178956970, -1968526679, true) end,
}
