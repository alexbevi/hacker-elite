-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("cues", "hacker-elite:world-update-audio", "")
  return nil
end

local function cues()
  host.expect_string_integer("play", "success.wav", 25)
  host.expect_string_integer("play", "success.wav", 25)
  host.expect_string_integer("play", "siren.wav", 25)
  assert(host.world_update_audio(2, true) == "")

  host.expect_string_integer("play", "siren.wav", 25)
  assert(host.world_update_audio(0, true) == "")
  assert(host.world_update_audio(0, false) == "")
  return nil
end

return {cases = cases, cues = cues}
