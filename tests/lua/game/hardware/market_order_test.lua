-- SPDX-License-Identifier: GPL-3.0-or-later

local market = "hacker-elite:hardware.market"

local function cases()
  host.test("accepted_order", market, "")
  host.test("rejected_order", market, "")
  return nil
end

local function accepted_order()
  local date = 100
  host.expect_string("charge_hardware_order", market .. ".charge")
  host.expect_string_integer("queue_hardware_event", "hardware-warning", date + 810 * 60)
  host.expect_string_integer("queue_hardware_event", "hardware-install", date + 840 * 60)
  assert(host.order("cpu", 60, 1000, 1000, 16, 32, 4, date) == "ordered")
  return nil
end

local function rejected_order()
  assert(host.order("memory", 8, 3000, 2999, 32, 32, 4, 100) == "credits")
  assert(host.order("memory", 8, 3000, 3000, 32, 32, 4, 100) == "capacity")
  return nil
end

return { cases = cases, accepted_order = accepted_order, rejected_order = rejected_order }
