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
  local names = {"Middle", "Zulu", "Alpha"}
  for a, left in ipairs(names) do
    for b, right in ipairs(names) do
      local comparison = left == right and 0 or (left < right and -1 or 1)
      host.stub_binary_integer("company_compare", a, b, comparison)
    end
  end
  local rates = {-25, 50, 25}
  for _, index in ipairs({1, 3, 2}) do
    local rate = rates[index]
    host.stub_index_integer("growth_rate", index, rate)
    host.expect_integers("grow_stock", index, 30)
    for _ = 1, 12 do
      host.expect_count("random31", 0)
    end
    host.expect_integers("set_growth_rate", index, rate * 4 // 5)
  end
  host.apply(#names)
  return nil
end

return {
  cases = cases,
  cadence = cadence,
  seed_eligibility = seed_eligibility,
  signed_rate_after_stock = signed_rate_after_stock,
}
