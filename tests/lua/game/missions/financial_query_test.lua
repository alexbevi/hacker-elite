-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:missions.financial-query"
local contact = "contact@Fixture"
local description = "Financial claim"

local function cases()
  host.test("numeric_observations", target, "")
  host.test("unmatched_claims", target, "")
  host.test("unknown_account", target, "")
  return nil
end

local function evaluate(recipient, body, mode, receiver)
  return host.evaluate(recipient, body, contact, description, "10.20.30.41", 50, mode, receiver or "")
end

local function contains(body, needle)
  for start = 1, #body - #needle + 1 do
    if body:sub(start, start + #needle - 1) == needle then return true end
  end
  return false
end

local function numeric_observations()
  host.fresh_invocations()
  local vectors = {
    { "Balance", -200, "-200", "completed" },
    { "Balance", -200, "200", "inaccurate" },
    { "Balance", -200, "-2000", "completed" },
    { "Balance", -200, "-0200", "inaccurate" },
    { "Balance", 100, "1000", "completed" },
    { "Balance", 100, "-100", "completed" },
    { "Balance", 100, "+100", "completed" },
    { "Balance", 100, "1 00", "inaccurate" },
    { "Balance", 0, "2010", "completed" },
    { "Balance", 0, "zero", "inaccurate" },
    { "Balance", -2147483648, "-2147483648", "completed" },
    { "Balance", -2147483648, "2147483648", "inaccurate" },
    { "Balance", 2147483647, "21474836470", "completed" },
    { "Loan", 3000, "-200", "inaccurate" },
    { "Loan", 3000, "30000", "completed" },
    { "Loan", -7, "-7", "completed" },
    { "Loan", -7, "7", "inaccurate" },
    { "Loan", 0, "2010", "completed" },
  }

  for _, vector in ipairs(vectors) do
    local mode, value, answer, outcome = table.unpack(vector)
    local body = description .. "\n" .. answer
    host.expect_strings_flag_result("contains", body, description, true)
    host.expect_boolean_result("account_known", true)
    host.expect_count(mode == "Balance" and "balance" or "loan", value)
    local needle = tostring(value)
    host.expect_strings_flag_result("contains", body, needle, contains(body, needle))
    assert(evaluate(contact, body, mode) == outcome, mode .. ": " .. answer)
  end
  return nil
end

local function unmatched_claims()
  host.fresh_invocations()
  assert(evaluate("CONTACT@Fixture", description, "Balance") == "unmatched")

  local body = "financial claim\n-200"
  host.expect_strings_flag_result("contains", body, description, false)
  assert(evaluate(contact, body, "Balance") == "unmatched")
  return nil
end

local function unknown_account()
  host.fresh_invocations()
  local body = description .. "\n0"
  for _, mode in ipairs({ "Balance", "Loan", "TraceTransfer" }) do
    host.expect_strings_flag_result("contains", body, description, true)
    host.expect_boolean_result("account_known", false)
    assert(evaluate(contact, body, mode, mode == "TraceTransfer" and "Sample Receiver" or "") == "unsupported")
  end
  return nil
end

return {
  cases = cases,
  numeric_observations = numeric_observations,
  unmatched_claims = unmatched_claims,
  unknown_account = unknown_account,
}
