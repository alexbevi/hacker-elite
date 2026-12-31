-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:world.recent-hacks"

local function cases()
  for _, name in ipairs({"weekly_deadline", "rollover", "signed_decay", "wrapped_decay"}) do
    host.test(name, target, "")
  end
  host.test("opening_eligibility", "hacker-elite:world.recent-hacks-opening", "")
  host.test("apply_and_reschedule", "hacker-elite:events.recent-hack-check", "")
  host.test("apply_legacy", "hacker-elite:world.recent-hacks-legacy-flow", "")
  host.test("complete_empty_legacy", "hacker-elite:world.recent-hacks-legacy-flow", "")
  return nil
end

local function opening_eligibility()
  assert(not host.seed_allowed(false, 0))
  assert(host.seed_allowed(true, 0))
  assert(host.seed_allowed(true, 3))
  return nil
end

local function weekly_deadline()
  local saved = 45 * 86400 + 3661
  assert(host.next_deadline(saved, 1970, 2, 16, false) == saved + 7 * 86400)
  return nil
end

local function counters(index, recent, current, previous)
  host.stub_index_flag("is_computer", index, true)
  host.stub_index_integer("recent", index, recent)
  host.stub_index_integer("current_period", index, current)
  host.stub_index_integer("previous_period", index, previous)
end

local function rollover()
  counters(1, 31, 12, 44)
  host.expect_four_integers("set_counters", 1, 31, 0, 12)
  host.update_hosts(1, 1)
  return nil
end

local function signed_decay()
  counters(1, 40, 3, -7)
  counters(2, 56, 20, 4)
  host.stub_index_flag("is_computer", 3, false)
  host.expect_four_integers("set_counters", 1, 41, 3, 0)
  host.expect_four_integers("set_counters", 2, 55, 20, 4)
  host.update_hosts(9, 3)
  return nil
end

local function wrapped_decay()
  counters(1, 2147483647, 10, -8)
  host.expect_four_integers("set_counters", 1, 0, 10, 0)
  host.update_hosts(9, 1)
  return nil
end

local function apply_and_reschedule()
  local deadline, successor = 100, 604900
  host.expect_string_count("select_recent_hack_updates", "world.recent-hacks", 2)
  host.expect_call("apply_recent_hack_update")
  host.expect_call("apply_recent_hack_update")
  host.expect_string_count("event_deadline", "world.recent-hacks", successor)
  host.expect_integer("reschedule", successor)
  host.dispatch("", deadline, deadline + 1)
  return nil
end

local function run_legacy(count)
  host.expect_count("prepare_recent_hack_updates", count)
  for _ = 1, count do host.expect_call("apply_recent_hack_update") end
  host.run()
  return nil
end

return {
  cases = cases,
  opening_eligibility = opening_eligibility,
  weekly_deadline = weekly_deadline,
  rollover = rollover,
  signed_decay = signed_decay,
  wrapped_decay = wrapped_decay,
  apply_and_reschedule = apply_and_reschedule,
  apply_legacy = function() return run_legacy(2) end,
  complete_empty_legacy = function() return run_legacy(0) end,
}
