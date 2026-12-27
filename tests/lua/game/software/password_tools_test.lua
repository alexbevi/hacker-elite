-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("password_tool_admission", "hacker-elite:software.password-tools", "")
  return nil
end

local function password_tool_admission()
  assert(host.select("Password_Breaker", 1.0) == "password-breaker")
  assert(host.select("Password_Breaker", 2.5) == "password-breaker")
  assert(host.select("Dictionary_Hacker", 1.0) == "dictionary-hacker")
  assert(host.select("Dictionary_Hacker", 1.5) == "legacy")
  assert(host.select("Dictionary_Hacker", 2.0) == "legacy")
  assert(host.select("dictionary_hacker", 1.0) == "legacy")
  return nil
end

return {cases = cases, password_tool_admission = password_tool_admission}
