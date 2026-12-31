-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("transitions", "hacker-elite:voice.analyser-recording", "")
  return nil
end

local function transitions()
  local expected = {
    awaiting = { "hold", "hold", "record", "hold" },
    recording = { "cancel", "hold", "hold", "analyse" },
  }
  for _, phase in ipairs({"awaiting", "recording"}) do
    for index, observation in ipairs({"unavailable", "other", "speaking", "hung-up"}) do
      assert(host.choose(phase, observation) == expected[phase][index])
    end
  end
  return nil
end

return { cases = cases, transitions = transitions }
