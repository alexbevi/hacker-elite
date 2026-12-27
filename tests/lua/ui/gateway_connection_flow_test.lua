-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("checkpoint_routes", "hacker-elite:gateway-connection-flow", "")
  host.test("failure_feedback", "hacker-elite:gateway-connection-flow", "")
  return nil
end

local function checkpoint_routes()
  assert(host.connection_decision("return", "missing") == "return")
  assert(host.connection_decision("return", "connected") == "return")
  assert(host.connection_decision("complete", "selected") == "publish")
  assert(host.connection_decision("retry", "selected") == "publish")
  assert(host.connection_decision("retry", "connected") == "enter-session")
  assert(host.connection_decision("complete", "connected") == "stay")
  assert(host.connection_decision("retry", "missing") == "stay")
  return nil
end

local function failure_feedback()
  assert(host.connection_failure(false, false) == "gateway_failed")
  assert(host.connection_failure(false, true) == "cleanup_failed")
  assert(host.connection_failure(true, true) == "gateway_mismatch")
  return nil
end

return { cases = cases, checkpoint_routes = checkpoint_routes, failure_feedback = failure_feedback }
