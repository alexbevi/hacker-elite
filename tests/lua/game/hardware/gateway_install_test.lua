-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:gateway.exchange"

local function cases()
  host.test("hardware_fits", target, "")
  host.test("fit_hardware_before_completion", target, "")
  return nil
end

local function expect_completion()
  host.expect_string("prepare_gateway_removal_notice", "gateway.exchange-removals")
  host.expect_integer("complete_gateway_install_with_proximity", 0)
  host.expect_call("send_gateway_removal_notice")
end

local function hardware_fits()
  expect_completion()
  host.install(1, 16, 1, 1, 16, 1)
  return nil
end

local function fit_hardware_before_completion()
  host.expect_index_integer("cpu_speed", 1, 100)
  host.expect_index_integer("cpu_speed", 2, 20)
  host.expect_index_integer("cpu_speed", 3, 80)
  host.expect_integer("remove_cpu", 2)
  host.expect_index_integer("cpu_speed", 1, 100)
  host.expect_index_integer("cpu_speed", 2, 80)
  host.expect_integer("remove_cpu", 2)
  host.expect_call("trim_memory")
  host.expect_integer("remove_security", 1)
  host.expect_integer("remove_security", 2)
  host.expect_integer("remove_security", 1)
  expect_completion()
  host.install(3, 32, 3, 1, 16, 0)
  return nil
end

return {
  cases = cases,
  hardware_fits = hardware_fits,
  fit_hardware_before_completion = fit_hardware_before_completion,
}
