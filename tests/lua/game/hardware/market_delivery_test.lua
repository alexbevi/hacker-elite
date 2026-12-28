-- SPDX-License-Identifier: GPL-3.0-or-later

local market = "hacker-elite:hardware.market"
local memory_order = '{"amount":8,"category":"memory","price":3000}'

local function cases()
  host.test("warning_event", "hacker-elite:events.hardware-warning", "")
  host.test("install_event", "hacker-elite:events.hardware-install", "")
  host.test("memory_refund_notice", "hacker-elite:events.hardware-install", "")
  host.test("security_refund_notice", "hacker-elite:events.hardware-install", "")
  host.test("warning_wraps_proximity", market, "")
  host.test("cpu_replaces_first_slowest", market, "")
  host.test("memory_refund_after_capacity_change", market, "")
  return nil
end

local function order(kind, amount, price, warning)
  host.stub_boolean("hardware_warning", warning)
  host.stub_text("order_kind", kind)
  host.stub_count("order_amount", amount)
  host.stub_count("order_price", price)
end

local function expect_notice(operation, kind, outcome)
  host.expect_four_strings(operation, market .. ".sender", market .. "." .. outcome .. ".subject",
    market .. "." .. outcome .. ".body", market .. "." .. kind)
end

local function warning_event()
  order("memory", 8, 3000, true)
  host.expect_string_two_integers_flag("prepare_hardware_delivery", "memory", 8, 3000, false)
  expect_notice("warning_notice", "memory", "warning")
  host.expect_call("complete_hardware_delivery")
  host.dispatch(memory_order, 10, 11)
  return nil
end

local function check_install(kind, amount, price, payload, refunded, outcome)
  order(kind, amount, price, false)
  host.expect_string_two_integers_flag("prepare_hardware_delivery", kind, amount, price, refunded)
  expect_notice("installation_notice", kind, outcome)
  host.expect_call("complete_hardware_delivery")
  host.dispatch(payload, 20, 21)
end

local function install_event()
  check_install("memory", 8, 3000, memory_order, false, "installed")
  return nil
end

local function memory_refund_notice()
  check_install("memory", 8, 3000, memory_order, true, "refunded")
  return nil
end

local function security_refund_notice()
  check_install("security", 2, 10000, '{"amount":2,"category":"security","price":10000}', true, "security-refunded")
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
  memory_refund_notice = memory_refund_notice,
  security_refund_notice = security_refund_notice,
  warning_wraps_proximity = warning_wraps_proximity,
  cpu_replaces_first_slowest = cpu_replaces_first_slowest,
  memory_refund_after_capacity_change = memory_refund_after_capacity_change,
}
