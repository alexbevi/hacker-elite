-- SPDX-License-Identifier: GPL-3.0-or-later

local market = "hacker-elite:hardware.market"
local memory_order = '{"amount":8,"category":"memory","price":3000}'

local function cases()
  host.test("warning_event", "hacker-elite:events.hardware-warning", "")
  host.test("install_event", "hacker-elite:events.hardware-install", "")
  host.test("warning_wraps_proximity", market, "")
  host.test("cpu_replaces_first_slowest", market, "")
  host.test("memory_refund_after_capacity_change", market, "")
  return nil
end

local function check_delivery(warning, operation, deadline)
  host.stub_boolean("hardware_warning", warning)
  host.stub_text("order_kind", "memory")
  host.stub_count("order_amount", 8)
  host.stub_count("order_price", 3000)
  if warning then
    host.expect_four_strings("warning_notice", "hacker-elite:hardware.market.sender",
      "hacker-elite:hardware.market.warning.subject", "hacker-elite:hardware.market.warning.body",
      "hacker-elite:hardware.market.memory")
  end
  host.expect_string_two_integers(operation, "memory", 8, 3000)
  host.dispatch(memory_order, deadline, deadline + 1)
end

local function warning_event()
  check_delivery(true, "warn_hardware_order", 10)
  return nil
end

local function install_event()
  check_delivery(false, "install_hardware_order", 20)
  return nil
end

local function warning_wraps_proximity()
  host.expect_string_two_integers("complete", "warning", 0, -2147483648)
  host.deliver("memory", 8, 1, 0, 16, 0, true, 2147483647)
  return nil
end

local function cpu_replaces_first_slowest()
  host.stub_index_integer("cpu_speed", 1, 80)
  host.stub_index_integer("cpu_speed", 2, 60)
  host.stub_index_integer("cpu_speed", 3, 60)
  host.expect_string_two_integers("complete", "cpu", 2, 0)
  host.deliver("cpu", 20, 3, 3, 16, 32, false, 1)
  return nil
end

local function memory_refund_after_capacity_change()
  host.expect_string_two_integers("complete", "refund", 0, 0)
  host.deliver("memory", 8, 1, 3, 16, 16, false, 0)
  return nil
end

return {
  cases = cases,
  warning_event = warning_event,
  install_event = install_event,
  warning_wraps_proximity = warning_wraps_proximity,
  cpu_replaces_first_slowest = cpu_replaces_first_slowest,
  memory_refund_after_capacity_change = memory_refund_after_capacity_change,
}
