-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("effects_before_successor", "hacker-elite:events.company-growth", "")
  host.test("empty_batch_publishes_rng", "hacker-elite:events.company-growth", "")
  host.test("legacy_effects_before_rng", "hacker-elite:world.company-growth-legacy-flow", "")
  host.test("legacy_empty_batch_publishes_rng", "hacker-elite:world.company-growth-legacy-flow", "")
  host.test("legacy_original_aliases", "hacker-elite:world.company-growth-compatibility", "")
  host.test("legacy_opt_in_without_aliases", "hacker-elite:world.company-growth-compatibility", "")
  host.test("legacy_unrelated_event", "hacker-elite:world.company-growth-compatibility", "")
  return nil
end

local function expect_dispatch(count)
  local deadline, next_deadline = 100, 2592100
  host.expect_strings_count("prepare_company_stock_effects", "world.company-growth", "world.company-stock", count)
  for _ = 1, count do
    host.expect_call("apply_company_stock_effect")
  end
  host.expect_call("publish_company_growth_rng")
  host.expect_string_count("event_deadline", "world.company-growth", next_deadline)
  host.expect_integer("reschedule", next_deadline)
  host.dispatch("", deadline, 140)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

local function effects_before_successor()
  return expect_dispatch(3)
end

local function empty_batch_publishes_rng()
  return expect_dispatch(0)
end

local function run_legacy(count)
  host.expect_count("prepare_company_growth", count)
  for _ = 1, count do host.expect_call("apply_company_stock_effect") end
  host.expect_call("publish_company_growth_rng")
  host.run()
  return nil
end

local function legacy_original_aliases()
  host.expect_string_flag("bind", "company-growth", true)
  return host.bind("hacker-elite", "company-growth")
end

local function legacy_opt_in_without_aliases()
  host.stub_flag("has_feature", "company-growth-v1", true)
  host.expect_string_flag("bind", "company-growth", false)
  return host.bind("test-pack", "company-growth")
end

local function legacy_unrelated_event()
  host.stub_flag("has_feature", "company-growth-v1", false)
  return host.bind("hacker-elite", "membership-fee")
end

return {
  cases = cases,
  effects_before_successor = effects_before_successor,
  empty_batch_publishes_rng = empty_batch_publishes_rng,
  legacy_effects_before_rng = function() return run_legacy(3) end,
  legacy_empty_batch_publishes_rng = function() return run_legacy(0) end,
  legacy_original_aliases = legacy_original_aliases,
  legacy_opt_in_without_aliases = legacy_opt_in_without_aliases,
  legacy_unrelated_event = legacy_unrelated_event,
}
