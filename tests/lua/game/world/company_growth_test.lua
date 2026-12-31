-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:world.company-growth"

local function cases()
  host.test("cadence", target, "")
  host.test("seed_eligibility", target, "")
  host.test("signed_rate_after_stock", target, "")
  return nil
end

local function seed_eligibility()
  assert(not host.seed_allowed(0, 0))
  assert(not host.seed_allowed(3, 0))
  assert(not host.seed_allowed(3, 2))
  assert(host.seed_allowed(3, 3))
  return nil
end

local function cadence()
  local day = 86400
  local month = 30 * day
  local deadline = 11 * month + 29 * day + 3962
  assert(host.next_deadline(deadline, true) == deadline)
  assert(host.next_deadline(deadline, false) == 12 * month + 3962)
  return nil
end

local function signed_rate_after_stock()
  host.extended_arithmetic()
  host.expect_string("company_order", "name-preorder")
  for index, rate in ipairs({-25, 25}) do
    host.stub_index_integer("growth_rate", index, rate)
    host.expect_integers("grow_stock", index, 30)
    for _ = 1, 12 do
      host.expect_count("random31", 0)
    end
    host.expect_integers("set_growth_rate", index, rate * 4 // 5)
  end
  host.apply(2)
  return nil
end

return {
  cases = cases,
  cadence = cadence,
  seed_eligibility = seed_eligibility,
  signed_rate_after_stock = signed_rate_after_stock,
}
