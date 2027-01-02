-- SPDX-License-Identifier: GPL-3.0-or-later

local market = "hacker-elite:hardware.market"
local notice = "hacker-elite:hardware.delivery-notice"
local memory_order = '{"amount":8,"category":"memory","price":3000}'

local function cases()
  host.test("warning_event", "hacker-elite:events.hardware-warning", "")
  host.test("install_event", "hacker-elite:events.hardware-install", "")
  host.test("warning_notice", notice, "")
  host.test("installed_notice", notice, "")
  host.test("memory_refund_notice", notice, "")
  host.test("security_refund_notice", notice, "")
  host.test("partial_refund_notice", notice, "")
  host.test("warning_wraps_proximity", market, "")
  host.test("cpu_replaces_first_slowest", market, "")
  host.test("memory_refund_after_capacity_change", market, "")
  host.test("stock_security_drivers", market, "")
  return nil
end

local function check_event(refunded, payload)
  host.expect_string_flag_result("select_hardware_delivery", market, refunded)
  host.expect_string("select_hardware_notice", "hardware.delivery-notice")
  host.expect_call("complete_hardware_delivery")
  host.dispatch(payload, 10, 11)
  return nil
end

local function warning_event()
  return check_event(false, memory_order)
end

local function install_event()
  return check_event(true, '{"amount":2,"category":"security","price":10000}')
end

local function check_notice(kind, warning, refunded, outcome, partial)
  if refunded then host.stub_boolean("partial_refund", partial == true) end
  host.expect_five_strings("notice", "Uplink Corporation", market .. ".sender", market .. "." .. outcome .. ".subject",
    market .. "." .. outcome .. ".body", market .. "." .. kind)
  host.describe(kind, warning, refunded)
  return nil
end

local function warning_notice()
  return check_notice("memory", true, false, "warning")
end

local function installed_notice()
  return check_notice("memory", false, false, "installed")
end

local function memory_refund_notice()
  return check_notice("memory", false, true, "refunded")
end

local function security_refund_notice()
  return check_notice("security", false, true, "security-refunded")
end

local function partial_refund_notice()
  return check_notice("security", false, true, "partially-refunded", true)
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
  host.expect_string("select_hardware_refund", "hardware.delivery-refund")
  host.deliver("memory", 8, 1, 3, 16, 16, false, 0)
  return nil
end

local function stock_security_drivers()
  host.stub_boolean("has_security_slot", true)
  for amount = 1, 2 do
    host.expect_string_two_integers("complete", "security", 0, 0)
    host.expect_string("select_security_driver", "hardware.security-driver")
    host.expect_string_flag("select_driver_placement", "hardware.driver-slot", false)
    host.deliver("security", amount, 1, 3, 16, 32, false, 1)
  end
  return nil
end

return {
  cases = cases,
  warning_event = warning_event,
  install_event = install_event,
  warning_notice = warning_notice,
  installed_notice = installed_notice,
  memory_refund_notice = memory_refund_notice,
  security_refund_notice = security_refund_notice,
  partial_refund_notice = partial_refund_notice,
  warning_wraps_proximity = warning_wraps_proximity,
  cpu_replaces_first_slowest = cpu_replaces_first_slowest,
  memory_refund_after_capacity_change = memory_refund_after_capacity_change,
  stock_security_drivers = stock_security_drivers,
}
