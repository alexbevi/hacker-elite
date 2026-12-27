-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("warn_once", "hacker-elite:events.gateway-seizure-warning", "")
  host.test("resolve_once", "hacker-elite:events.gateway-seizure", "")
  return nil
end

local function warn_once()
  host.stub_boolean("seizure_warning", true)
  host.stub_text("seizure_subject", "Captured subject")
  host.stub_count("seizure_gateway_id", -2147483648)
  host.expect_string_integer("warn_gateway_seizure", "Captured subject", -2147483648)
  host.dispatch("v1", 10, 11)
  assert(host.accepts("v1"))
  assert(not host.accepts(""))
  return nil
end

local function resolve_once()
  host.stub_boolean("seizure_warning", false)
  host.stub_text("seizure_subject", "PLAYER")
  host.stub_count("seizure_gateway_id", 7)
  host.expect_string_integer("resolve_gateway_seizure", "PLAYER", 7)
  host.dispatch("v1", 20, 21)
  return nil
end

return { cases = cases, warn_once = warn_once, resolve_once = resolve_once }
