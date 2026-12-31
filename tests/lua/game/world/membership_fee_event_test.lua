-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("apply_and_reschedule", "hacker-elite:events.membership-fee", "")
  host.test("empty_batch_reschedules", "hacker-elite:events.membership-fee", "")
  host.test("legacy_apply_in_order", "hacker-elite:world.actor-account-legacy-flow", "")
  host.test("legacy_empty_batch", "hacker-elite:world.actor-account-legacy-flow", "")
  return nil
end

local function expect_dispatch(count)
  local deadline, successor = 3661, 2595661
  host.expect_string_count("prepare_actor_account_effects", "world.membership-fee", count)
  for _ = 1, count do
    host.expect_call("apply_actor_account_effect")
  end
  host.expect_string_count("event_deadline", "world.membership-fee", successor)
  host.expect_integer("reschedule", successor)
  host.dispatch("", deadline, deadline + 10)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

local function apply_and_reschedule()
  return expect_dispatch(3)
end

local function empty_batch_reschedules()
  return expect_dispatch(0)
end

local function run_legacy(count)
  host.expect_count("prepare_actor_account_effects", count)
  for _ = 1, count do host.expect_call("apply_actor_account_effect") end
  host.run()
  return nil
end

return {
  cases = cases,
  apply_and_reschedule = apply_and_reschedule,
  empty_batch_reschedules = empty_batch_reschedules,
  legacy_apply_in_order = function() return run_legacy(3) end,
  legacy_empty_batch = function() return run_legacy(0) end,
}
