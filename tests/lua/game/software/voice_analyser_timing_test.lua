-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("deadlines", "hacker-elite:voice.analyser-timing", "")
  host.test("completion", "hacker-elite:voice.analyser-completion", "")
  return nil
end

local function deadlines()
  assert(host.deadline("analysing", 1000.75) == 6000)
  assert(host.deadline("playing", 6001.75) == 14001)
  assert(host.deadline("playing", 4294967296.5) == 4294975296)
  return nil
end

local function completion()
  for _, phase in ipairs({"analysing", "playing"}) do
    assert(host.choose(phase, 5999.75, 6000.0) == "hold")
    assert(host.choose(phase, 6000.0, 6000.0) == "hold")
    assert(host.choose(phase, 6000.25, 6000.0) == "complete")
    assert(host.choose(phase, 6000.25, 0.0) == "hold")
  end
  return nil
end

return {cases = cases, deadlines = deadlines, completion = completion}
