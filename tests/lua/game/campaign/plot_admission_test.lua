-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("selector_chooses_rule", "hacker-elite:world.plot-admission-policy", "")
  host.test("admit_all", "hacker-elite:world.plot-admit-all", "")
  host.test("defer_all", "hacker-elite:world.plot-defer-all", "")
  host.test("places_admitted_scenes", "hacker-elite:world.plot-scene-reconciliation", "")
  return nil
end

local function selector_chooses_rule()
  assert(host.select(true) == "hacker-elite:world.plot-scene-admission")
  assert(host.select(false) == "hacker-elite:world.plot-admit-all")
  assert(host.select_for_runner(true, true) == "hacker-elite:world.plot-scene-admission")
  assert(host.select_for_runner(false, true) == "hacker-elite:world.plot-admit-all")
  assert(host.select_for_runner(false, false) == "hacker-elite:world.plot-defer-all")
  return nil
end

local function admit_all()
  assert(host.admits(1, 2) and host.admits(9, 2))
  return nil
end

local function defer_all()
  assert(not host.admits(1, 2) and not host.admits(9, 2))
  return nil
end

local function places_admitted_scenes()
  host.stub_index_flag("admits", 1, true)
  host.stub_index_flag("admits", 2, false)
  host.expect_integer_flag("place", 1, true)
  host.expect_integer_flag("place", 2, false)
  host.run(2)
  return nil
end

return {
  cases = cases,
  selector_chooses_rule = selector_chooses_rule,
  admit_all = admit_all,
  defer_all = defer_all,
  places_admitted_scenes = places_admitted_scenes,
}
