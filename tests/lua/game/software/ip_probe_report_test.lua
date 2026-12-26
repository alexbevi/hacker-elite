-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:tools.ip-probe-report"
local catalog = "hacker-elite:ip-probe.report."

local function expect_mail(rows)
  host.expect_four_strings("reply", "IP_Probe", catalog .. "from", catalog .. "subject", catalog .. "body")
  host.expect_three_strings("text", "body", "address", "10.20.30.41")
  host.expect_three_strings("text", "body", "name", "Fixture")
  host.expect_three_strings("text", "body", "rows", rows)
end

local function empty()
  host.stub_string("format", catalog .. "empty", "empty report")
  expect_mail("empty report")
  host.compose(3, 0, "10.20.30.41", "Fixture")
  return nil
end

local function version_one()
  host.stub_index_string("device_name", 1, "Monitor")
  host.stub_string("format", catalog .. "row-1", "type only")
  host.expect_strings("string_arg", "type", "Monitor")
  expect_mail("type only")
  host.compose(1, 1, "10.20.30.41", "Fixture")
  return nil
end

local function version_two()
  host.stub_index_string("device_name", 1, "Monitor")
  host.stub_index_integer("device_level", 1, 3)
  host.stub_string("format", catalog .. "row-2", "type and level")
  host.expect_strings("string_arg", "type", "Monitor")
  host.expect_string_integer("integer_arg", "level", 3)
  expect_mail("type and level")
  host.compose(2, 1, "10.20.30.41", "Fixture")
  return nil
end

local function version_three()
  host.stub_string("format", catalog .. "row-3", "full row")
  for slot, name in ipairs({"Proxy", "Monitor"}) do
    local enabled = slot == 2
    host.stub_index_string("device_name", slot, name)
    host.stub_index_integer("device_level", slot, slot + 4)
    host.stub_index_flag("device_enabled", slot, enabled)
    host.stub_index_flag("device_bypassed", slot, not enabled)
    host.expect_strings("string_arg", "type", name)
    host.expect_string_integer("integer_arg", "level", slot + 4)
    host.expect_strings("string_arg", "enabled", enabled and "yes" or "no")
    host.expect_strings("string_arg", "bypassed", enabled and "no" or "yes")
  end
  expect_mail("full row\nfull row")
  host.compose(3, 2, "10.20.30.41", "Fixture")
  return nil
end

local function cases()
  for _, name in ipairs({"empty", "version_one", "version_two", "version_three"}) do
    host.test(name, target, "")
  end
  return nil
end

return {
  cases = cases,
  empty = empty,
  version_one = version_one,
  version_two = version_two,
  version_three = version_three,
}
