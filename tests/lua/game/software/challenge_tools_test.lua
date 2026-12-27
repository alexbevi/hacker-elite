-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("challenge_tool_admission", "hacker-elite:software.challenge-tools", "")
  return nil
end

local function challenge_tool_admission()
  for _, version in ipairs({1.0, 1.5, 2.5}) do
    assert(host.select("Decrypter", version) == "decrypter")
    assert(host.select("Decypher", version) == "decypher")
  end
  assert(host.select("decypher", 1.0) == "legacy")
  assert(host.select("Log_Deleter", 1.0) == "legacy")
  return nil
end

return {cases = cases, challenge_tool_admission = challenge_tool_admission}
