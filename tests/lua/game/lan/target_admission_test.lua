-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("targeting", "hacker-elite:tasks.lan-target-admission", "")
  return nil
end

local function targeting()
  local function choose(tool, phase, kind, scan, lock)
    return host.choose(tool, phase, kind, 20, 2, scan, lock)
  end
  assert(choose("probe", "idle", "hub", false, false) == "place")
  assert(choose("probe", "targeted", "hub", false, false) == "place")
  assert(choose("probe", "scanning", "hub", false, false) == "ignore")
  assert(choose("probe", "links", "hub", true, false) == "ignore")
  assert(choose("probe", "finished", "hub", false, false) == "retain-result")
  assert(choose("force", "idle", "hub", false, false) == "ignore")
  assert(choose("force", "targeted", "hub", false, false) == "clear")
  assert(choose("force", "targeted", "lock", false, true) == "place")
  assert(choose("force", "scanning", "hub", false, false) == "ignore")
  assert(choose("spoof", "targeted", "hub", false, false) == "ignore")
  assert(choose("spoof", "failed", "hub", true, false) == "retain-result")
  return nil
end

return { cases = cases, targeting = targeting }
