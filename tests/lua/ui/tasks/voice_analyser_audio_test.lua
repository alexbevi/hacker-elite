-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("cue", "hacker-elite:voice-analyser-audio", "")
  return nil
end

local function cue()
  host.expect_string_integer("play", "analyser/verifyme0.wav", 100)
  assert(host.voice_analyser_audio(0) == "")
  host.expect_string_integer("play", "analyser/verifyme2.wav", 100)
  assert(host.voice_analyser_audio(2) == "")
  return nil
end

return {cases = cases, cue = cue}
