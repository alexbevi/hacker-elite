-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("prefers_exact_name_then_first_mounted", "hacker-elite:gateway.replacement-definition", "")
  return nil
end

local function prefers_exact_name_then_first_mounted()
  host.stub_count("definition_count", 2)
  host.stub_index_string("definition_name", 1, "Gateway SPARE       ")
  host.stub_index_string("definition_name", 2, "Gateway ALPHA       ")
  assert(host.select("Gateway ALPHA       ") == 2)
  assert(host.select("Gateway ALPHA") == 1)
  return nil
end

return {
  cases = cases,
  prefers_exact_name_then_first_mounted = prefers_exact_name_then_first_mounted,
}
