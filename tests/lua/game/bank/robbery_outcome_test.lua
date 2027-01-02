-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:bank.robbery-outcome"

local function cases()
  host.test("clear_ratings", target, "")
  host.test("caught_without_ratings", target, "")
  host.test("unsupported_without_ratings", target, "")
  return nil
end

local function clear_ratings()
  host.expect_string_text("query_robbery_receipts", "bank.robbery", "clear")
  host.expect_string_integer("rating_delta", "uplink", 150)
  host.expect_string_integer("rating_delta", "neuromancer", 0)
  host.expect_call("complete_clear")
  host.resolve()
  return nil
end

local function caught_without_ratings()
  host.expect_string_text("query_robbery_receipts", "bank.robbery", "caught")
  host.expect_strings_flag("capture_obituary_with_date", "hacker-elite:bank.robbery.disavowed.reason",
    "hacker-elite:calendar.long", true)
  host.expect_call("pause_session")
  host.expect_call("complete_caught")
  host.resolve()
  return nil
end

local function unsupported_without_ratings()
  host.expect_string_text("query_robbery_receipts", "bank.robbery", "unsupported")
  host.expect_call("unsupported")
  host.resolve()
  return nil
end

return {
  cases = cases,
  clear_ratings = clear_ratings,
  caught_without_ratings = caught_without_ratings,
  unsupported_without_ratings = unsupported_without_ratings,
}
