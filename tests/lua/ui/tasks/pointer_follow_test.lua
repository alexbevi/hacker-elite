-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("decypher", "hacker-elite:decypher-pointer-follow", "")
  host.test("voice_analyser", "hacker-elite:voice-analyser-pointer-follow", "")
  return nil
end

local function placement()
  host.expect_pointer_follow("follow_when", "running", "selected", 3, 0, true)
  assert(host.layout("compose", "") == "pointer-follow")
  return nil
end

return {cases = cases, decypher = placement, voice_analyser = placement}
