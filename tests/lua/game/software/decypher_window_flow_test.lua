-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("target_intents", "hacker-elite:tasks.decypher-window-flow", "")
  host.test("visible_ticks", "hacker-elite:tasks.decypher-window-flow", "")
  return nil
end

local function target_intents()
  assert(host.choose("idle", true, true) == "attach")
  assert(host.choose("work", true, true) == "confirm")
  assert(host.choose("finished", true, true) == "confirm")
  return nil
end

local function visible_ticks()
  assert(host.choose("idle", false, false) == "hold")
  assert(host.choose("idle", false, true) == "hold")
  assert(host.choose("work", false, true) == "update")
  assert(host.choose("work", false, false) == "close")
  assert(host.choose("finished", false, true) == "close")
  return nil
end

return { cases = cases, target_intents = target_intents, visible_ticks = visible_ticks }
