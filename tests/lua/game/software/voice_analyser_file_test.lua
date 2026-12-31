-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("recording_metadata", "hacker-elite:voice.analyser-file", "")
  return nil
end

local function recording_metadata()
  host.expect_recording_file("recording", "10.20.30.42 Speaker", 1, 1, 0, 0, 1.0, 0)
  return host.compose("10.20.30.42", "Speaker")
end

return { cases = cases, recording_metadata = recording_metadata }
