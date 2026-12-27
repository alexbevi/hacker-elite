-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("routes", "hacker-elite:gateway-boot-flow", "")
  return nil
end

local function routes()
  assert(host.boot_decision("return") == "return")
  assert(host.boot_decision("complete") == "publish-desktop")
  assert(host.boot_decision("retry") == "publish-desktop")
  assert(host.boot_retry_prompt() == "hacker-elite:session.boot.desktop-failed")
  return nil
end

return { cases = cases, routes = routes }
