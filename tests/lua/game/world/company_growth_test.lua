-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:world.company-growth"

local function cases()
  host.test("cadence", target, "")
  host.test("signed_rate_after_stock", target, "")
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
  host.expect_integer("grow_company", 30)
  for _ = 1, 12 do
    host.expect_count("random31", 0)
  end
  assert(host.advance(-25) == -20)
  return nil
end

return { cases = cases, cadence = cadence, signed_rate_after_stock = signed_rate_after_stock }
