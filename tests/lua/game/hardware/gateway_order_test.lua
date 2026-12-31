-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:gateway.exchange"
local catalog = "hacker-elite:gateway.exchange."

local function cases()
  host.test("accepted_order", target, "")
  host.test("rejected_order", target, "")
  host.test("legacy_order", "hacker-elite:gateway.order-legacy-effects", "")
  return nil
end

local function accepted_order()
  local deadline = 100 + (1440 + 12) * 60
  host.expect_count("random_minute", 12)
  host.expect_call("charge_gateway")
  host.expect_integer("queue_gateway_exchange", deadline)
  host.expect_three_strings("order_notice", catalog .. "sender",
    catalog .. "ordered.subject", catalog .. "ordered.body")
  assert(host.order(500, 500, 100, false) == deadline)
  return nil
end

local function rejected_order()
  assert(host.order(501, 500, 100, false) == 0)
  assert(host.order(500, 500, 100, true) == -1)
  return nil
end

local function legacy_order()
  host.expect_call("charge_gateway")
  host.expect_integer("queue_gateway_exchange", 90000)
  host.expect_call("send_gateway_order_notice")
  host.run(90000)
  return nil
end

return {
  cases = cases,
  accepted_order = accepted_order,
  rejected_order = rejected_order,
  legacy_order = legacy_order,
}
