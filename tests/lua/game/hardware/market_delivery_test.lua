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
  host.test("stock_security_drivers", market, "")
  return nil
end

local function order(kind, warning)
  host.stub_boolean("hardware_warning", warning)
  host.stub_text("order_kind", kind)
end

local function expect_notice(operation, kind, outcome)
  host.expect_four_strings(operation, market .. ".sender", market .. "." .. outcome .. ".subject",
    market .. "." .. outcome .. ".body", market .. "." .. kind)
end

local function warning_event()
  order("memory", true)
  host.expect_string_flag_result("select_hardware_delivery", market, false)
  expect_notice("warning_notice", "memory", "warning")
  host.expect_call("complete_hardware_delivery")
  host.dispatch(memory_order, 10, 11)
  return nil
end

local function check_install(kind, payload, refunded, outcome)
  order(kind, false)
  host.expect_string_flag_result("select_hardware_delivery", market, refunded)
  expect_notice("installation_notice", kind, outcome)
  host.expect_call("complete_hardware_delivery")
  host.dispatch(payload, 20, 21)
end

local function install_event()
  check_install("memory", memory_order, false, "installed")
  return nil
end

local function memory_refund_notice()
  check_install("memory", memory_order, true, "refunded")
  return nil
end

local function security_refund_notice()
  check_install("security", '{"amount":2,"category":"security","price":10000}', true, "security-refunded")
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
  host.expect_count("order_price", 3000)
  host.expect_integer_string("refund_hardware_order", 3000, market .. ".refund")
  host.deliver("memory", 8, 1, 3, 16, 16, false, 0)
  return nil
end

local function stock_security_drivers()
  host.stub_boolean("has_security_slot", true)
  for amount, title in ipairs({"Gateway_Nuke", "Motion_Sensor"}) do
    host.expect_string_two_integers("complete", "security", 0, 0)
    host.expect_string_integer_number("security_driver", title, 1, 1.0)
    host.deliver("security", amount, 1, 3, 16, 32, false, 1)
  end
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
  stock_security_drivers = stock_security_drivers,
}
