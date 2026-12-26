-- SPDX-License-Identifier: GPL-3.0-or-later

local catalog = "hacker-elite:ip-probe.report."

local function flag(value)
  return value and "yes" or "no"
end

local function device_row(slot, detail)
  host.string_arg("type", host.device_name(slot))
  if detail >= 2 then
    host.integer_arg("level", host.device_level(slot))
  end
  if detail >= 3 then
    host.string_arg("enabled", flag(host.device_enabled(slot)))
    host.string_arg("bypassed", flag(host.device_bypassed(slot)))
  end
  return host.format(catalog .. "row-" .. detail)
end

local function describe_devices(detail, count)
  if count == 0 then
    return host.format(catalog .. "empty")
  end

  local rows = {}
  for slot = 1, count do
    rows[slot] = device_row(slot, detail)
  end
  return table.concat(rows, "\n")
end

local function compose(detail, count, address, name)
  local rows = describe_devices(detail, count)
  host.reply("IP_Probe", catalog .. "from", catalog .. "subject", catalog .. "body")
  host.text("body", "address", address)
  host.text("body", "name", name)
  host.text("body", "rows", rows)
  return nil
end

return {compose = compose}
