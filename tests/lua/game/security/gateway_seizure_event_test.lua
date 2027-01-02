-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("warn_once", "hacker-elite:events.gateway-seizure-warning", "")
  host.test("escape", "hacker-elite:events.gateway-seizure", "")
  host.test("disavow", "hacker-elite:events.gateway-seizure", "")
  host.test("no_effect", "hacker-elite:events.gateway-seizure", "")
  host.test("classify_subject", "hacker-elite:world.gateway-seizure-subject", "")
  return nil
end

local selector = "world.gateway-seizure-selector"
local subject = "world.gateway-seizure-subject"

local function warn_once()
  host.stub_boolean("seizure_warning", true)
  host.expect_string("select_gateway_seizure_subject", subject)
  host.expect_string("prepare_gateway_warning", selector)
  host.expect_string("apply_gateway_warning", "world.gateway-warning-proximity")
  host.dispatch("v1", 10, 11)
  assert(host.accepts("v1"))
  assert(not host.accepts(""))
  return nil
end

local function prepare(outcome)
  host.stub_boolean("seizure_warning", false)
  host.expect_string("select_gateway_seizure_subject", subject)
  host.expect_string_text("select_gateway_seizure", selector, outcome)
end

local function escape()
  prepare("escape")
  host.expect_call("apply_gateway_escape")
  host.dispatch("v1", 20, 21)
  return nil
end

local function disavow()
  prepare("disavow")
  host.expect_string("capture_gateway_disavowal", "hacker-elite:seizure.disavowed.reason")
  host.dispatch("v1", 20, 21)
  return nil
end

local function no_effect()
  prepare("none")
  host.expect_call("finish_gateway_seizure")
  host.dispatch("v1", 20, 21)
  return nil
end

local function classify_subject()
  assert(host.classify("PLAYER"))
  assert(not host.classify("Player") and not host.classify("Agent"))
  return nil
end

return {
  cases = cases,
  warn_once = warn_once,
  escape = escape,
  disavow = disavow,
  no_effect = no_effect,
  classify_subject = classify_subject,
}
