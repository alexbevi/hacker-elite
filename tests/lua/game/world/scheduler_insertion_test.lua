-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:world.scheduler-insertion"

local function cases()
  host.test("nudged_head", target, "")
  host.test("equal_dates", target, "")
  host.test("promoted_scene", target, "")
  return nil
end

local function nudged_head()
  host.stub_index_integer("queued_date", 1, 11)
  host.stub_index_integer("queued_date", 2, 10)
  assert(host.position(10, 2) == 1)
  return nil
end

local function equal_dates()
  for index = 1, 2 do
    host.stub_index_integer("queued_date", index, 10)
    host.stub_index_flag("queued_first_on_tie", index, true)
  end
  assert(host.position(10, 2) == 3)
  return nil
end

local function promoted_scene()
  host.stub_index_integer("queued_date", 1, 10)
  host.stub_index_flag("queued_first_on_tie", 1, false)
  assert(host.position(10, 1) == 1)
  return nil
end

return {cases = cases, nudged_head = nudged_head, equal_dates = equal_dates, promoted_scene = promoted_scene}
