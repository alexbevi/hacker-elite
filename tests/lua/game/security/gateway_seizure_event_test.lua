-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("warn_once", "hacker-elite:events.gateway-seizure-warning", "")
  host.test("resolve_once", "hacker-elite:events.gateway-seizure", "")
  return nil
end

local function warn_once()
  host.expect_call("apply")
  host.dispatch("v1", 10, 11)
  return nil
end

local function resolve_once()
  host.expect_call("apply")
  host.dispatch("v1", 20, 21)
  return nil
end

return { cases = cases, warn_once = warn_once, resolve_once = resolve_once }
