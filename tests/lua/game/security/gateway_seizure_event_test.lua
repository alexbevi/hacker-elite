-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("warn_once", "hacker-elite:events.gateway-seizure-warning", "")
  host.test("escape", "hacker-elite:events.gateway-seizure", "")
  host.test("disavow", "hacker-elite:events.gateway-seizure", "")
  host.test("no_effect", "hacker-elite:events.gateway-seizure", "")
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

local function prepare(subject, outcome)
  host.stub_boolean("seizure_warning", false)
  host.stub_text("seizure_subject", subject)
  host.stub_count("seizure_gateway_id", 7)
  host.expect_string_integer_text("prepare_gateway_seizure", subject, 7, outcome)
end

local function escape()
  prepare("PLAYER", "escape")
  host.expect_call("apply_gateway_escape")
  host.dispatch("v1", 20, 21)
  return nil
end

local function disavow()
  prepare("PLAYER", "disavow")
  host.expect_string("capture_gateway_disavowal", "hacker-elite:seizure.disavowed.reason")
  host.dispatch("v1", 20, 21)
  return nil
end

local function no_effect()
  prepare("Other subject", "none")
  host.expect_call("finish_gateway_seizure")
  host.dispatch("v1", 20, 21)
  return nil
end

return { cases = cases, warn_once = warn_once, escape = escape, disavow = disavow, no_effect = no_effect }
