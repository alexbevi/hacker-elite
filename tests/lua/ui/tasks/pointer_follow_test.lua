-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("decypher", "hacker-elite:decypher-pointer-follow", "")
  host.test("voice_analyser", "hacker-elite:voice-analyser-pointer-follow", "")
  return nil
end

local function placement()
  host.expect_string_two_integers("follow", "running", 3, 0)
  assert(host.layout("compose", "") == "pointer-follow")
  return nil
end

return {cases = cases, decypher = placement, voice_analyser = placement}
