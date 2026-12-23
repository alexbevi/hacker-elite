-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:security.device-toggle"
  host.test("proxy", target, "")
  host.test("monitor_coverage", target, "")
  return nil
end

local function proxy()
  assert(host.decide(1, true, false, true, false) == "denied")
  assert(host.decide(2, true, false, true, true) == "denied")
  assert(host.decide(4, false, false, true, false) == "denied")
  assert(host.decide(1, true, true, false, false) == "toggle")
  return nil
end

local function monitor_coverage()
  assert(host.decide(4, true, false, false, false) == "toggle")
  assert(host.decide(4, false, false, false, false) == "trace")
  assert(host.decide(4, false, true, false, false) == "toggle")
  assert(host.decide(4, true, false, false, true) == "trace")
  assert(host.decide(2, false, false, false, true) == "trace")
  assert(host.decide(2, false, false, false, false) == "toggle")
  return nil
end

return { cases = cases, proxy = proxy, monitor_coverage = monitor_coverage }
