-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("deadlines", "hacker-elite:voice.analyser-timing", "")
  return nil
end

local function deadlines()
  assert(host.deadline("analysing", 1000.75) == 6000)
  assert(host.deadline("playing", 6001.75) == 14001)
  assert(host.deadline("playing", 4294967296.5) == 4294975296)
  return nil
end

return { cases = cases, deadlines = deadlines }
