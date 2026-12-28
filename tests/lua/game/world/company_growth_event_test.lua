-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("effect_before_successor", "hacker-elite:events.company-growth", "")
  return nil
end

local function effect_before_successor()
  local deadline, next_deadline = 100, 2592100
  host.expect_count("prepare_company_growth", 2)
  host.expect_call("apply_company_growth")
  host.expect_call("apply_company_growth")
  host.expect_call("publish_company_growth_rng")
  host.stub_index_integer("company_growth_deadline", deadline, next_deadline)
  host.expect_integer("reschedule", next_deadline)
  host.dispatch("", deadline, 140)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

return { cases = cases, effect_before_successor = effect_before_successor }
