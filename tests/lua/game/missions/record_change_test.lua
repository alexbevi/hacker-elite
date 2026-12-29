-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:missions.record-change"
local contact = "contact@Employer"
local description = "Captured claim"
local body = "Reply\n" .. description
local name = "Alias. Person"

local function cases()
  host.test("unmatched_claims", target, "")
  host.test("missing_observations", target, "")
  host.test("fragment_matching", target, "")
  return nil
end

local function evaluate(recipient, message, first, second)
  return host.evaluate(recipient, message, contact, description, "Alias; Person", "University", first, second)
end

local function expect_claim(known)
  host.expect_strings_flag_result("contains", body, description, true)
  host.expect_boolean_result("computer_known", known)
end

local function unmatched_claims()
  host.fresh_invocations()
  assert(evaluate("CONTACT@Employer", body, "", "") == "unmatched")
  host.expect_strings_flag_result("contains", "captured claim", description, false)
  assert(evaluate(contact, "captured claim", "", "") == "unmatched")
  return nil
end

local function missing_observations()
  host.fresh_invocations()
  expect_claim(false)
  assert(evaluate(contact, body, "", "") == "unsupported")

  expect_claim(true)
  host.stub_flag("record_exists", name, false)
  assert(evaluate(contact, body, "", "") == "unsupported")

  expect_claim(true)
  host.stub_flag("record_exists", name, true)
  host.stub_flag("field_present", name, false)
  assert(evaluate(contact, body, "", "") == "unchanged")
  return nil
end

local function fragment_matching()
  host.fresh_invocations()
  local vectors = {
    { "Physics, Class 1", "physics, class 1", "CLASS 1", "physics", "class 1", "physics", true, true },
    { "Physics, Class 1", "physics, class 1", "phys", "sics", "phys", "sics", true, true },
    { "Physics, Class 1", "physics, class 1", "physics", "class 2", "physics", "class 2", true, false },
    { "Physics, Class 1", "physics, class 1", "", "missing", "", "missing", true, false },
    { "", "", "", "", "", "", true, true },
    { "Résumé\r\nCLASS 1", "résumé\r\nclass 1", "Résumé", "CLASS 1", "résumé", "class 1", true, true },
    { "Résumé\r\nCLASS 1", "résumé\r\nclass 1", "RÉSUMÉ", "class 1", "rÉsumÉ", "class 1", false, false },
    { "Résumé\r\nCLASS 1", "résumé\r\nclass 1", "mé\r\ncl", "", "mé\r\ncl", "", true, true },
    { "Ababa", "ababa", "ABA", "BAB", "aba", "bab", true, true },
    { "Ababa", "ababa", "ababa ", "", "ababa ", "", false, false },
  }
  for _, vector in ipairs(vectors) do
    local raw, folded, first, second, needle1, needle2, found1, found2 = table.unpack(vector)
    expect_claim(true)
    host.stub_flag("record_exists", name, true)
    host.stub_flag("field_present", name, true)
    host.stub_string("field_value", name, raw)
    host.expect_strings_flag_result("contains", folded, needle1, found1)
    if found1 then host.expect_strings_flag_result("contains", folded, needle2, found2) end
    assert(evaluate(contact, body, first, second) == (found1 and found2 and "completed" or "unchanged"))
  end
  return nil
end

return {
  cases = cases,
  unmatched_claims = unmatched_claims,
  missing_observations = missing_observations,
  fragment_matching = fragment_matching,
}
