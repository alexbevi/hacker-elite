-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("captures_literal_wording", "hacker-elite:world.legacy-delivery-claim", "")
  return nil
end

local function captures_literal_wording()
  local body, wording = "Report: Survey [relay].% complete", "Survey [relay].%"
  host.expect_strings_flag_result("contains_literal", body, wording, true)
  assert(host.matches(body, wording))
  host.expect_strings_flag_result("contains_literal", body, "Other wording", false)
  assert(not host.matches(body, "Other wording"))
  assert(not host.matches("Report", ""))
  return nil
end

return {
  cases = cases,
  captures_literal_wording = captures_literal_wording,
}
